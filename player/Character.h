#ifndef CHARACTER_H
#define CHARACTER_H

#include "../core/Entity.h"

#include <string>

class Character : public Entity {
 public:
  Character(std::string name, int hp, int magic);
  virtual ~Character();
  void Update() override;
  void Draw() override;
  void TakeDamage(int damage);
  bool UseMagic(int amount);
  bool HasMagic(int amount);
  bool ActivateShield();
  void ApplyDefenseBoost(float duration);
  void ApplySlow(float duration);
  void UpdateShield();
  bool HasShield();
  bool HasDefenseBoost();
  bool IsSlowed();
  bool IsDead();
  std::string GetName();
  int GetHP();
  int GetMagic();
  void RestoreHealth(int amount);
  void RestoreMagic(int amount);
  void DrainMagic(int amount);
  void Defeat();
  void Reset();

 protected:
  std::string name;
  int hp;
  int magic;
  float speed;
  int maxHp;
  int maxMagic;
  bool shieldActive;
  float shieldTimer;
  float defenseBoostTimer;
  float slowTimer;
};

#endif
