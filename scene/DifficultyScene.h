#ifndef DIFFICULTY_SCENE_H
#define DIFFICULTY_SCENE_H

#include "../core/scene.h"

class DifficultyScene : public Scene {
 public:
  DifficultyScene();

  void Update(Game* game) override;

  void Draw(Game* game) override;

 private:
  int selected;
};

#endif
