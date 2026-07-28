#ifndef INCENDIO_H
#define INCENDIO_H

#include "Spell.h"

class Incendio : public Spell {
 public:
  Incendio();

  Projectile* Cast(Character* caster, Enemy* target) override;
};

#endif