#ifndef PROTEGO_H
#define PROTEGO_H

#include "Spell.h"

class Protego : public Spell {
 public:
  Protego();

  Projectile* Cast(Character* caster, Enemy* target) override;
};

#endif