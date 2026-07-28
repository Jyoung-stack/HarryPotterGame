#include "Incendio.h"

#include "Projectile.h"

#include "../player/Character.h"

#include "../enemies/Enemy.h"

Incendio::Incendio()
    : Spell("Incendio", 50, 30)

{}

Projectile* Incendio::Cast(Character* caster, Enemy* target) {
  if (caster == nullptr || target == nullptr) {
    return nullptr;
  }

  if (!caster->UseMagic(magicCost)) {
    return nullptr;
  }

  Projectile* projectile = new Projectile(

      caster->GetX(),

      caster->GetY(),

      target->GetX(),

      target->GetY(),

      damage

  );

  return projectile;
}