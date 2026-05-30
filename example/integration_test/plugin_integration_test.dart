import 'package:flutter_test/flutter_test.dart';
import 'package:integration_test/integration_test.dart';

import 'package:air_window_control/air_window_control.dart';

void main() {
  IntegrationTestWidgetsFlutterBinding.ensureInitialized();

  testWidgets('airWindow singleton exists', (WidgetTester tester) async {
    expect(airWindow, isNotNull);
  });
}
