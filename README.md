# air_window_control

Native desktop window controls for Flutter. The Windows implementation
supports Click-Through, capture exclusion, and generic system-wide hot keys.

## Global hot keys

The plugin only reports which registered identifier was pressed. Applications
remain responsible for deciding what each shortcut does.

```dart
class WindowShortcuts with AirWindowListener {
  @override
  void onGlobalHotKeyPressed(String id) {
    if (id == 'toggle-overlay-input') {
      // Perform the application action.
    }
  }
}

airWindow.addListener(shortcuts);
await airWindow.registerGlobalHotKey(
  const AirGlobalHotKey(
    id: 'toggle-overlay-input',
    key: AirHotKey.keyC,
    modifiers: {
      AirHotKeyModifier.control,
      AirHotKeyModifier.shift,
    },
  ),
);
```

Registration throws a `PlatformException` if the identifier is duplicated or
the key combination is unavailable. Registrations are automatically released
when the Windows plugin is destroyed and can also be released explicitly:

```dart
await airWindow.unregisterGlobalHotKey('toggle-overlay-input');
await airWindow.unregisterAllGlobalHotKeys();
```

A new Flutter plugin project.

## Getting Started

This project is a starting point for a Flutter
[plug-in package](https://flutter.dev/to/develop-plugins),
a specialized package that includes platform-specific implementation code for
Android and/or iOS.

For help getting started with Flutter development, view the
[online documentation](https://docs.flutter.dev), which offers tutorials,
samples, guidance on mobile development, and a full API reference.

