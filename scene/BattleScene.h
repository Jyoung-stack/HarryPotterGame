#ifndef BATTLE_SCENE_H
#define BATTLE_SCENE_H

#include <string>
#include <vector>
#include "../core/scene.h"
#include "../spells/Expelliarmus.h"
#include "../spells/Incendio.h"
#include "../spells/Projectile.h"
#include "../spells/Protego.h"
#include "raylib.h"

class BattleSystem;
class Character;
class Enemy;

class BattleScene : public Scene {
 public:
  BattleScene();

  ~BattleScene();

  void Update(Game* game) override;

  void Draw(Game* game) override;

 private:
  void ClearProjectiles();

  void RestartBattle(Game* game);

  void ReturnToMenu(Game* game);

  bool HasNextDifficulty(Game* game);

  void ChallengeNextDifficulty(Game* game);

  void DrawBattlefield(Game* game);

  void DrawBattleIntro(Game* game);

  void DrawBattleResult(Game* game);

  void DrawGoal();

  void DrawDeathEaterCaster();

  void DrawDementorFog(Enemy* enemy, Character* player);

  void DrawDementorNet();

  void DrawFilchCatAttackEffect();

  void CheckGoalReached(Character* player);

  void UpdateEnemyInterception(Enemy* enemy, Character* player);

  void UpdateDeathEaterCaster(Character* player);

  void UpdateDementorNet(Enemy* enemy, Character* player);

  void TriggerFilchCatAttackEffect(Enemy* enemy, Character* player);

  Enemy* CreateEnemyForMap(Game* game);

  void SetupMapMechanics(Game* game);

  struct MapObstacle {
    Rectangle bounds;
    Vector2 velocity;
    Color color;
    std::string name;
    int damage;
    Rectangle homeBounds;
  };

  struct FelixFelicisPickup {
    Rectangle bounds;
    bool collected;
  };

  struct DarkSpellZone {
    bool active;
    float timer;
    Rectangle bounds;
    std::string name;
    int damage;
    Color color;
    Vector2 velocity;
  };

  struct SpecialEffect {
    bool active;
    float timer;
    Vector2 position;
    Color color;
    std::string name;
  };

  struct BounceEffect {
    bool active;
    float timer;
    Vector2 position;
    Color color;
  };

  struct CatAttackEffect {
    bool active;
    float timer;
    float cooldown;
    Vector2 position;
    Vector2 velocity;
    Vector2 start;
  };

  struct DementorNetEffect {
    bool active;
    bool damaged;
    float timer;
    float cooldown;
    Rectangle bounds;
    Vector2 velocity;
  };

  struct VenomEffect {
    bool projectileActive;
    bool poolActive;
    bool poolDamaged;
    float castTimer;
    float projectileTimer;
    float poolTimer;
    Rectangle projectileBounds;
    Rectangle poolBounds;
    Vector2 velocity;
    Vector2 start;
    Vector2 target;
    int hitCount;
  };

  bool UpdateMapMechanics(Game* game, Character* player);

  bool IsCastleStaircaseMap();

  bool IsPlayerOnStaircase(Character* player);

  bool UpdateCastleStaircases(Game* game, Character* player);

  void UpdateFilchOnStairRoute(Enemy* enemy, Character* player);

  void ApplyCastleEdgeConstraint(Game* game, Character* player);

  void ResolveIconOverlaps(Game* game, Character* player, Enemy* enemy);

  void ResolveObstacleCollision(Character* player, const MapObstacle& obstacle);

  void KeepEnemyAwayFromObstacles(Enemy* enemy);

  void PlaceFelixFelicisPickups();

  void UpdateFelixFelicisPickups(Character* player);

  void DrawFelixFelicisPickups();

  void DrawMapMechanics();

  void UpdateDeathEaterMagic(Character* player);

  void DrawDeathEaterMagic();

  void UpdateSpiderVenom(Enemy* enemy, Character* player);

  void DrawSpiderVenom();

  void DrawSpecialEffect();

  void DrawBounceEffect();

  void CastPlayerSpecial(Character* player, Enemy* enemy);

  bool CanCastSpell();

  void StartSpellCooldown();

  bool HasObstacleChallenge(Game* game);

  bool HasDeathEaterChallenge(Game* game);

  Rectangle GetPlayerBounds(Character* player);

  void ShowBattleMessage(std::string message);

  int GetBattleIntroStepCount();

  bool initialized;

  BattleSystem* battleSystem;

  std::vector<Projectile*> projectiles;

  Expelliarmus expelliarmus;

  Incendio incendio;

  Protego protego;

  std::vector<MapObstacle> obstacles;

  std::vector<FelixFelicisPickup> felixPickups;

  int felixCollected;

  bool snitchAvailable;

  Rectangle snitchBounds;

  Vector2 snitchVelocity;

  Rectangle goalBounds;

  Rectangle goalReachBounds;

  Rectangle deathEaterBounds;

  Vector2 deathEaterVelocity;

  float hazardDamageCooldown;

  float specialCooldown;

  float spellCooldown;

  float deathEaterCastTimer;

  float staircaseShuffleTimer;

  float enemyContactCooldown;

  int obstacleHitCount;

  int darkSpellHitCount;

  int filchWaypointIndex;

  DarkSpellZone darkSpell;

  SpecialEffect specialEffect;

  BounceEffect bounceEffect;

  CatAttackEffect catAttackEffect;

  DementorNetEffect dementorNetEffect;

  VenomEffect venomEffect;

  std::string battleMessage;

  float battleMessageTimer;

  bool rulesVisible;

  int introStep;
};

#endif
