import 'dart:io';

import 'package:flutter/services.dart';

import 'air_window_listener.dart';

class AirWindowControl {
  AirWindowControl._() {
    _channel.setMethodCallHandler(_methodCallHandler);
  }

  static final AirWindowControl instance = AirWindowControl._();

  final MethodChannel _channel =
      const MethodChannel('com.airchat/air_window_control');

  final List<AirWindowListener> _listeners = [];

  void addListener(AirWindowListener listener) {
    _listeners.add(listener);
  }

  void removeListener(AirWindowListener listener) {
    _listeners.remove(listener);
  }

  Future<void> _methodCallHandler(MethodCall call) async {
    if (call.method == 'onEvent') {
      final eventName = call.arguments['eventName'] as String;
      for (final l in _listeners) {
        switch (eventName) {
          case 'captureProtectionChanged':
            l.onCaptureProtectionChanged(
                call.arguments['enabled'] as bool? ?? false);
        }
      }
    }
  }

  /// Frameless real: quita WS_OVERLAPPEDWINDOW, deshabilita shadow DWM.
  /// Igual a Wails: Frameless:true + DisableFramelessWindowDecorations:true.
  /// Solo tiene efecto en Windows.
  Future<void> setFrameless(bool enabled) async {
    if (!Platform.isWindows) return;
    await _channel.invokeMethod('setFrameless', {'enabled': enabled});
  }

  /// Activa/desactiva click-through (WS_EX_TRANSPARENT | WS_EX_LAYERED).
  /// Solo tiene efecto en Windows.
  Future<void> setClickThrough(bool enabled) async {
    if (!Platform.isWindows) return;
    await _channel.invokeMethod('setClickThrough', {'enabled': enabled});
  }

  /// Oculta la ventana de capturas/OBS/screen share via
  /// SetWindowDisplayAffinity (WDA_EXCLUDEFROMCAPTURE).
  /// Solo tiene efecto en Windows.
  /// Retorna true si se aplico inmediatamente, false si se difirio (ventana
  /// aun no visible).
  Future<bool> setExcludeFromCapture(bool enabled) async {
    if (!Platform.isWindows) return false;
    final result = await _channel.invokeMethod<bool>(
        'setExcludeFromCapture', {'enabled': enabled});
    return result ?? false;
  }
}

final airWindow = AirWindowControl.instance;
