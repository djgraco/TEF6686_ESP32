#pragma once
#include "dx_key.h"

// DP-666 PCA9555 inputs P0..P11. A press differs from that line's idle level.
class DP666Keypad {
 public:
  void learnIdle(uint16_t raw) {
    idle = raw;
    initialized = true;
  }

  bool anyPressed(uint16_t raw) const {
    return initialized && ((raw ^ idle) & keyMask & ~ignored);
  }

  void cancelSample() {
    candidate = confirmed;
    dx.cancel();
  }

  int poll(uint16_t raw, DXKeyReader::Context dxContext, bool locked, bool longPresses, uint32_t now) {
    if (!initialized) {
      learnIdle(raw);
      return DXKeyReader::NONE;
    }

    const uint16_t away = (raw ^ idle) & keyMask;
    ignored &= away;
    for (unsigned pin = 0; pin < 12; ++pin) {
      const uint16_t bit = 1u << pin;
      if (!(away & bit)) continue;
      if (!(previousAway & bit)) {
        awaySince[pin] = now;
      } else if (!(known & bit) && now - awaySince[pin] > 10000) {
        // A key held at power-on might have been sampled in its pressed state.
        idle ^= bit;
        if (bit == dxMask) dx.cancel();
      } else if (bit != dxMask && now - awaySince[pin] > 2000) {
        ignored |= bit;
      }
    }
    known |= previousAway & ~away;
    previousAway = (raw ^ idle) & keyMask;
    if (locked) ignored |= previousAway;

    const uint16_t pressed = previousAway & ~ignored;
    const uint16_t digits = pressed & ~dxMask;
    if (locked || digits) dxContext = DXKeyReader::Context::Disabled;
    const int dxEvent = dx.poll((pressed & dxMask) != 0, dxContext, now);
    if (digits != candidate) {
      candidate = digits;
      return dxEvent;
    }

    const uint16_t newKeys = digits & ~confirmed;
    confirmed = digits;
    // Keep digits in press order when the next one goes down before the
    // previous one comes up. An isolated speech shortcut still waits for
    // release or for the existing 600 ms hold threshold.
    int event = DXKeyReader::NONE;
    if (pending && (!(pending & digits) || newKeys)) {
      event = valueOf(pending);
      pending = 0;
    } else if (pending && now - pressedAt >= 600) {
      event = 200 + valueOf(pending);
      pending = 0;
    }
    if (newKeys && !(newKeys & (newKeys - 1))) {
      if (longPresses) {
        pending = newKeys;
        pressedAt = now;
      } else {
        event = valueOf(newKeys);
      }
    }
    return event == DXKeyReader::NONE ? dxEvent : event;
  }

 private:
  static constexpr uint16_t keyMask = 0x0FFF, dxMask = 0x0004;
  bool initialized = false;
  uint16_t idle = 0, ignored = 0, known = 0, previousAway = 0;
  uint16_t candidate = 0, confirmed = 0, pending = 0;
  uint32_t awaySince[12] = {};
  uint32_t pressedAt = 0;
  DXKeyReader dx;

  static int valueOf(uint16_t key) {
    static constexpr int values[12] = {2, 3, 127, 5, 6, 0, 9, 13, 8, 7, 4, 1};
    unsigned pin = 0;
    while (!(key & (1u << pin))) ++pin;
    return values[pin];
  }
};
