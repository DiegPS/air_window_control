#ifndef FLUTTER_PLUGIN_AIR_WINDOW_CONTROL_HOT_KEY_CODEC_H_
#define FLUTTER_PLUGIN_AIR_WINDOW_CONTROL_HOT_KEY_CODEC_H_

#include <windows.h>

#include <optional>
#include <string>
#include <vector>

namespace air_window_control {

inline std::optional<UINT> VirtualKeyFromName(const std::string& key) {
  if (key.size() == 1) {
    const char value = key.front();
    if ((value >= 'A' && value <= 'Z') ||
        (value >= '0' && value <= '9')) {
      return static_cast<UINT>(value);
    }
  }

  if (key.size() >= 2 && key.front() == 'F') {
    try {
      size_t parsed_length = 0;
      const std::string number = key.substr(1);
      const int function_key = std::stoi(number, &parsed_length);
      if (parsed_length == number.size() && function_key >= 1 &&
          function_key <= 24) {
        return static_cast<UINT>(VK_F1 + function_key - 1);
      }
    } catch (...) {
      return std::nullopt;
    }
  }

  if (key == "Escape") return VK_ESCAPE;
  if (key == "Space") return VK_SPACE;
  if (key == "Tab") return VK_TAB;
  if (key == "Enter") return VK_RETURN;
  if (key == "Backspace") return VK_BACK;
  if (key == "Insert") return VK_INSERT;
  if (key == "Delete") return VK_DELETE;
  if (key == "Home") return VK_HOME;
  if (key == "End") return VK_END;
  if (key == "PageUp") return VK_PRIOR;
  if (key == "PageDown") return VK_NEXT;
  if (key == "ArrowLeft") return VK_LEFT;
  if (key == "ArrowRight") return VK_RIGHT;
  if (key == "ArrowUp") return VK_UP;
  if (key == "ArrowDown") return VK_DOWN;
  return std::nullopt;
}

inline std::optional<UINT> ModifiersFromNames(
    const std::vector<std::string>& modifiers) {
  UINT result = MOD_NOREPEAT;
  for (const auto& modifier : modifiers) {
    if (modifier == "alt") {
      result |= MOD_ALT;
    } else if (modifier == "control") {
      result |= MOD_CONTROL;
    } else if (modifier == "shift") {
      result |= MOD_SHIFT;
    } else if (modifier == "meta") {
      result |= MOD_WIN;
    } else {
      return std::nullopt;
    }
  }
  return result;
}

}  // namespace air_window_control

#endif  // FLUTTER_PLUGIN_AIR_WINDOW_CONTROL_HOT_KEY_CODEC_H_
