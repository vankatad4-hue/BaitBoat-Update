#include "menu_joystick_navigation.h"
#include <assert.h>
#include <stdint.h>

using remote_menu_navigation::Direction;
using remote_menu_navigation::Policy;

int main() {
  Policy policy;
  assert(policy.update(true, true, 0, 900, 0U) == Direction::NONE);
  policy.setActive(true);
  assert(policy.waitingForNeutral());
  // A held stick on entry cannot move focus until every axis is neutral.
  assert(policy.update(true, false, 0, -900, 10U) == Direction::NONE);
  assert(policy.update(true, true, 0, 0, 20U) == Direction::NONE);
  assert(!policy.waitingForNeutral());

  assert(policy.update(true, false, 700, 100, 30U) == Direction::RIGHT);
  assert(policy.update(true, false, 700, 100, 479U) == Direction::NONE);
  assert(policy.update(true, false, 700, 100, 480U) == Direction::RIGHT);
  assert(policy.update(true, false, 700, 100, 699U) == Direction::NONE);
  assert(policy.update(true, false, 700, 100, 700U) == Direction::RIGHT);
  assert(policy.update(true, false, 0, 0, 701U) == Direction::NONE);
  assert(policy.update(true, false, 100, -500, 702U) == Direction::UP);

  // Bad ADC data revokes navigation until a valid all-axis neutral sample.
  assert(policy.update(false, false, 0, 0, 703U) == Direction::NONE);
  assert(policy.waitingForNeutral());
  assert(policy.update(true, false, 0, 800, 704U) == Direction::NONE);
  assert(policy.update(true, true, 0, 0, 705U) == Direction::NONE);
  assert(policy.update(true, false, -800, 0, 706U) == Direction::LEFT);

  // Menu exit and re-entry use the same neutral handback rule.
  policy.setActive(false);
  policy.setActive(true);
  assert(policy.update(true, false, 800, 0, 707U) == Direction::NONE);
  assert(policy.update(true, true, 0, 0, 708U) == Direction::NONE);
  assert(policy.update(true, false, 0, 800, 709U) == Direction::DOWN);
  policy.requireNeutral(); // a newly opened submenu starts from a neutral stick
  assert(policy.update(true, false, 0, 800, 710U) == Direction::NONE);
  assert(policy.update(true, true, 0, 0, 711U) == Direction::NONE);
  assert(policy.update(true, false, 0, -800, 712U) == Direction::UP);

  // Repeat deadlines remain correct across uint32_t millis() rollover.
  Policy rollover;
  rollover.setActive(true);
  const uint32_t start = UINT32_MAX - 100U;
  assert(rollover.update(true, true, 0, 0, start) == Direction::NONE);
  assert(rollover.update(true, false, 0, -900, start + 1U) == Direction::UP);
  assert(rollover.update(true, false, 0, -900,
      start + remote_menu_navigation::INITIAL_REPEAT_MS - 1U) == Direction::NONE);
  assert(rollover.update(true, false, 0, -900,
      start + remote_menu_navigation::INITIAL_REPEAT_MS + 1U) == Direction::UP);
  return 0;
}
