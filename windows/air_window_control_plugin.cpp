#include "air_window_control_plugin.h"

#include <windows.h>

#include "window_style_policy.h"

#ifndef WDA_EXCLUDEFROMCAPTURE
#define WDA_EXCLUDEFROMCAPTURE 0x00000011
#endif

#include <flutter/encodable_value.h>
#include <flutter/method_channel.h>
#include <flutter/plugin_registrar_windows.h>
#include <flutter/standard_method_codec.h>

#include <cstdio>
#include <memory>
#include <string>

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
      child_hwnd, std::move(channel));

  registrar->AddPlugin(std::move(plugin));
}

AirWindowControlPlugin::AirWindowControlPlugin(
    HWND child_hwnd,
    std::unique_ptr<flutter::MethodChannel<flutter::EncodableValue>> channel)
    : child_hwnd_(child_hwnd), channel_(std::move(channel)) {
  channel_->SetMethodCallHandler(
      [plugin_pointer = this](const auto& call, auto result) {
        plugin_pointer->HandleMethodCall(call, std::move(result));
      });
}

AirWindowControlPlugin::~AirWindowControlPlugin() {}

HWND AirWindowControlPlugin::GetRootHwnd() const {
  return GetAncestor(child_hwnd_, GA_ROOT);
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

  result->NotImplemented();
}

}  // namespace air_window_control
