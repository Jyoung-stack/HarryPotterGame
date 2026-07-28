#ifndef DEMENTOR_H
#define DEMENTOR_H

#include "Enemy.h"

class Dementor : public Enemy {
 public:
  Dementor();

  void Attack(Character* player) override;
};

#endif
