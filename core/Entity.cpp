#include "Entity.h"

Entity::Entity(float x, float y, float width, float height) {
  this->x = x;
  this->y = y;
  this->width = width;

  this->height = height;
}
Entity::~Entity() {}
void Entity::Update() {}
void Entity::Draw() {
  DrawRectangle(x, y, width, height, WHITE);
}
void Entity::Move(float dx, float dy) {
  x += dx;
  y += dy;
}

void Entity::SetPosition(float newX, float newY) {
  x = newX;
  y = newY;
}

bool Entity::CheckCollision(Entity* other) {
  Rectangle a = {x, y, width, height};

  Rectangle b = {other->x, other->y, other->width, other->height};
  return CheckCollisionRecs(a, b);
}

float Entity::GetX() {
  return x;
}

float Entity::GetY() {
  return y;
}

float Entity::GetX() const {
  return x;
}

float Entity::GetY() const {
  return y;
}

float Entity::GetWidth() const {
  return width;
}

float Entity::GetHeight() const {
  return height;
}
