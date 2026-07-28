#ifndef INPUT_H
#define INPUT_H

#include "raylib.h"

namespace Input {

inline bool ConfirmPressed() {
  return IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) ||
         IsKeyPressed(KEY_SPACE);
}

}  // namespace Input

#endif
