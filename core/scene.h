#ifndef SCENE_H
#define SCENE_H

class Game;

class Scene {
 public:
  virtual ~Scene() {}

  virtual void Update(Game* game) = 0;

  virtual void Draw(Game* game) = 0;
};

#endif