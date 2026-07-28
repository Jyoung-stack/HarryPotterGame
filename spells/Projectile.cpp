#include "Projectile.h"

#include "../enemies/Enemy.h"

#include "raylib.h"

#include <cmath>

Projectile::Projectile(float startX,
                       float startY,
                       float targetX,
                       float targetY,
                       int damage)
    : Entity(startX, startY, 15, 15)

{
  float dirX = targetX - startX;

  float dirY = targetY - startY;

  float length = sqrt(dirX * dirX + dirY * dirY);

  if (length != 0) {
    dx = dirX / length;

    dy = dirY / length;

  } else {
    dx = 0;

    dy = 0;
  }

  speed = 8.0f;

  this->damage = damage;

  active = true;
}

Projectile::~Projectile() {}

void Projectile::Update() {
  if (!active)
    return;

  Move(dx * speed, dy * speed);

  // 飞出屏幕销毁

  if (x < 0 || x > 1200 || y < 0 || y > 800) {
    active = false;
  }
}

void Projectile::Draw() {
  if (active) {
    Vector2 center = {x + width / 2, y + height / 2};
    Vector2 tail = {center.x - dx * 34.0f, center.y - dy * 34.0f};
    Vector2 spark = {center.x - dx * 18.0f + dy * 8.0f,
                     center.y - dy * 18.0f - dx * 8.0f};

    DrawLineEx(tail, center, 12, Fade(ORANGE, 0.28f));
    DrawLineEx(tail, center, 5, Fade(YELLOW, 0.62f));
    DrawCircle(center.x + 3, center.y + 4, 16, Fade(BLACK, 0.20f));
    DrawCircle(center.x, center.y, 15, Fade(ORANGE, 0.24f));
    DrawCircle(center.x, center.y, 10, Fade(YELLOW, 0.62f));
    DrawCircle(center.x, center.y, 5, WHITE);
    DrawCircle(spark.x, spark.y, 3, Fade(RAYWHITE, 0.78f));
    DrawCircleLines(center.x, center.y, 18, Fade(ORANGE, 0.78f));
  }
}

bool Projectile::CheckHit(Enemy* enemy) {
  if (!active)
    return false;

  if (CheckCollision(enemy)) {
    enemy->TakeDamage(damage);

    active = false;

    return true;
  }

  return false;
}

bool Projectile::IsActive() {
  return active;
}
