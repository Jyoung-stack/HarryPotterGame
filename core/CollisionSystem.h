#ifndef COLLISION_SYSTEM_H
#define COLLISION_SYSTEM_H

class Entity;

class CollisionSystem {
 public:
  static bool CheckCollision(const Entity* a, const Entity* b);
};

#endif