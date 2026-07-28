#ifndef GAME_H
#define GAME_H

#include "Difficulty.h"
#include "scene.h"
#include "sceneType.h"

#include "../battle/BattleSystem.h"
#include "../enemies/Enemy.h"
#include "../maps/Map.h"
#include "../player/Character.h"

class Game {
 public:
  Game();
  ~Game();
  void Run();
  void Tick();
  void ChangeScene(SceneType type);
  void SetDifficulty(Difficulty difficulty);
  Difficulty GetDifficulty();
  void SetPlayer(Character* character);
  Character* GetPlayer();
  void SetMap(Map* map);
  Map* GetMap();
  void SetEnemy(Enemy* enemy);
  Enemy* GetEnemy();
  void SetBattleSystem(BattleSystem* battle);
  BattleSystem* GetBattleSystem();
  void SetBeginnerMode(bool beginner);
  bool IsBeginnerMode();

 private:
  Scene* currentScene;
  Character* player;
  Map* currentMap;
  Enemy* enemy;
  BattleSystem* battleSystem;
  Difficulty difficulty;
  bool beginnerMode;
  const int screenWidth = 1200;
  const int screenHeight = 800;
  Scene* CreateScene(SceneType type);
};

#endif
