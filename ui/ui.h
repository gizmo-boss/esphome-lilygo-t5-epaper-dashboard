#pragma once
// Small helpers shared by the lambdas in ui/.

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <string>

#include "esphome/components/lvgl/lvgl_esphome.h"

namespace ui {

// LVGL redraws a label even when it is set to the text it already shows, and
// Home Assistant repeats values often, so compare first.
inline void text(lv_obj_t *label, const char *value) {
  if (strcmp(lv_label_get_text(label), value) != 0)
    lv_label_set_text(label, value);
}

inline void textf(lv_obj_t *label, const char *format, ...) {
  char buf[64];
  va_list args;
  va_start(args, format);
  vsnprintf(buf, sizeof(buf), format, args);
  va_end(args);
  text(label, buf);
}

// A sensor reading, or "--" while it is unknown.
inline void number(lv_obj_t *label, const char *format, float value) {
  if (std::isnan(value)) {
    text(label, "--");
    return;
  }
  char buf[24];
  snprintf(buf, sizeof(buf), format, value);
  // -0.04 would read "-0.0".
  if (buf[0] == '-' && strpbrk(buf, "123456789") == nullptr)
    memmove(buf, buf + 1, strlen(buf));
  text(label, buf);
}

// Keep a unit or caption right behind a number of varying width. `raise` lifts
// it from the bottom of the number's box to its baseline.
inline void follow(lv_obj_t *unit, lv_obj_t *number, int gap, int raise) {
  lv_obj_align_to(unit, number, LV_ALIGN_OUT_RIGHT_BOTTOM, gap, -raise);
}

inline void checked(lv_obj_t *obj, bool on) {
  if (lv_obj_has_state(obj, LV_STATE_CHECKED) == on)
    return;
  if (on) {
    lv_obj_add_state(obj, LV_STATE_CHECKED);
  } else {
    lv_obj_remove_state(obj, LV_STATE_CHECKED);
  }
}

inline void visible(lv_obj_t *obj, bool show) {
  if (lv_obj_has_flag(obj, LV_OBJ_FLAG_HIDDEN) != show)
    return;
  if (show) {
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
  }
}

// `action` is hvac_action where the device reports one, else empty.
inline const char *mode_label(const std::string &mode, const std::string &action) {
  if (mode == "off")
    return "Off";
  if (action == "idle")
    return "Idle";
  if (mode == "heat")
    return "Heating";
  if (mode == "cool")
    return "Cooling";
  if (mode == "auto" || mode == "heat_cool")
    return "Auto";
  if (mode == "fan_only")
    return "Fan only";
  if (mode == "dry")
    return "Drying";
  return mode.empty() ? "--" : mode.c_str();
}

}  // namespace ui
