#pragma once

#include "esphome/core/component.h"
#include "esphome/core/hal.h"
#include "esphome/components/display/display_buffer.h"

#include "epd_driver.h"
#include "panel_busy.h"

#ifdef USE_ESP32_FRAMEWORK_ARDUINO

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

namespace esphome {
namespace lilygo_t5_47_plus {

// LVGL renders into `buffer_`. Once it has been quiet for `settle_ms_`,
// refresh_if_due_() copies the frame to `target_` and hands it to a task that
// drives the panel, so touches and Home Assistant keep working meanwhile.
//
// A normal refresh drives only the pixels that changed: nothing else on the
// screen moves and nothing flashes. That leaves faint traces behind, which a
// clean refresh (clear_screen(), or every `full_update_every`) removes.
class LilygoT547PlusDisplay : public display::DisplayBuffer {
 public:
  void set_full_update_every_ms(uint32_t ms) { this->full_update_every_ms_ = ms; }
  void set_settle_ms(uint32_t ms) { this->settle_ms_ = ms; }
  void set_min_interval_ms(uint32_t ms) { this->min_interval_ms_ = ms; }
  void set_erase_frames(uint8_t frames) { this->erase_frames_ = frames; }

  /// Flash the panel clean with the next frame.
  void clear_screen();
  /// Show changes right away for a while instead of once per `min_interval`.
  void hurry(uint32_t duration_ms = 5000);

  float get_setup_priority() const override;
  void setup() override;
  void update() override;
  void dump_config() override;
  void on_safe_shutdown() override;

  void fill(Color color) override;
  void draw_pixels_at(int x_start, int y_start, int w, int h, const uint8_t *ptr, display::ColorOrder order,
                      display::ColorBitness bitness, bool big_endian, int x_offset, int y_offset, int x_pad) override;

  display::DisplayType get_display_type() override { return display::DisplayType::DISPLAY_TYPE_GRAYSCALE; }

 protected:
  void draw_absolute_pixel_internal(int x, int y, Color color) override;
  int get_width_internal() override { return EPD_WIDTH; }
  int get_height_internal() override { return EPD_HEIGHT; }

  void refresh_if_due_();
  static void refresh_task(void *arg);
  void refresh_clean_();
  void refresh_changes_();

  uint32_t full_update_every_ms_{3600000};
  uint32_t settle_ms_{120};
  uint32_t min_interval_ms_{10000};
  uint8_t erase_frames_{6};

  bool pending_{false};
  bool clean_next_{true};
  bool hurrying_{true};
  uint32_t changed_at_{0};
  uint32_t hurry_from_{0};
  uint32_t hurry_for_{30000};  // the first screens after boot
  uint32_t refreshed_at_{0};
  uint32_t cleaned_at_{0};

  // Owned by the task while `panel_busy`, by the main loop otherwise.
  bool clean_{false};
  int first_row_{0};
  int row_count_{0};
  uint8_t *target_{nullptr};  // the frame being shown
  uint8_t *shown_{nullptr};   // what the panel holds now
  uint8_t *ink_{nullptr};     // pixels to darken, 4 bits each, 0xF = leave
  uint8_t *erase_{nullptr};   // pixels to lighten, for epd_drive_rows()
  TaskHandle_t task_{nullptr};
};

}  // namespace lilygo_t5_47_plus
}  // namespace esphome

#endif  // USE_ESP32_FRAMEWORK_ARDUINO
