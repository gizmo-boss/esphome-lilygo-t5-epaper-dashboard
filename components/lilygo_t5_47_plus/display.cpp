#include "display.h"

#include "esphome/core/application.h"
#include "esphome/core/helpers.h"
#include "esphome/core/log.h"

#ifdef USE_ESP32_FRAMEWORK_ARDUINO

#include <cstring>
#include <esp_heap_caps.h>

namespace esphome {
namespace lilygo_t5_47_plus {

static const char *const TAG = "lilygo_t5_47_plus";

static constexpr size_t ROW_BYTES = EPD_WIDTH / 2;        // 4 bits per pixel
static constexpr size_t FRAME_BYTES = ROW_BYTES * EPD_HEIGHT;
static constexpr size_t ERASE_ROW_BYTES = EPD_WIDTH / 4;  // 2 bits per pixel
static constexpr int ROW_TIME = 500;                      // 50 us, as epd_clear() uses
static constexpr int CLEAN_CYCLES = 3;

static inline uint8_t grey(uint32_t r, uint32_t g, uint32_t b) { return (r * 2126 + g * 7152 + b * 722) / 10000; }

float LilygoT547PlusDisplay::get_setup_priority() const { return setup_priority::PROCESSOR; }

void LilygoT547PlusDisplay::setup() {
  auto allocate = [](size_t size) {
    return static_cast<uint8_t *>(heap_caps_malloc(size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
  };
  this->buffer_ = allocate(FRAME_BYTES);
  this->target_ = allocate(FRAME_BYTES);
  this->shown_ = allocate(FRAME_BYTES);
  this->ink_ = allocate(FRAME_BYTES);
  this->erase_ = allocate(ERASE_ROW_BYTES * EPD_HEIGHT);
  if (!this->buffer_ || !this->target_ || !this->shown_ || !this->ink_ || !this->erase_) {
    ESP_LOGE(TAG, "Could not allocate the frame buffers. Is PSRAM enabled?");
    this->mark_failed();
    return;
  }
  memset(this->buffer_, 0xFF, FRAME_BYTES);
  memset(this->shown_, 0xFF, FRAME_BYTES);

  epd_init();

  // Above the main loop on the same core: row timing decides how dark a pixel
  // gets, so the main loop only runs between the frames.
  if (xTaskCreatePinnedToCore(refresh_task, "epd_refresh", 8192, this, 9, &this->task_, 1) != pdPASS) {
    ESP_LOGE(TAG, "Could not start the refresh task");
    this->mark_failed();
    return;
  }

  // LVGL only renders while the display is idle, which ESPHome defines as its
  // loop being disabled. Rendering never has to wait for the panel here, so
  // stay idle and poll from a timer instead.
  this->disable_loop();
  this->set_interval("refresh", 20, [this]() { this->refresh_if_due_(); });
}

void LilygoT547PlusDisplay::clear_screen() {
  this->clean_next_ = true;
  this->hurry();
  this->update();
}

void LilygoT547PlusDisplay::hurry(uint32_t duration_ms) {
  this->hurrying_ = true;
  this->hurry_from_ = millis();
  this->hurry_for_ = duration_ms;
}

// LVGL calls this after every render, see update_when_display_idle.
void LilygoT547PlusDisplay::update() {
  this->do_update_();
  this->pending_ = true;
  this->changed_at_ = millis();
}

void LilygoT547PlusDisplay::refresh_if_due_() {
  if (!this->pending_ || panel_busy)
    return;
  const uint32_t now = millis();
  if (now - this->changed_at_ < this->settle_ms_)
    return;
  if (this->hurrying_ && now - this->hurry_from_ > this->hurry_for_)
    this->hurrying_ = false;
  if (!this->hurrying_ && now - this->refreshed_at_ < this->min_interval_ms_)
    return;
  this->pending_ = false;

  int first = 0, last = EPD_HEIGHT - 1;
  auto same = [this](int row) {
    return memcmp(this->buffer_ + row * ROW_BYTES, this->shown_ + row * ROW_BYTES, ROW_BYTES) == 0;
  };
  while (first <= last && same(first))
    first++;
  while (last > first && same(last))
    last--;
  if (first > last && !this->clean_next_)
    return;  // rendered again, but looks the same

  this->clean_ = this->clean_next_ || now - this->cleaned_at_ >= this->full_update_every_ms_;
  this->clean_next_ = false;
  this->first_row_ = first;
  this->row_count_ = last - first + 1;
  this->refreshed_at_ = now;
  if (this->clean_)
    this->cleaned_at_ = now;
  memcpy(this->target_, this->buffer_, FRAME_BYTES);
  panel_busy = true;
  xTaskNotifyGive(this->task_);
}

void LilygoT547PlusDisplay::refresh_task(void *arg) {
  auto *self = static_cast<LilygoT547PlusDisplay *>(arg);
  while (true) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    const uint32_t start = millis();
    epd_poweron();
    if (self->clean_) {
      self->refresh_clean_();
    } else {
      self->refresh_changes_();
    }
    epd_poweroff();
    memcpy(self->shown_, self->target_, FRAME_BYTES);
    ESP_LOGD(TAG, "%s refresh, %d rows, %u ms", self->clean_ ? "Clean" : "Quick",
             self->clean_ ? EPD_HEIGHT : self->row_count_, (unsigned) (millis() - start));
    panel_busy = false;
  }
}

void LilygoT547PlusDisplay::refresh_clean_() {
  const Rect_t screen = epd_full_screen();
  for (int cycle = 0; cycle < CLEAN_CYCLES; cycle++) {
    for (int color = 0; color < 2; color++) {
      for (int i = 0; i < 4; i++) {
        epd_push_pixels(screen, ROW_TIME / 10, color);
        vTaskDelay(1);
      }
    }
  }
  epd_draw_grayscale_image(screen, this->target_);
}

void LilygoT547PlusDisplay::refresh_changes_() {
  const size_t offset = this->first_row_ * ROW_BYTES;
  const size_t length = this->row_count_ * ROW_BYTES;
  const uint8_t *from = this->shown_ + offset;
  const uint8_t *to = this->target_ + offset;
  memset(this->erase_, 0, length / 2);

  // Two pixels per byte, the left one in the low half. A changed pixel is first
  // brought back to white, then darkened to its new shade.
  for (size_t i = 0; i < length; i++) {
    uint8_t ink = 0xFF;
    if (from[i] != to[i]) {
      uint8_t ops = 0;
      if ((from[i] ^ to[i]) & 0x0F) {
        ink = (ink & 0xF0) | (to[i] & 0x0F);
        if ((from[i] & 0x0F) != 0x0F)
          ops |= 0b0010;
      }
      if ((from[i] ^ to[i]) & 0xF0) {
        ink = (ink & 0x0F) | (to[i] & 0xF0);
        if ((from[i] & 0xF0) != 0xF0)
          ops |= 0b1000;
      }
      this->erase_[i / 2] |= ops << (i % 2 * 4);
    }
    this->ink_[i] = ink;
  }

  for (int i = 0; i < this->erase_frames_; i++) {
    epd_drive_rows(this->first_row_, this->row_count_, this->erase_, ROW_TIME);
    vTaskDelay(1);
  }
  const Rect_t area = {.x = 0, .y = this->first_row_, .width = EPD_WIDTH, .height = this->row_count_};
  epd_draw_grayscale_image(area, this->ink_);
}

void HOT LilygoT547PlusDisplay::draw_absolute_pixel_internal(int x, int y, Color color) {
  if (this->buffer_ != nullptr)
    epd_draw_pixel(x, y, grey(color.red, color.green, color.blue), this->buffer_);
}

void HOT LilygoT547PlusDisplay::draw_pixels_at(int x_start, int y_start, int w, int h, const uint8_t *ptr,
                                               display::ColorOrder order, display::ColorBitness bitness,
                                               bool big_endian, int x_offset, int y_offset, int x_pad) {
  if (this->is_failed() || w <= 0 || h <= 0)
    return;
  if (bitness != display::COLOR_BITNESS_565 || order != display::COLOR_ORDER_RGB || x_start < 0 || y_start < 0 ||
      x_start + w > EPD_WIDTH || y_start + h > EPD_HEIGHT) {
    display::Display::draw_pixels_at(x_start, y_start, w, h, ptr, order, bitness, big_endian, x_offset, y_offset,
                                     x_pad);
    return;
  }
  const size_t stride = (x_offset + w + x_pad) * 2;
  for (int row = 0; row < h; row++) {
    const uint8_t *src = ptr + (y_offset + row) * stride + x_offset * 2;
    uint8_t *dst = this->buffer_ + (y_start + row) * ROW_BYTES;
    for (int x = x_start; x < x_start + w; x++, src += 2) {
      const uint32_t c = big_endian ? src[0] << 8 | src[1] : src[1] << 8 | src[0];
      const uint32_t r = c >> 11, g = c >> 5 & 0x3F, b = c & 0x1F;
      const uint8_t level = grey(r << 3 | r >> 2, g << 2 | g >> 4, b << 3 | b >> 2) >> 4;
      uint8_t &pair = dst[x / 2];
      pair = x % 2 ? (pair & 0x0F) | level << 4 : (pair & 0xF0) | level;
    }
  }
}

void LilygoT547PlusDisplay::fill(Color color) {
  if (this->buffer_ != nullptr)
    memset(this->buffer_, (grey(color.red, color.green, color.blue) >> 4) * 0x11, FRAME_BYTES);
}

void LilygoT547PlusDisplay::dump_config() {
  LOG_DISPLAY("", "LilygoT547PlusDisplay", this);
  ESP_LOGCONFIG(TAG,
                "  Clean refresh every: %u min\n"
                "  Settle time: %u ms\n"
                "  Minimum interval: %u ms\n"
                "  Erase frames: %u",
                (unsigned) (this->full_update_every_ms_ / 60000), (unsigned) this->settle_ms_,
                (unsigned) this->min_interval_ms_, this->erase_frames_);
}

void LilygoT547PlusDisplay::on_safe_shutdown() {
  // The panel keeps its image without power, but not if power goes mid-refresh.
  for (int i = 0; i < 300 && panel_busy; i++) {
    delay(10);
  }
  epd_poweroff_all();
}

}  // namespace lilygo_t5_47_plus
}  // namespace esphome

#endif  // USE_ESP32_FRAMEWORK_ARDUINO
