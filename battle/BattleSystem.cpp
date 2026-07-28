#include "BattleSystem.h"

#include "../player/Character.h"

#include "../enemies/Enemy.h"

#include "../spells/Projectile.h"

BattleSystem::BattleSystem(Character* player, Enemy* enemy) {
  this->player = player;

  this->enemy = enemy;

  state = BattleState::RUNNING;
}

BattleSystem::~BattleSystem() {}

void BattleSystem::Update() {
  if (state != BattleState::RUNNING)
    return;

  /*
      检查玩家死亡

  */

  if (player->IsDead()) {
    state = BattleState::PLAYER_LOSE;

    return;
  }
}

void BattleSystem::CheckProjectileHit(Projectile* projectile) {
  if (projectile == nullptr)
    return;

  projectile->CheckHit(enemy);
}

BattleState BattleSystem::GetState() {
  return state;
}

void BattleSystem::SetState(BattleState state) {
  this->state = state;
}

Character* BattleSystem::GetPlayer() {
  return player;
}

Enemy* BattleSystem::GetEnemy() {
  return enemy;
}
