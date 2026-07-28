#ifndef MAP_SELECT_SCENE_H
#define MAP_SELECT_SCENE_H

#include "../core/scene.h"

class MapSelectScene : public Scene {
 public:
  MapSelectScene();

  void Update(Game* game) override;

  void Draw(Game* game) override;

 private:
  int selected;
};

#endif