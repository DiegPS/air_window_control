#ifndef FLUTTER_PLUGIN_AIR_WINDOW_CONTROL_PLUGIN_H_
#define FLUTTER_PLUGIN_AIR_WINDOW_CONTROL_PLUGIN_H_

#include <flutter/method_channel.h>
#include <flutter/plugin_registrar_windows.h>

#include <memory>

namespace air_window_control {

class AirWindowControlPlugin : public flutter::Plugin {
 public:
  static void RegisterWithRegistrar(flutter::PluginRegistrarWindows *registrar);

  AirWindowControlPlugin(HWND child_hwnd,
      std::unique_ptr<flutter::MethodChannel<flutter::EncodableValue>> channel);

  virtual ~AirWindowControlPlugin();

  AirWindowControlPlugin(const AirWindowControlPlugin&) = delete;
  AirWindowControlPlugin& operator=(const AirWindowControlPlugin&) = delete;

  void HandleMethodCall(
      const flutter::MethodCall<flutter::EncodableValue> &method_call,
      std::unique_ptr<flutter::MethodResult<flutter::EncodableValue>> result);

 private:
  HWND GetRootHwnd() const;

  HWND child_hwnd_;
  std::unique_ptr<flutter::MethodChannel<flutter::EncodableValue>> channel_;
};

}  // namespace air_window_control

#endif  // FLUTTER_PLUGIN_AIR_WINDOW_CONTROL_PLUGIN_H_
