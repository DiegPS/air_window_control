import 'package:air_window_control/air_window_control.dart';
import 'package:flutter/services.dart';
import 'package:flutter_test/flutter_test.dart';

void main() {
  TestWidgetsFlutterBinding.ensureInitialized();

  const channel = MethodChannel('com.airchat/air_window_control');
  final calls = <MethodCall>[];

  setUp(() {
    calls.clear();
    TestDefaultBinaryMessengerBinding.instance.defaultBinaryMessenger
        .setMockMethodCallHandler(channel, (call) async {
      calls.add(call);
      return null;
    });
  });

  tearDown(() {
    TestDefaultBinaryMessengerBinding.instance.defaultBinaryMessenger
        .setMockMethodCallHandler(channel, null);
  });

  test('registers a typed global hot key', () async {
    await airWindow.registerGlobalHotKey(
      const AirGlobalHotKey(
        id: 'toggle-window-mode',
        key: AirHotKey.keyC,
        modifiers: {AirHotKeyModifier.control, AirHotKeyModifier.shift},
      ),
    );

    expect(calls, hasLength(1));
    expect(calls.single.method, 'registerGlobalHotKey');
    expect(calls.single.arguments, {
      'id': 'toggle-window-mode',
      'key': 'C',
      'modifiers': containsAll(['control', 'shift']),
    });
  });

  test('unregisters one or all global hot keys', () async {
    await airWindow.unregisterGlobalHotKey('toggle-window-mode');
    await airWindow.unregisterAllGlobalHotKeys();

    expect(
      calls.map((call) => call.method),
      ['unregisterGlobalHotKey', 'unregisterAllGlobalHotKeys'],
    );
    expect(calls.first.arguments, {'id': 'toggle-window-mode'});
  });
}
