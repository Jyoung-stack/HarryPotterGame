#include "Protego.h"

#include "../player/Character.h"

Protego::Protego()
    : Spell("Protego", 0, 20)

{}

Projectile* Protego::Cast(Character* caster, Enemy* target) {
  (void)target;

  if (caster == nullptr) {
    return nullptr;
  }

  caster->ActivateShield();

  return nullptr;
}
