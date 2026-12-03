#pragma once
#include <stdint.h>

// One release event per physical DX press. The context is latched at press,
// so an entry timeout / screen change / overlapping digit cannot become another action.
class DXKeyReader {
 public:
  enum class Context : uint8_t { Disabled, Backspace, Reader };
  static constexpr int NONE = -1, BACKSPACE = 125, SUMMARY = 126, NEXT = 127;

  int poll(uint16_t raw, Context context, uint32_t now) {
    const bool down = (raw & 0x0004) == 0;
    if (context != armed) armed = Context::Disabled;
    if (down != lastDown) { lastDown = down; changedAt = now; }
    const uint32_t debounce = (context == Context::Reader || armed == Context::Reader) ? 50 : 20;
    if (uint32_t(now - changedAt) < debounce || down == stableDown) return NONE;
    stableDown = down;
    if (down) { armed = context; pressedAt = changedAt; return NONE; }
    const Context action = armed;
    armed = Context::Disabled;
    if (action == Context::Backspace && context == action) return BACKSPACE;
    if (action == Context::Reader && context == action)
      return uint32_t(changedAt - pressedAt) >= 600 ? SUMMARY : NEXT;
    return NONE;
  }
  // Treat DX as already held after a failed bus read: require a real release before rearming.
  void cancel() { armed = Context::Disabled; lastDown = stableDown = true; changedAt = 0; }
 private:
  bool lastDown = true, stableDown = true;  // ignores DX held at boot
  Context armed = Context::Disabled;
  uint32_t changedAt = 0, pressedAt = 0;
};
