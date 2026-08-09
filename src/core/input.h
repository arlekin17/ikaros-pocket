#ifndef CORE_INPUT_H
#define CORE_INPUT_H

// ============================================================
//   ОБЩИЙ ТИП КНОПОК
// ============================================================
//
// Этот enum используется всеми источниками ввода:
//
//   - SDL-клавиатура на ПК
//   - GPIO-кнопки Waveshare HAT на Raspberry Pi
//   - команды веб-интерфейса
//
// Дальше все они передаются в:
//
//   handle_keydown(InputKey key, int& selected);
//
// ============================================================

enum class InputKey {
    None,

    Up,
    Down,
    Left,
    Right,

    Enter,

    Key1,
    Key2,
    Key3
};

#endif // CORE_INPUT_H
