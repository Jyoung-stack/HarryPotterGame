#include "Filch.h"

Filch::Filch() : Enemy("Argus Filch", 105, 12) {
  attackName = "Cat Attack";
  speed = 2.4f;
  attackRange = 75.0f;
  attackCooldown = 0.8f;
}
