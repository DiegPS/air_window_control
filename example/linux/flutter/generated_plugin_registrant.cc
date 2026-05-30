//
//  Generated file. Do not edit.
//

// clang-format off

#include "generated_plugin_registrant.h"

#include <air_window_control/air_window_control_plugin.h>

void fl_register_plugins(FlPluginRegistry* registry) {
  g_autoptr(FlPluginRegistrar) air_window_control_registrar =
      fl_plugin_registry_get_registrar_for_plugin(registry, "AirWindowControlPlugin");
  air_window_control_plugin_register_with_registrar(air_window_control_registrar);
}
