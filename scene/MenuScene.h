#ifndef MENU_SCENE_H
#define MENU_SCENE_H

#include "../core/scene.h"

class MenuScene : public Scene {
 public:
  MenuScene();

  void Update(Game* game) override;

  void Draw(Game* game) override;

 private:
  int selectedOption;
};

#endif
