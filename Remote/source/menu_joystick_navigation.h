#pragma once

#include <stdint.h>

// Converts the left stick into one menu key at a time. Opening, closing, or
// losing valid joystick input requires a neutral sample before navigation can
// resume, preventing a held stick from skipping menu items or driving the boat.
namespace remote_menu_navigation {
enum class Direction : uint8_t { NONE, UP, DOWN, LEFT, RIGHT };

constexpr int16_t AXIS_THRESHOLD = 320;
constexpr uint32_t INITIAL_REPEAT_MS = 450U;
constexpr uint32_t REPEAT_INTERVAL_MS = 220U;

class Policy {
 public:
  void setActive(bool active) {
    if (active_ == active) return;
    active_ = active;
    requireNeutral_ = true;
    held_ = Direction::NONE;
  }

  void requireNeutral() {
    requireNeutral_ = true;
    held_ = Direction::NONE;
  }

  Direction update(bool readingsValid, bool allAxesNeutral,
                   int16_t leftX, int16_t leftY, uint32_t nowMs) {
    if (!active_) return Direction::NONE;
    if (!readingsValid) {
      requireNeutral_ = true;
      held_ = Direction::NONE;
      return Direction::NONE;
    }
    if (requireNeutral_) {
      if (allAxesNeutral) requireNeutral_ = false;
      return Direction::NONE;
    }

    const Direction direction = directionFor(leftX, leftY);
    if (direction == Direction::NONE) {
      held_ = Direction::NONE;
      return Direction::NONE;
    }
    if (direction != held_) {
      held_ = direction;
      nextRepeatAtMs_ = nowMs + INITIAL_REPEAT_MS;
      return direction;
    }
    if (static_cast<int32_t>(nowMs - nextRepeatAtMs_) < 0)
      return Direction::NONE;
    nextRepeatAtMs_ = nowMs + REPEAT_INTERVAL_MS;
    return direction;
  }

  bool waitingForNeutral() const { return requireNeutral_; }

 private:
  static Direction directionFor(int16_t x, int16_t y) {
    const int32_t ax = x < 0 ? -static_cast<int32_t>(x) : x;
    const int32_t ay = y < 0 ? -static_cast<int32_t>(y) : y;
    if (ax < AXIS_THRESHOLD && ay < AXIS_THRESHOLD) return Direction::NONE;
    // Dominant-axis selection prevents diagonal movement from emitting two
    // events and makes the same direction repeat while the stick is held.
    if (ay >= ax) return y < 0 ? Direction::UP : Direction::DOWN;
    return x < 0 ? Direction::LEFT : Direction::RIGHT;
  }

  bool active_ = false;
  bool requireNeutral_ = true;
  Direction held_ = Direction::NONE;
  uint32_t nextRepeatAtMs_ = 0U;
};
} // namespace remote_menu_navigation
