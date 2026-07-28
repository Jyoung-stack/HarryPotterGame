#include "Dementor.h"

#include "../player/Character.h"

Dementor::Dementor() : Enemy("Dementor", 130, 16) {
  attackName = "Black Fog Attack";
  speed = 2.1f;
  attackRange = 100.0f;
  attackCooldown = 1.0f;
}

void Dementor::Attack(Character* player) {
  if (player == nullptr) {
    return;
  }

  player->TakeDamage(attack);
  player->DrainMagic(12);
}
