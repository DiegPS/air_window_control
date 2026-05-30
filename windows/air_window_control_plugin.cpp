#include "air_window_control_plugin.h"

#include <dwmapi.h>
#include <windows.h>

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

LONG g_saved_style = 0;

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

  if (method == "setFrameless") {
    if (enabled) {
      g_saved_style = GetWindowLong(hwnd, GWL_STYLE);
      const LONG new_style =
          (g_saved_style & ~(WS_OVERLAPPEDWINDOW)) | WS_POPUP;
      SetWindowLong(hwnd, GWL_STYLE, new_style);

      DWMNCRENDERINGPOLICY policy = DWMNCRP_DISABLED;
      DwmSetWindowAttribute(hwnd, DWMWA_NCRENDERING_POLICY,
                            &policy, sizeof(policy));

      SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
                   SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER |
                   SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
    } else {
      if (g_saved_style != 0) {
        SetWindowLong(hwnd, GWL_STYLE, g_saved_style);
        g_saved_style = 0;
      }

      DWMNCRENDERINGPOLICY policy = DWMNCRP_USEWINDOWSTYLE;
      DwmSetWindowAttribute(hwnd, DWMWA_NCRENDERING_POLICY,
                            &policy, sizeof(policy));

      SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
                   SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER |
                   SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
    }
    result->Success();
    return;
  }

  if (method == "setClickThrough") {
    const LONG exstyle = GetWindowLong(hwnd, GWL_EXSTYLE);
    SetWindowLong(hwnd, GWL_EXSTYLE,
                  enabled
                      ? (exstyle | WS_EX_LAYERED | WS_EX_TRANSPARENT)
                      : (exstyle & ~(WS_EX_LAYERED | WS_EX_TRANSPARENT)));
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

    if (enabled) {
      LONG_PTR exstyle = GetWindowLongPtr(hwnd, GWL_EXSTYLE);
      if (!(exstyle & WS_EX_LAYERED)) {
        SetWindowLongPtr(hwnd, GWL_EXSTYLE, exstyle | WS_EX_LAYERED);
        OutputDebugStringA(
            "[AirWindow] Added WS_EX_LAYERED for excludeFromCapture\n");
      }
    }

    DWORD affinity = enabled ? WDA_EXCLUDEFROMCAPTURE : WDA_NONE;
    BOOL ok = SetWindowDisplayAffinity(hwnd, affinity);

    if (!ok) {
      char err[256];
      snprintf(err, sizeof(err),
               "[AirWindow] SetWindowDisplayAffinity(%lu) FAILED, "
               "GetLastError=%lu\n",
               (unsigned long)affinity, (unsigned long)GetLastError());
      OutputDebugStringA(err);
      result->Success(flutter::EncodableValue(false));
      return;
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
