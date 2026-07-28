#include "Acromantula.h"

#include "../player/Character.h"

Acromantula::Acromantula() : Enemy("Acromantula", 145, 18) {
  attackName = "Venom Web Attack";
  speed = 1.8f;
  attackRange = 95.0f;
  attackCooldown = 1.2f;
}

void Acromantula::Attack(Character* player) {
  if (player == nullptr) {
    return;
  }

  player->TakeDamage(attack);
  player->ApplySlow(1.8f);
}
