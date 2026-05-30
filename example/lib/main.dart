import 'package:flutter/material.dart';

import 'package:air_window_control/air_window_control.dart';

void main() {
  runApp(const MyApp());
}

class MyApp extends StatefulWidget {
  const MyApp({super.key});

  @override
  State<MyApp> createState() => _MyAppState();
}

class _MyAppState extends State<MyApp> {
  @override
  Widget build(BuildContext context) {
    return MaterialApp(
      home: Scaffold(
        appBar: AppBar(
          title: const Text('Air Window Control'),
        ),
        body: Center(
          child: Column(
            mainAxisAlignment: MainAxisAlignment.center,
            children: [
              ElevatedButton(
                onPressed: () async {
                  await airWindow.setClickThrough(true);
                },
                child: const Text('Enable Click-Through'),
              ),
              ElevatedButton(
                onPressed: () async {
                  await airWindow.setClickThrough(false);
                },
                child: const Text('Disable Click-Through'),
              ),
              ElevatedButton(
                onPressed: () async {
                  await airWindow.setExcludeFromCapture(true);
                },
                child: const Text('Enable Anti-Capture'),
              ),
              ElevatedButton(
                onPressed: () async {
                  await airWindow.setExcludeFromCapture(false);
                },
                child: const Text('Disable Anti-Capture'),
              ),
            ],
          ),
        ),
      ),
    );
  }
}
