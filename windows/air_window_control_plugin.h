#ifndef FLUTTER_PLUGIN_AIR_WINDOW_CONTROL_PLUGIN_H_
#define FLUTTER_PLUGIN_AIR_WINDOW_CONTROL_PLUGIN_H_

#include <flutter/method_channel.h>
#include <flutter/plugin_registrar_windows.h>

#include <map>
#include <memory>
#include <optional>
#include <string>

namespace air_window_control {

class AirWindowControlPlugin : public flutter::Plugin {
 public:
  static void RegisterWithRegistrar(flutter::PluginRegistrarWindows *registrar);

  AirWindowControlPlugin(HWND child_hwnd,
      std::unique_ptr<flutter::MethodChannel<flutter::EncodableValue>> channel,
      flutter::PluginRegistrarWindows* registrar);

  virtual ~AirWindowControlPlugin();

  AirWindowControlPlugin(const AirWindowControlPlugin&) = delete;
  AirWindowControlPlugin& operator=(const AirWindowControlPlugin&) = delete;

  void HandleMethodCall(
      const flutter::MethodCall<flutter::EncodableValue> &method_call,
      std::unique_ptr<flutter::MethodResult<flutter::EncodableValue>> result);

 private:
  struct RegisteredHotKey {
    ATOM native_id;
    std::string public_id;
  };

  HWND GetRootHwnd() const;
  std::optional<LRESULT> HandleWindowProc(HWND hwnd, UINT message,
                                          WPARAM wparam, LPARAM lparam);
  void UnregisterAllGlobalHotKeys();
  void SendGlobalHotKeyEvent(const std::string& id);

  HWND child_hwnd_;
  std::unique_ptr<flutter::MethodChannel<flutter::EncodableValue>> channel_;
  flutter::PluginRegistrarWindows* registrar_;
  int window_proc_delegate_id_ = -1;
  std::map<ATOM, RegisteredHotKey> hot_keys_by_native_id_;
  std::map<std::string, ATOM> native_ids_by_public_id_;
};

}  // namespace air_window_control

#endif  // FLUTTER_PLUGIN_AIR_WINDOW_CONTROL_PLUGIN_H_
