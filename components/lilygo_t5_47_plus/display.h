#pragma once

#include "esphome/core/component.h"
#include "esphome/core/hal.h"
#include "esphome/components/display/display_buffer.h"

#include "epd_driver.h"

#ifdef USE_ESP32_FRAMEWORK_ARDUINO

namespace esphome {
namespace lilygo_t5_47_plus {

class LilygoT547PlusDisplay : public display::DisplayBuffer {
 public:
  void set_greyscale(bool greyscale) { this->greyscale_ = greyscale; }
  void set_partial_updates(bool partial_updates) { this->partial_updates_ = partial_updates; }
  void set_full_update_every_ms(uint32_t full_update_every_ms) { this->full_update_every_ms_ = full_update_every_ms; }
  void request_full_update() { this->force_full_update_ = true; }

  float get_setup_priority() const override;

  void dump_config() override;

  void display();
  void update() override;
  void fill(Color color) override;

  void setup() override;
  void on_safe_shutdown() override;

  bool get_greyscale() { return this->greyscale_; }

  display::DisplayType get_display_type() override {
    return this->get_greyscale() ? display::DisplayType::DISPLAY_TYPE_GRAYSCALE
                                 : display::DisplayType::DISPLAY_TYPE_BINARY;
  }

 protected:
  void draw_absolute_pixel_internal(int x, int y, Color color) override;

  int get_width_internal() override { return 960; }

  int get_height_internal() override { return 540; }

  size_t get_buffer_length_();

  bool greyscale_{false};
  bool partial_updates_{true};
  bool force_full_update_{true};
  uint32_t full_update_every_ms_{600000};
  uint32_t last_full_update_ms_{0};
  uint8_t *previous_buffer_{nullptr};
};

}  // namespace lilygo_t5_47_plus
}  // namespace esphome

#endif  // USE_ESP32_FRAMEWORK_ARDUINO
