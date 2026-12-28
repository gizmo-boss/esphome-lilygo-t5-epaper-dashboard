#pragma once

#include <atomic>

namespace esphome {
namespace lilygo_t5_47_plus {

// True while the display task drives the panel. The battery sensor switches the
// same power supply, and must not do so in the middle of a refresh.
inline std::atomic<bool> panel_busy{false};

}  // namespace lilygo_t5_47_plus
}  // namespace esphome
