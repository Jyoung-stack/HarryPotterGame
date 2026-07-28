#ifndef EXPELLIARMUS_H
#define EXPELLIARMUS_H

#include "Spell.h"

class Expelliarmus : public Spell {
 public:
  Expelliarmus();

  Projectile* Cast(Character* caster, Enemy* target) override;
};

#endif