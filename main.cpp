#include "core/game.h"

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>

void MainLoop(void* game) {
  static_cast<Game*>(game)->Tick();
}
#endif

int main() {
#ifdef __EMSCRIPTEN__
  Game* game = new Game();
  emscripten_set_main_loop_arg(MainLoop, game, 0, 1);
#else
  Game game;

  game.Run();
#endif

  return 0;
}
