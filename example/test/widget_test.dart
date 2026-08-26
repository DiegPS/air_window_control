import 'package:flutter_test/flutter_test.dart';

import 'package:air_window_control_example/main.dart';

void main() {
  testWidgets('shows controls for both native window features', (
    WidgetTester tester,
  ) async {
    await tester.pumpWidget(const MyApp());

    expect(find.text('Air Window Control'), findsOneWidget);
    expect(find.text('Enable Click-Through'), findsOneWidget);
    expect(find.text('Disable Click-Through'), findsOneWidget);
    expect(find.text('Enable Anti-Capture'), findsOneWidget);
    expect(find.text('Disable Anti-Capture'), findsOneWidget);
  });
}
