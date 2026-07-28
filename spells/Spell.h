#ifndef SPELL_H
#define SPELL_H

#include <string>

class Character;
class Enemy;
class Projectile;

class Spell {
 public:
  Spell(std::string name, int damage, int magicCost);

  virtual ~Spell();

  virtual Projectile* Cast(Character* caster, Enemy* target) = 0;

  std::string GetName();

  int GetDamage();

  int GetMagicCost();

 protected:
  std::string name;

  int damage;

  int magicCost;
};

#endif