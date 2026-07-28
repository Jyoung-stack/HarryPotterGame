#ifndef ENTITY_H
#define ENTITY_H
#include "raylib.h"

class Entity {
 public:
  Entity(float x, float y, float width, float height);
  virtual ~Entity();
  virtual void Update();
  virtual void Draw();
  void Move(float dx, float dy);
  void SetPosition(float newX, float newY);
  bool CheckCollision(Entity* other);
  float GetX();
  float GetY();
  float GetX() const;
  float GetY() const;
  float GetWidth() const;
  float GetHeight() const;

 protected:
  float x;
  float y;
  float width;
  float height;
};

#endif
