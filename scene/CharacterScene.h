#ifndef CHARACTER_SELECT_SCENE_H
#define CHARACTER_SELECT_SCENE_H

#include "../core/scene.h"

class CharacterSelectScene : public Scene {
 public:
  CharacterSelectScene();

  void Update(Game* game) override;

  void Draw(Game* game) override;

 private:
  int selected;
};

#endif