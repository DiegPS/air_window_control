#pragma once

#include <windows.h>

namespace air_window_control {

inline LONG_PTR ComposeManagedExtendedStyle(
    LONG_PTR current_style, bool click_through, bool capture_protection,
    bool had_layered_before_managed_styles) {
  if (click_through) {
    current_style |= WS_EX_TRANSPARENT;
  } else {
    current_style &= ~static_cast<LONG_PTR>(WS_EX_TRANSPARENT);
  }

  if (click_through || capture_protection ||
      had_layered_before_managed_styles) {
    current_style |= WS_EX_LAYERED;
  } else {
    current_style &= ~static_cast<LONG_PTR>(WS_EX_LAYERED);
  }

  return current_style;
}

}  // namespace air_window_control
