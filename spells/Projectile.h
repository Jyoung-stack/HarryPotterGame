#ifndef PROJECTILE_H
#define PROJECTILE_H

#include "../core/Entity.h"

class Enemy;

class Projectile : public Entity {
 public:
  Projectile(float startX,
             float startY,
             float targetX,
             float targetY,
             int damage);

  ~Projectile();

  // 每帧移动

  void Update() override;

  // 绘制

  void Draw() override;

  // 是否击中敌人

  bool CheckHit(Enemy* enemy);

  bool IsActive();

 private:
  float dx;

  float dy;

  float speed;

  int damage;

  bool active;
};

#endif