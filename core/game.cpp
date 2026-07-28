#include "game.h"
#include "../scene/BattleScene.h"
#include "../scene/CharacterScene.h"
#include "../scene/DifficultyScene.h"
#include "../scene/MapScene.h"
#include "../scene/MenuScene.h"
#include "Assets.h"
#include "raylib.h"
Game::Game() {
#ifdef __EMSCRIPTEN__
  SetConfigFlags(FLAG_WINDOW_HIGHDPI);
#endif

  InitWindow(screenWidth, screenHeight, "哈利波特魔法冒险");

  InitAudioDevice();
  Assets::Load();
  Assets::StartBackgroundMusic();
  SetTargetFPS(60);
  player = nullptr;
  currentScene = CreateScene(SceneType::MENU);
  currentMap = nullptr;
  enemy = nullptr;
  battleSystem = nullptr;
  difficulty = Difficulty::LEVEL_ONE;
  beginnerMode = true;
}

Game::~Game() {
  delete currentScene;
  delete player;
  delete currentMap;
  delete enemy;
  delete battleSystem;
  Assets::Unload();
  CloseAudioDevice();
  CloseWindow();
}

void Game::Run() {
#ifndef __EMSCRIPTEN__
  while (!WindowShouldClose()) {
    Tick();
  }
#endif
}

void Game::Tick() {
  Assets::UpdateBackgroundMusic();
  currentScene->Update(this);
  BeginDrawing();
  ClearBackground(BLACK);
  currentScene->Draw(this);
  EndDrawing();
}

void Game::ChangeScene(SceneType type) {
  delete currentScene;
  currentScene = CreateScene(type);
}

Scene* Game::CreateScene(SceneType type) {
  switch (type) {
    case SceneType::MENU:

      return new MenuScene();

    case SceneType::DIFFICULTY_SELECT:

      return new DifficultyScene();

    case SceneType::CHARACTER_SELECT:

      return new CharacterSelectScene();

    case SceneType::MAP_SELECT:

      return new MapSelectScene();

    case SceneType::BATTLE:

      return new BattleScene();
  }

  return nullptr;
}

void Game::SetDifficulty(Difficulty difficulty) {
  this->difficulty = difficulty;
}

Difficulty Game::GetDifficulty() {
  return difficulty;
}

void Game::SetPlayer(Character* character) {
  delete player;

  player = character;
}

Character* Game::GetPlayer() {
  return player;
}

void Game::SetMap(Map* map) {
  delete currentMap;

  currentMap = map;
}

Map* Game::GetMap() {
  return currentMap;
}

void Game::SetEnemy(Enemy* enemy)

{
  delete this->enemy;

  this->enemy = enemy;
}

Enemy* Game::GetEnemy()

{
  return enemy;
}

void Game::SetBattleSystem(BattleSystem* battle) {
  delete battleSystem;

  battleSystem = battle;
}

BattleSystem* Game::GetBattleSystem() {
  return battleSystem;
}

void Game::SetBeginnerMode(bool beginner) {
  beginnerMode = beginner;
}

bool Game::IsBeginnerMode() {
  return beginnerMode;
}
