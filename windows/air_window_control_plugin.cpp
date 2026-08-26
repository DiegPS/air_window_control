#include "air_window_control_plugin.h"

#include <windows.h>

#include "hot_key_codec.h"
#include "window_style_policy.h"

#ifndef WDA_EXCLUDEFROMCAPTURE
#define WDA_EXCLUDEFROMCAPTURE 0x00000011
#endif

#include <flutter/encodable_value.h>
#include <flutter/method_channel.h>
#include <flutter/plugin_registrar_windows.h>
#include <flutter/standard_method_codec.h>

#include <cstdio>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace air_window_control {

namespace {

bool g_click_through_enabled = false;
bool g_capture_protection_enabled = false;
bool g_had_layered_before_managed_styles = false;

bool ExtractEnabled(const flutter::EncodableValue* args) {
  if (!args) return false;
  const auto* map = std::get_if<flutter::EncodableMap>(args);
  if (!map) return false;
  const auto it = map->find(flutter::EncodableValue("enabled"));
  if (it == map->end()) return false;
  const auto* val = std::get_if<bool>(&it->second);
  return val != nullptr && *val;
}

const flutter::EncodableMap* ExtractMap(const flutter::EncodableValue* args) {
  if (!args) return nullptr;
  return std::get_if<flutter::EncodableMap>(args);
}

std::optional<std::string> ExtractString(const flutter::EncodableMap* map,
                                         const char* key) {
  if (!map) return std::nullopt;
  const auto it = map->find(flutter::EncodableValue(key));
  if (it == map->end()) return std::nullopt;
  const auto* value = std::get_if<std::string>(&it->second);
  if (!value) return std::nullopt;
  return *value;
}

std::optional<std::vector<std::string>> ExtractStringList(
    const flutter::EncodableMap* map, const char* key) {
  if (!map) return std::nullopt;
  const auto it = map->find(flutter::EncodableValue(key));
  if (it == map->end()) return std::nullopt;
  const auto* values = std::get_if<flutter::EncodableList>(&it->second);
  if (!values) return std::nullopt;

  std::vector<std::string> result;
  result.reserve(values->size());
  for (const auto& value : *values) {
    const auto* string_value = std::get_if<std::string>(&value);
    if (!string_value) return std::nullopt;
    result.push_back(*string_value);
  }
  return result;
}

std::optional<std::wstring> Utf8ToWide(const std::string& value) {
  if (value.empty()) return std::nullopt;
  const int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
                                         value.data(),
                                         static_cast<int>(value.size()),
                                         nullptr, 0);
  if (length <= 0) return std::nullopt;
  std::wstring result(length, L'\0');
  if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(),
                          static_cast<int>(value.size()), result.data(),
                          length) != length) {
    return std::nullopt;
  }
  return result;
}

void LogWindowDiag(HWND hwnd, const char* tag) {
  char buf[512];
  LONG_PTR style = GetWindowLongPtr(hwnd, GWL_STYLE);
  LONG_PTR exstyle = GetWindowLongPtr(hwnd, GWL_EXSTYLE);
  HWND parent = GetParent(hwnd);
  HWND owner = GetWindow(hwnd, GW_OWNER);
  snprintf(buf, sizeof(buf),
           "[AirWindow][%s] HWND=%p valid=%d visible=%d "
           "style=0x%08lX exstyle=0x%08lX parent=%p owner=%p\n",
           tag, hwnd, IsWindow(hwnd), IsWindowVisible(hwnd),
           (unsigned long)style, (unsigned long)exstyle, parent, owner);
  OutputDebugStringA(buf);
}

void ApplyManagedExtendedStyles(HWND hwnd, bool click_through,
                                bool capture_protection) {
  const bool was_managed =
      g_click_through_enabled || g_capture_protection_enabled;
  const bool will_be_managed = click_through || capture_protection;
  LONG_PTR exstyle = GetWindowLongPtr(hwnd, GWL_EXSTYLE);

  if (!was_managed && will_be_managed) {
    g_had_layered_before_managed_styles = (exstyle & WS_EX_LAYERED) != 0;
  }

  exstyle = ComposeManagedExtendedStyle(
      exstyle, click_through, capture_protection,
      g_had_layered_before_managed_styles);

  SetWindowLongPtr(hwnd, GWL_EXSTYLE, exstyle);
  g_click_through_enabled = click_through;
  g_capture_protection_enabled = capture_protection;

  if (!will_be_managed) {
    g_had_layered_before_managed_styles = false;
  }
}

}  // namespace

// static
void AirWindowControlPlugin::RegisterWithRegistrar(
    flutter::PluginRegistrarWindows* registrar) {
  auto channel =
      std::make_unique<flutter::MethodChannel<flutter::EncodableValue>>(
          registrar->messenger(), "com.airchat/air_window_control",
          &flutter::StandardMethodCodec::GetInstance());

  HWND child_hwnd = registrar->GetView()->GetNativeWindow();

  auto plugin = std::make_unique<AirWindowControlPlugin>(
      child_hwnd, std::move(channel), registrar);

  registrar->AddPlugin(std::move(plugin));
}

AirWindowControlPlugin::AirWindowControlPlugin(
    HWND child_hwnd,
    std::unique_ptr<flutter::MethodChannel<flutter::EncodableValue>> channel,
    flutter::PluginRegistrarWindows* registrar)
    : child_hwnd_(child_hwnd),
      channel_(std::move(channel)),
      registrar_(registrar) {
  channel_->SetMethodCallHandler(
      [plugin_pointer = this](const auto& call, auto result) {
        plugin_pointer->HandleMethodCall(call, std::move(result));
      });
  window_proc_delegate_id_ = registrar_->RegisterTopLevelWindowProcDelegate(
      [this](HWND hwnd, UINT message, WPARAM wparam,
             LPARAM lparam) -> std::optional<LRESULT> {
        return HandleWindowProc(hwnd, message, wparam, lparam);
      });
}

AirWindowControlPlugin::~AirWindowControlPlugin() {
  UnregisterAllGlobalHotKeys();
  if (registrar_ && window_proc_delegate_id_ >= 0) {
    registrar_->UnregisterTopLevelWindowProcDelegate(
        window_proc_delegate_id_);
  }
}

HWND AirWindowControlPlugin::GetRootHwnd() const {
  return GetAncestor(child_hwnd_, GA_ROOT);
}

std::optional<LRESULT> AirWindowControlPlugin::HandleWindowProc(
    HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam) {
  if (message != WM_HOTKEY) return std::nullopt;
  const auto it = hot_keys_by_native_id_.find(static_cast<ATOM>(wparam));
  if (it == hot_keys_by_native_id_.end()) return std::nullopt;
  SendGlobalHotKeyEvent(it->second.public_id);
  return 0;
}

void AirWindowControlPlugin::SendGlobalHotKeyEvent(const std::string& id) {
  flutter::EncodableMap event;
  event[flutter::EncodableValue("eventName")] =
      flutter::EncodableValue("globalHotKeyPressed");
  event[flutter::EncodableValue("id")] = flutter::EncodableValue(id);
  channel_->InvokeMethod(
      "onEvent",
      std::make_unique<flutter::EncodableValue>(std::move(event)));
}

void AirWindowControlPlugin::UnregisterAllGlobalHotKeys() {
  const HWND hwnd = GetRootHwnd();
  for (const auto& entry : hot_keys_by_native_id_) {
    UnregisterHotKey(hwnd, entry.first);
    GlobalDeleteAtom(entry.first);
  }
  hot_keys_by_native_id_.clear();
  native_ids_by_public_id_.clear();
}

void AirWindowControlPlugin::HandleMethodCall(
    const flutter::MethodCall<flutter::EncodableValue>& method_call,
    std::unique_ptr<flutter::MethodResult<flutter::EncodableValue>> result) {
  const bool enabled = ExtractEnabled(method_call.arguments());
  const std::string& method = method_call.method_name();
  const HWND hwnd = GetRootHwnd();

  if (method == "setClickThrough") {
    ApplyManagedExtendedStyles(hwnd, enabled,
                               g_capture_protection_enabled);
    result->Success();
    return;
  }

  if (method == "setExcludeFromCapture") {
    if (!hwnd || !IsWindow(hwnd)) {
      OutputDebugStringA("[AirWindow] Invalid HWND for excludeFromCapture\n");
      result->Success(flutter::EncodableValue(false));
      return;
    }

    if (!IsWindowVisible(hwnd)) {
      OutputDebugStringA(
          "[AirWindow] HWND not visible, deferring excludeFromCapture\n");
      result->Success(flutter::EncodableValue(false));
      return;
    }

    LogWindowDiag(hwnd,
                  enabled ? "APPLY_EXCLUDE" : "APPLY_NONE");

    const bool previous_capture_protection = g_capture_protection_enabled;
    if (enabled) {
      ApplyManagedExtendedStyles(hwnd, g_click_through_enabled, true);
    }

    DWORD affinity = enabled ? WDA_EXCLUDEFROMCAPTURE : WDA_NONE;
    BOOL ok = SetWindowDisplayAffinity(hwnd, affinity);

    if (!ok) {
      if (enabled) {
        ApplyManagedExtendedStyles(hwnd, g_click_through_enabled,
                                   previous_capture_protection);
      }
      char err[256];
      snprintf(err, sizeof(err),
               "[AirWindow] SetWindowDisplayAffinity(%lu) FAILED, "
               "GetLastError=%lu\n",
               (unsigned long)affinity, (unsigned long)GetLastError());
      OutputDebugStringA(err);
      result->Success(flutter::EncodableValue(false));
      return;
    }

    if (!enabled) {
      ApplyManagedExtendedStyles(hwnd, g_click_through_enabled, false);
    }

    OutputDebugStringA(
        enabled
            ? "[AirWindow] SetWindowDisplayAffinity -> WDA_EXCLUDEFROMCAPTURE OK\n"
            : "[AirWindow] SetWindowDisplayAffinity -> WDA_NONE OK\n");
    result->Success(flutter::EncodableValue(true));
    return;
  }

  if (method == "registerGlobalHotKey") {
    if (!hwnd || !IsWindow(hwnd)) {
      result->Error("native_hot_key_error",
                    "The application window is not available");
      return;
    }
    const auto* args = ExtractMap(method_call.arguments());
    const auto public_id = ExtractString(args, "id");
    const auto key_name = ExtractString(args, "key");
    const auto modifier_names = ExtractStringList(args, "modifiers");
    if (!public_id || public_id->empty() || public_id->size() > 128 ||
        !key_name || !modifier_names) {
      result->Error("invalid_hot_key", "Invalid global hot key arguments");
      return;
    }
    if (native_ids_by_public_id_.count(*public_id) != 0) {
      result->Error("duplicate_hot_key_id",
                    "A global hot key already uses this identifier");
      return;
    }

    const auto virtual_key = VirtualKeyFromName(*key_name);
    const auto modifiers = ModifiersFromNames(*modifier_names);
    if (!virtual_key || !modifiers) {
      result->Error("invalid_hot_key", "Unsupported key or modifier");
      return;
    }

    const auto atom_name = Utf8ToWide(
        "AirWindowControl:" + std::to_string(GetCurrentProcessId()) + ":" +
        *public_id);
    if (!atom_name) {
      result->Error("invalid_hot_key", "The hot key identifier is invalid");
      return;
    }
    const ATOM native_id = GlobalAddAtomW(atom_name->c_str());
    if (native_id == 0) {
      result->Error("native_hot_key_error",
                    "Windows could not allocate a hot key identifier",
                    flutter::EncodableValue(
                        static_cast<int64_t>(GetLastError())));
      return;
    }
    if (!RegisterHotKey(hwnd, native_id, *modifiers, *virtual_key)) {
      const DWORD error = GetLastError();
      GlobalDeleteAtom(native_id);
      result->Error(
          error == ERROR_HOTKEY_ALREADY_REGISTERED ? "hot_key_unavailable"
                                                   : "native_hot_key_error",
          "Windows could not register the global hot key",
          flutter::EncodableValue(static_cast<int64_t>(error)));
      return;
    }

    hot_keys_by_native_id_.emplace(
        native_id, RegisteredHotKey{native_id, *public_id});
    native_ids_by_public_id_.emplace(*public_id, native_id);
    result->Success(flutter::EncodableValue(true));
    return;
  }

  if (method == "unregisterGlobalHotKey") {
    const auto public_id = ExtractString(ExtractMap(method_call.arguments()),
                                         "id");
    if (!public_id || public_id->empty()) {
      result->Error("invalid_hot_key", "A hot key identifier is required");
      return;
    }
    const auto id_it = native_ids_by_public_id_.find(*public_id);
    if (id_it == native_ids_by_public_id_.end()) {
      result->Success();
      return;
    }
    const ATOM native_id = id_it->second;
    if (!UnregisterHotKey(hwnd, native_id)) {
      result->Error("native_hot_key_error",
                    "Windows could not unregister the global hot key",
                    flutter::EncodableValue(
                        static_cast<int64_t>(GetLastError())));
      return;
    }
    GlobalDeleteAtom(native_id);
    hot_keys_by_native_id_.erase(native_id);
    native_ids_by_public_id_.erase(id_it);
    result->Success();
    return;
  }

  if (method == "unregisterAllGlobalHotKeys") {
    UnregisterAllGlobalHotKeys();
    result->Success();
    return;
  }

  result->NotImplemented();
}

}  // namespace air_window_control
