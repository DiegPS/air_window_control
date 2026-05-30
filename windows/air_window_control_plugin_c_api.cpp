#include "include/air_window_control/air_window_control_plugin_c_api.h"

#include <flutter/plugin_registrar_windows.h>

#include "air_window_control_plugin.h"

void AirWindowControlPluginCApiRegisterWithRegistrar(
    FlutterDesktopPluginRegistrarRef registrar) {
  air_window_control::AirWindowControlPlugin::RegisterWithRegistrar(
      flutter::PluginRegistrarManager::GetInstance()
          ->GetRegistrar<flutter::PluginRegistrarWindows>(registrar));
}
