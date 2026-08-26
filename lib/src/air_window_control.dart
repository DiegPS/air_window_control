import 'dart:io';

import 'package:flutter/services.dart';

import 'air_global_hot_key.dart';
import 'air_window_listener.dart';

class AirWindowControl {
  AirWindowControl._() {
    _channel.setMethodCallHandler(_methodCallHandler);
  }

  static final AirWindowControl instance = AirWindowControl._();

  final MethodChannel _channel = const MethodChannel(
    'com.airchat/air_window_control',
  );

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
      for (final l in List<AirWindowListener>.of(_listeners)) {
        switch (eventName) {
          case 'captureProtectionChanged':
            l.onCaptureProtectionChanged(
              call.arguments['enabled'] as bool? ?? false,
            );
          case 'globalHotKeyPressed':
            l.onGlobalHotKeyPressed(call.arguments['id'] as String);
        }
      }
    }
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
    final result = await _channel.invokeMethod<bool>('setExcludeFromCapture', {
      'enabled': enabled,
    });
    return result ?? false;
  }

  /// Registers a system-wide shortcut and reports activations to
  /// [AirWindowListener.onGlobalHotKeyPressed].
  ///
  /// Throws [PlatformException] when the identifier is already registered or
  /// the key combination is owned by Windows or another application.
  Future<bool> registerGlobalHotKey(AirGlobalHotKey hotKey) async {
    if (!Platform.isWindows) return false;
    final registered =
        await _channel.invokeMethod<bool>('registerGlobalHotKey', {
      'id': hotKey.id,
      'key': hotKey.key.platformName,
      'modifiers': hotKey.modifiers
          .map((modifier) => modifier.platformName)
          .toList(growable: false),
    });
    return registered ?? false;
  }

  /// Unregisters a previously registered system-wide shortcut.
  Future<void> unregisterGlobalHotKey(String id) async {
    if (!Platform.isWindows) return;
    await _channel.invokeMethod<void>('unregisterGlobalHotKey', {'id': id});
  }

  /// Unregisters every system-wide shortcut owned by this plugin instance.
  Future<void> unregisterAllGlobalHotKeys() async {
    if (!Platform.isWindows) return;
    await _channel.invokeMethod<void>('unregisterAllGlobalHotKeys');
  }
}

final airWindow = AirWindowControl.instance;
