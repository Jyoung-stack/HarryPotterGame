#include "Spell.h"

Spell::Spell(std::string name, int damage, int magicCost) {
  this->name = name;

  this->damage = damage;

  this->magicCost = magicCost;
}

Spell::~Spell() {}

std::string Spell::GetName() {
  return name;
}

int Spell::GetDamage() {
  return damage;
}

int Spell::GetMagicCost() {
  return magicCost;
}