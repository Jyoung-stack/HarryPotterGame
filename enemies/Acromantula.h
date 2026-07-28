#ifndef ACROMANTULA_H
#define ACROMANTULA_H

#include "Enemy.h"

class Acromantula : public Enemy {
 public:
  Acromantula();

  void Attack(Character* player) override;
};

#endif
