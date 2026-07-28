#include "CollisionSystem.h"

#include "Entity.h"

bool CollisionSystem::CheckCollision(const Entity* a, const Entity* b) {
  if (a == nullptr || b == nullptr)
    return false;

  return a->GetX() < b->GetX() + b->GetWidth() &&
         a->GetX() + a->GetWidth() > b->GetX() &&
         a->GetY() < b->GetY() + b->GetHeight() &&
         a->GetY() + a->GetHeight() > b->GetY();
}