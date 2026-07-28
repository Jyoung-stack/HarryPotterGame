#ifndef BATTLE_SYSTEM_H
#define BATTLE_SYSTEM_H

class Character;
class Enemy;
class Projectile;

enum class BattleState {

  RUNNING,

  PLAYER_WIN,

  PLAYER_LOSE

};

class BattleSystem {
 public:
  BattleSystem(Character* player, Enemy* enemy);

  ~BattleSystem();

  // 每帧更新战斗状态

  void Update();

  // 添加飞弹

  void CheckProjectileHit(Projectile* projectile);

  // 当前战斗状态

  BattleState GetState();

  void SetState(BattleState state);

  Character* GetPlayer();

  Enemy* GetEnemy();

 private:
  Character* player;

  Enemy* enemy;

  BattleState state;
};

#endif
