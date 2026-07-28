#ifndef ENEMY_H
#define ENEMY_H

#include "../core/Entity.h"

#include <string>

class Character;

class Enemy : public Entity {
 public:
  Enemy(std::string name, int hp, int attack);

  virtual ~Enemy();

  // AI更新

  using Entity::Update;

  virtual void Update(Character* player);

  void MoveToward(float targetX, float targetY);

  // 攻击玩家

  virtual void Attack(Character* player);

  // 绘制

  void Draw() override;

  // 受到伤害

  void TakeDamage(int damage);

  bool IsDead();

  std::string GetName();

  std::string GetAttackName();

  int GetHP();

  int GetAttack();

  void SetAttackCooldown(float cooldown);

  void ApplyStun(float duration);

  bool IsStunned();

  void Reset();

 protected:
  std::string name;

  std::string attackName;

  int hp;

  int attack;

  float speed;

  int maxHp;

  // 攻击距离

  float attackRange;

  // 攻击冷却

  float attackCooldown;

  float attackTimer;

  float stunTimer;
};

#endif
