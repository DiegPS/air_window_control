enum AirHotKeyModifier {
  alt('alt'),
  control('control'),
  shift('shift'),
  meta('meta');

  const AirHotKeyModifier(this.platformName);

  final String platformName;
}

enum AirHotKey {
  keyA('A'),
  keyB('B'),
  keyC('C'),
  keyD('D'),
  keyE('E'),
  keyF('F'),
  keyG('G'),
  keyH('H'),
  keyI('I'),
  keyJ('J'),
  keyK('K'),
  keyL('L'),
  keyM('M'),
  keyN('N'),
  keyO('O'),
  keyP('P'),
  keyQ('Q'),
  keyR('R'),
  keyS('S'),
  keyT('T'),
  keyU('U'),
  keyV('V'),
  keyW('W'),
  keyX('X'),
  keyY('Y'),
  keyZ('Z'),
  digit0('0'),
  digit1('1'),
  digit2('2'),
  digit3('3'),
  digit4('4'),
  digit5('5'),
  digit6('6'),
  digit7('7'),
  digit8('8'),
  digit9('9'),
  f1('F1'),
  f2('F2'),
  f3('F3'),
  f4('F4'),
  f5('F5'),
  f6('F6'),
  f7('F7'),
  f8('F8'),
  f9('F9'),
  f10('F10'),
  f11('F11'),
  f12('F12'),
  escape('Escape'),
  space('Space'),
  tab('Tab'),
  enter('Enter'),
  backspace('Backspace'),
  insert('Insert'),
  delete('Delete'),
  home('Home'),
  end('End'),
  pageUp('PageUp'),
  pageDown('PageDown'),
  arrowLeft('ArrowLeft'),
  arrowRight('ArrowRight'),
  arrowUp('ArrowUp'),
  arrowDown('ArrowDown');

  const AirHotKey(this.platformName);

  final String platformName;
}

class AirGlobalHotKey {
  const AirGlobalHotKey({
    required this.id,
    required this.key,
    this.modifiers = const {},
  }) : assert(id != '');

  final String id;
  final AirHotKey key;
  final Set<AirHotKeyModifier> modifiers;
}
