#ifndef EVENT_HANDLER_H
#define EVENT_HANDLER_H

#include "core/input.h"

// ============================================================
//   ОБРАБОТЧИК ВВОДА
// ============================================================
//
// Больше не привязан к SDL_Keycode.
//
// Работает с общим типом InputKey:
//
//   - SDL keyboard -> InputKey
//   - GPIO buttons -> InputKey
//   - web commands -> InputKey
//
// ============================================================

void handle_keydown(InputKey key, int& selected);

#endif // EVENT_HANDLER_H