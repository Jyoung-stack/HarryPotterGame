#include "BattleScene.h"

#include "../core/game.h"

#include "../core/Assets.h"
#include "../player/Character.h"

#include "../core/CollisionSystem.h"
#include "../core/Input.h"
#include "../enemies/Acromantula.h"
#include "../enemies/DeathEater.h"
#include "../enemies/Dementor.h"
#include "../enemies/Enemy.h"
#include "../enemies/Filch.h"
#include "../maps/Map.h"

#include "../battle/BattleSystem.h"

#include "raylib.h"

#include <cmath>

namespace {

Rectangle AddPadding(Rectangle rect, float padding) {
  return Rectangle{rect.x - padding,
                   rect.y - padding,
                   rect.width + padding * 2,
                   rect.height + padding * 2};
}

Vector2 GetOverlapPush(Rectangle mover, Rectangle blocker) {
  Rectangle a = AddPadding(mover, 16.0f);
  Rectangle b = AddPadding(blocker, 16.0f);

  if (!CheckCollisionRecs(a, b)) {
    return Vector2{0, 0};
  }

  float moverCenterX = a.x + a.width / 2;
  float moverCenterY = a.y + a.height / 2;
  float blockerCenterX = b.x + b.width / 2;
  float blockerCenterY = b.y + b.height / 2;
  float overlapX = a.width / 2 + b.width / 2 - fabs(moverCenterX - blockerCenterX);
  float overlapY = a.height / 2 + b.height / 2 - fabs(moverCenterY - blockerCenterY);

  if (overlapX <= 0 || overlapY <= 0) {
    return Vector2{0, 0};
  }

  if (overlapX < overlapY) {
    float direction = (moverCenterX < blockerCenterX) ? -1.0f : 1.0f;
    return Vector2{direction * (overlapX + 2.0f), 0};
  }

  float direction = (moverCenterY < blockerCenterY) ? -1.0f : 1.0f;
  return Vector2{0, direction * (overlapY + 2.0f)};
}

void ClampRectToScreen(Rectangle& rect, float topLimit) {
  if (rect.x < 0) {
    rect.x = 0;
  }

  if (rect.y < topLimit) {
    rect.y = topLimit;
  }

  if (rect.x + rect.width > GetScreenWidth()) {
    rect.x = GetScreenWidth() - rect.width;
  }

  if (rect.y + rect.height > GetScreenHeight()) {
    rect.y = GetScreenHeight() - rect.height;
  }
}

void MoveObstacleOutOfSpawn(Rectangle& bounds) {
  Rectangle spawnSafe = {0,
                         static_cast<float>(GetScreenHeight()) - 150.0f,
                         190.0f,
                         150.0f};
  Rectangle paddedBounds = AddPadding(bounds, 22.0f);

  if (!CheckCollisionRecs(paddedBounds, spawnSafe)) {
    return;
  }

  bounds.x = spawnSafe.x + spawnSafe.width + 28.0f;

  if (bounds.x + bounds.width > GetScreenWidth() - 22.0f) {
    bounds.x = GetScreenWidth() - bounds.width - 22.0f;
  }
}

std::string BattleRuleKey(Game* game) {
  if (game == nullptr) {
    return "";
  }

  Map* map = game->GetMap();
  std::string mapName = map == nullptr ? "Unknown" : map->GetName();
  return mapName + ":" + std::to_string(static_cast<int>(game->GetDifficulty()));
}

bool ShouldShowBattleRulesOnce(Game* game) {
  static std::vector<std::string> seenRuleKeys;
  std::string key = BattleRuleKey(game);

  for (const auto& seenKey : seenRuleKeys) {
    if (seenKey == key) {
      return false;
    }
  }

  seenRuleKeys.push_back(key);
  return true;
}

void DrawTextureCoverInRect(Texture2D* texture, Rectangle dest, Color tint) {
  if (texture == nullptr || texture->id == 0 || dest.width <= 0 || dest.height <= 0) {
    return;
  }

  float sourceWidth = static_cast<float>(texture->width);
  float sourceHeight = static_cast<float>(texture->height);
  float sourceAspect = sourceWidth / sourceHeight;
  float destAspect = dest.width / dest.height;
  Rectangle source = {0, 0, sourceWidth, sourceHeight};

  if (sourceAspect > destAspect) {
    float croppedWidth = sourceHeight * destAspect;
    source.x = (sourceWidth - croppedWidth) / 2.0f;
    source.width = croppedWidth;
  } else {
    float croppedHeight = sourceWidth / destAspect;
    source.y = (sourceHeight - croppedHeight) / 2.0f;
    source.height = croppedHeight;
  }

  DrawTexturePro(*texture, source, dest, Vector2{0, 0}, 0, tint);
}

void DrawImageObstacle(Texture2D* texture,
                       Rectangle visualBounds,
                       Rectangle collisionBounds,
                       Color glow) {
  DrawRectangleRounded(Rectangle{collisionBounds.x + 4,
                                 collisionBounds.y + 6,
                                 collisionBounds.width,
                                 collisionBounds.height},
                       0.20f,
                       8,
                       Fade(BLACK, 0.22f));
  DrawCircle(visualBounds.x + visualBounds.width / 2,
             visualBounds.y + visualBounds.height / 2,
             visualBounds.width * 0.26f,
             Fade(glow, 0.12f));
  DrawTextureCoverInRect(texture, visualBounds, WHITE);
}

void DrawStaircaseSegment(const Rectangle& bounds, bool flip, int levelCount) {
  Rectangle shadow = {bounds.x + 8, bounds.y + 10, bounds.width + 10, bounds.height + 54};
  DrawRectangleRec(shadow, Fade(BLACK, 0.28f));

  Color shellTop = Color{239, 220, 178, 255};
  Color shellMid = Color{196, 153, 97, 255};
  Color shellDark = Color{79, 51, 28, 255};
  Color shellCore = Color{125, 87, 48, 255};
  Color shellGlow = Color{250, 241, 205, 255};

  Rectangle frame = {bounds.x - 6, bounds.y - 42, bounds.width + 12, bounds.height + 56};
  Texture2D* stairsTexture = Assets::GetHogwartsStairsTexture();

  if (stairsTexture != nullptr && stairsTexture->id != 0) {
    Assets::DrawTextureInRect(stairsTexture, frame, Fade(WHITE, 0.16f));
  }

  DrawRectangleRec(frame, Fade(shellCore, 0.78f));
  DrawRectangleLinesEx(frame, 2, Fade(shellGlow, 0.22f));

  float tierBaseY = bounds.y + 8;
  float tierLift = 16.0f;
  float tierDrop = 13.0f;

  for (int i = 0; i < levelCount; ++i) {
    float t = (levelCount <= 1) ? 0.0f : static_cast<float>(i) / (levelCount - 1);
    float slide = flip ? t : 1.0f - t;
    float tierX = bounds.x + slide * 28.0f + i * 6.0f;
    float tierY = tierBaseY - i * tierLift;
    float tierW = bounds.width - i * 38.0f;
    float tierH = 15.0f;
    Rectangle tier = {tierX, tierY, tierW, tierH};
    Rectangle face = {tierX + 4, tierY + 10, tierW - 8, 9};
    Rectangle highlight = {tierX + 5, tierY + 3, tierW - 10, 4};

    DrawRectangleRec(Rectangle{tier.x + 5, tier.y + 6, tier.width, tier.height + 18},
                     Fade(BLACK, 0.22f));
    DrawRectangleGradientV(tier.x,
                           tier.y,
                           tier.width,
                           tier.height,
                           shellTop,
                           shellMid);
    DrawRectangleRec(face, shellCore);
    DrawRectangleRec(highlight, Fade(shellGlow, 0.42f));
    DrawRectangleLinesEx(tier, 1, Fade(shellGlow, 0.60f));

    float posts = tier.width / 28.0f;
    if (posts < 4.0f) {
      posts = 4.0f;
    }

    for (int p = 0; p <= static_cast<int>(posts); ++p) {
      float denom = posts;
      if (denom < 1.0f) {
        denom = 1.0f;
      }

      float ratio = static_cast<float>(p) / denom;
      float railX = flip ? tier.x + tier.width - 10 - ratio * (tier.width - 20)
                         : tier.x + 10 + ratio * (tier.width - 20);
      DrawRectangleRec(Rectangle{railX,
                                 tier.y - 14,
                                 4,
                                 static_cast<float>(16 + i * 2)},
                       shellDark);
      DrawCircle(railX + 2, tier.y - 16, 2.2f, shellGlow);
    }

    DrawLineEx(Vector2{tier.x + 10, tier.y - 6},
               Vector2{tier.x + tier.width - 10, tier.y - 6},
               4,
               shellDark);
    DrawLineEx(Vector2{tier.x + 12, tier.y + tier.height + 2},
               Vector2{tier.x + tier.width - 12, tier.y + tier.height + 2},
               2,
               Fade(shellGlow, 0.52f));

    if (i < levelCount - 1) {
      float nextT = static_cast<float>(i + 1) / levelCount;
      float nextSlide = flip ? nextT : 1.0f - nextT;
      float nextX = bounds.x + nextSlide * 28.0f + (i + 1) * 6.0f;
      float nextY = tierY - tierLift;
      DrawLineEx(Vector2{tier.x + tier.width * 0.86f, tier.y + tierDrop},
                 Vector2{nextX + 16, nextY + 4},
                 3,
                 shellDark);
      DrawLineEx(Vector2{tier.x + tier.width * 0.86f, tier.y + tierDrop},
                 Vector2{nextX + 16, nextY + 4},
                 1,
                 Fade(shellGlow, 0.52f));
    }
  }

  DrawRectangleRec(Rectangle{bounds.x + 6,
                             bounds.y + bounds.height - 2,
                             bounds.width - 12,
                             12},
                   shellDark);
  DrawRectangleRec(Rectangle{bounds.x + 12,
                             bounds.y + bounds.height + 3,
                             bounds.width - 24,
                             4},
                   Fade(shellGlow, 0.32f));
}

}  // namespace

BattleScene::BattleScene() {
  initialized = false;

  battleSystem = nullptr;

  snitchAvailable = false;

  snitchBounds = Rectangle{0, 0, 0, 0};

  snitchVelocity = Vector2{0, 0};

  goalBounds = Rectangle{1096, 158, 50, 50};

  goalReachBounds = AddPadding(goalBounds, 20.0f);

  deathEaterBounds = Rectangle{1014, 196, 42, 52};

  deathEaterVelocity = Vector2{-1.6f, 1.1f};

  hazardDamageCooldown = 0;

  specialCooldown = 0;

  spellCooldown = 0;

  deathEaterCastTimer = 0;

  staircaseShuffleTimer = 0;

  enemyContactCooldown = 0;

  obstacleHitCount = 0;

  darkSpellHitCount = 0;

  filchWaypointIndex = 0;

  felixCollected = 0;

  darkSpell = DarkSpellZone{
      false,
      0,
      Rectangle{0, 0, 0, 0},
      "",
      0,
      WHITE,
      Vector2{0, 0}
  };

  specialEffect = SpecialEffect{false, 0, Vector2{0, 0}, WHITE, ""};

  bounceEffect = BounceEffect{false, 0, Vector2{0, 0}, YELLOW};

  catAttackEffect = CatAttackEffect{
      false,
      0,
      0,
      Vector2{0, 0},
      Vector2{0, 0},
      Vector2{0, 0}
  };

  dementorNetEffect = DementorNetEffect{
      false,
      false,
      0,
      1.0f,
      Rectangle{0, 0, 0, 0},
      Vector2{0, 0}
  };

  venomEffect = VenomEffect{
      false,
      false,
      false,
      0,
      0,
      0,
      Rectangle{0, 0, 0, 0},
      Rectangle{0, 0, 0, 0},
      Vector2{0, 0},
      Vector2{0, 0},
      Vector2{0, 0},
      0
  };

  battleMessage = "";

  battleMessageTimer = 0;

  rulesVisible = false;

  introStep = 0;
}

BattleScene::~BattleScene() {
  ClearProjectiles();

  delete battleSystem;
}

void BattleScene::ClearProjectiles() {
  for (auto projectile : projectiles) {
    delete projectile;
  }

  projectiles.clear();
}

Rectangle GetFelixSafeArea() {
  return Rectangle{130.0f, 170.0f, 900.0f, 500.0f};
}

void BattleScene::RestartBattle(Game* game) {
  Character* player = game->GetPlayer();

  if (player == nullptr) {
    return;
  }

  player->Reset();

  player->SetPosition(70, GetScreenHeight() - 120);

  game->SetEnemy(CreateEnemyForMap(game));

  ClearProjectiles();

  SetupMapMechanics(game);

  delete battleSystem;

  battleSystem = new BattleSystem(player, game->GetEnemy());

  initialized = true;

  introStep = 0;
  rulesVisible = game->IsBeginnerMode() && ShouldShowBattleRulesOnce(game);
}

void BattleScene::ReturnToMenu(Game* game) {
  game->SetEnemy(nullptr);

  game->SetMap(nullptr);

  game->ChangeScene(SceneType::MENU);
}

bool BattleScene::HasNextDifficulty(Game* game) {
  if (game == nullptr) {
    return false;
  }

  return game->GetDifficulty() == Difficulty::LEVEL_ONE ||
         game->GetDifficulty() == Difficulty::LEVEL_TWO;
}

void BattleScene::ChallengeNextDifficulty(Game* game) {
  if (game == nullptr || !HasNextDifficulty(game)) {
    return;
  }

  if (game->GetDifficulty() == Difficulty::LEVEL_ONE) {
    game->SetDifficulty(Difficulty::LEVEL_TWO);
  } else {
    game->SetDifficulty(Difficulty::LEVEL_THREE);
  }

  RestartBattle(game);
}

Enemy* BattleScene::CreateEnemyForMap(Game* game) {
  Map* map = game->GetMap();
  Enemy* enemy = nullptr;

  if (map == nullptr) {
    enemy = new DeathEater();
  } else {
    std::string mapName = map->GetName();

    if (mapName == "Hogwarts Castle") {
      enemy = new Filch();
    } else if (mapName == "Forbidden Forest") {
      enemy = new Acromantula();
    } else if (mapName == "Quidditch Pitch") {
      enemy = new Dementor();
    } else {
      enemy = new DeathEater();
    }
  }

  if (game->GetDifficulty() != Difficulty::LEVEL_THREE && enemy != nullptr) {
    std::string enemyName = enemy->GetName();

    if (enemyName == "Argus Filch") {
      enemy->SetAttackCooldown(0.55f);
    } else if (enemyName == "Acromantula") {
      enemy->SetAttackCooldown(0.85f);
    } else if (enemyName == "Dementor") {
      enemy->SetAttackCooldown(0.70f);
    }
  }

  return enemy;
}

void BattleScene::SetupMapMechanics(Game* game) {
  obstacles.clear();
  felixPickups.clear();

  snitchAvailable = false;
  snitchBounds = Rectangle{0, 0, 0, 0};
  snitchVelocity = Vector2{0, 0};
  goalBounds = Rectangle{1096, 158, 50, 50};
  goalReachBounds = AddPadding(goalBounds, 20.0f);
  deathEaterBounds = Rectangle{1014, 196, 42, 52};
  deathEaterVelocity = Vector2{-1.6f, 1.1f};
  hazardDamageCooldown = 0;
  specialCooldown = 0;
  spellCooldown = 0;
  deathEaterCastTimer = 0;
  staircaseShuffleTimer = 0.9f;
  enemyContactCooldown = 0;
  obstacleHitCount = 0;
  darkSpellHitCount = 0;
  filchWaypointIndex = 0;
  felixCollected = 0;
  darkSpell.active = false;
  darkSpell.velocity = Vector2{0, 0};
  specialEffect.active = false;
  bounceEffect.active = false;
  catAttackEffect = CatAttackEffect{
      false,
      0,
      0,
      Vector2{0, 0},
      Vector2{0, 0},
      Vector2{0, 0}
  };
  dementorNetEffect = DementorNetEffect{
      false,
      false,
      0,
      1.0f,
      Rectangle{0, 0, 0, 0},
      Vector2{0, 0}
  };
  venomEffect = VenomEffect{
      false,
      false,
      false,
      1.2f,
      0,
      0,
      Rectangle{0, 0, 0, 0},
      Rectangle{0, 0, 0, 0},
      Vector2{0, 0},
      Vector2{0, 0},
      Vector2{0, 0},
      0
  };
  battleMessage = "";
  battleMessageTimer = 0;
  introStep = 0;

  Map* map = game->GetMap();

  if (map == nullptr) {
    return;
  }

  std::string mapName = map->GetName();

  if (!HasObstacleChallenge(game)) {
    PlaceFelixFelicisPickups();
    return;
  }

  if (mapName == "Hogwarts Castle") {
    obstacles.push_back(MapObstacle{Rectangle{250, 665, 245, 34},
                                    Vector2{0.85f, -0.20f},
                                    BROWN,
                                    "Moving Staircase",
                                    8});
    obstacles.push_back(MapObstacle{Rectangle{410, 585, 250, 34},
                                    Vector2{-0.65f, 0.55f},
                                    BROWN,
                                    "Moving Staircase",
                                    8});
    obstacles.push_back(MapObstacle{Rectangle{585, 500, 240, 34},
                                    Vector2{0.75f, -0.45f},
                                    BROWN,
                                    "Moving Staircase",
                                    8});
    obstacles.push_back(MapObstacle{Rectangle{735, 410, 245, 34},
                                    Vector2{-0.55f, -0.35f},
                                    BROWN,
                                    "Moving Staircase",
                                    8});
    obstacles.push_back(MapObstacle{Rectangle{820, 315, 235, 34},
                                    Vector2{0.55f, 0.45f},
                                    BROWN,
                                    "Moving Staircase",
                                    8});
    obstacles.push_back(MapObstacle{Rectangle{970, 225, 185, 34},
                                    Vector2{-0.45f, 0.40f},
                                    BROWN,
                                    "Moving Staircase",
                                    8});
  } else if (mapName == "Forbidden Forest") {
    obstacles.push_back(MapObstacle{Rectangle{340, 170, 32, 180},
                                    Vector2{0, 1.5f},
                                    DARKGREEN,
                                    "Moving Plant",
                                    10});
    obstacles.push_back(MapObstacle{Rectangle{590, 430, 220, 30},
                                    Vector2{1.6f, 0},
                                    DARKGREEN,
                                    "Moving Plant",
                                    10});
    obstacles.push_back(MapObstacle{Rectangle{900, 240, 34, 190},
                                    Vector2{0, -1.3f},
                                    DARKGREEN,
                                    "Moving Plant",
                                    10});
    obstacles.push_back(MapObstacle{Rectangle{450, 575, 190, 28},
                                    Vector2{-1.2f, 0.7f},
                                    DARKGREEN,
                                    "Moving Plant",
                                    10});
    obstacles.push_back(MapObstacle{Rectangle{760, 180, 36, 150},
                                    Vector2{0.9f, 1.0f},
                                    DARKGREEN,
                                    "Moving Plant",
                                    10});
  } else if (mapName == "Quidditch Pitch") {
    obstacles.push_back(MapObstacle{Rectangle{640, 330, 42, 42},
                                    Vector2{2.5f, 1.9f},
                                    MAROON,
                                    "Bludger",
                                    14});
    snitchAvailable = true;
    snitchBounds = Rectangle{610, 160, 28, 28};
    snitchVelocity = Vector2{2.8f, 1.75f};
  }

  for (auto& obstacle : obstacles) {
    MoveObstacleOutOfSpawn(obstacle.bounds);
    obstacle.homeBounds = obstacle.bounds;
  }

  PlaceFelixFelicisPickups();

  Enemy* enemy = game->GetEnemy();

  if (mapName == "Hogwarts Castle" && enemy != nullptr &&
      enemy->GetName() == "Argus Filch" && obstacles.size() > 2) {
    Rectangle patrolStart = obstacles[2].bounds;
    enemy->SetPosition(patrolStart.x + patrolStart.width / 2 -
                           enemy->GetWidth() / 2,
                       patrolStart.y + patrolStart.height / 2 -
                           enemy->GetHeight() / 2);
    filchWaypointIndex = 3;
  }
}

Rectangle BattleScene::GetPlayerBounds(Character* player) {
  return Rectangle{
      player->GetX(),
      player->GetY(),
      player->GetWidth(),
      player->GetHeight()
  };
}

void BattleScene::ShowBattleMessage(std::string message) {
  battleMessage = message;
  battleMessageTimer = 1.8f;
}

int BattleScene::GetBattleIntroStepCount() {
  return 3;
}

void BattleScene::CheckGoalReached(Character* player) {
  if (battleSystem == nullptr) {
    return;
  }

  Rectangle playerBounds = GetPlayerBounds(player);

  if (CheckCollisionRecs(playerBounds, goalReachBounds)) {
    if (felixCollected < 2) {
      ShowBattleMessage(TextFormat("还需要福灵剂！已收集 %d/3，至少需要 2 个",
                                   felixCollected));
      return;
    }

    battleSystem->SetState(BattleState::PLAYER_WIN);
    ShowBattleMessage("福灵剂足够，与海德薇汇合胜利！");
    return;
  }

  Vector2 playerCenter = {
      playerBounds.x + playerBounds.width / 2,
      playerBounds.y + playerBounds.height / 2
  };
  Vector2 goalCenter = {
      goalBounds.x + goalBounds.width / 2,
      goalBounds.y + goalBounds.height / 2
  };
  float dx = playerCenter.x - goalCenter.x;
  float dy = playerCenter.y - goalCenter.y;
  float distance = sqrt(dx * dx + dy * dy);

  if (distance <= 58.0f) {
    if (felixCollected < 2) {
      ShowBattleMessage(TextFormat("还需要福灵剂！已收集 %d/3，至少需要 2 个",
                                   felixCollected));
      return;
    }

    battleSystem->SetState(BattleState::PLAYER_WIN);
    ShowBattleMessage("福灵剂足够，与海德薇汇合胜利！");
  }
}

void BattleScene::UpdateEnemyInterception(Enemy* enemy, Character* player) {
  Vector2 playerCenter = {
      player->GetX() + player->GetWidth() / 2,
      player->GetY() + player->GetHeight() / 2
  };
  Vector2 goalCenter = {
      goalBounds.x + goalBounds.width / 2,
      goalBounds.y + goalBounds.height / 2
  };

  float dx = goalCenter.x - playerCenter.x;
  float dy = goalCenter.y - playerCenter.y;
  float distanceToGoal = sqrt(dx * dx + dy * dy);

  if (distanceToGoal > 1.0f) {
    dx /= distanceToGoal;
    dy /= distanceToGoal;
  }

  float interceptDistance = distanceToGoal * 0.38f;

  if (interceptDistance < 120) {
    interceptDistance = 120;
  }

  if (interceptDistance > 260) {
    interceptDistance = 260;
  }

  float targetX = playerCenter.x + dx * interceptDistance -
                  enemy->GetWidth() / 2;
  float targetY = playerCenter.y + dy * interceptDistance -
                  enemy->GetHeight() / 2;

  if (targetX < 40) {
    targetX = 40;
  }

  if (targetY < 170) {
    targetY = 170;
  }

  if (targetX + enemy->GetWidth() > GetScreenWidth() - 40) {
    targetX = GetScreenWidth() - enemy->GetWidth() - 40;
  }

  if (targetY + enemy->GetHeight() > GetScreenHeight() - 55) {
    targetY = GetScreenHeight() - enemy->GetHeight() - 55;
  }

  float playerDx = player->GetX() - enemy->GetX();
  float playerDy = player->GetY() - enemy->GetY();
  float playerDistance = sqrt(playerDx * playerDx + playerDy * playerDy);

  if (enemy->GetName() == "Argus Filch" && playerDistance < 360.0f) {
    TriggerFilchCatAttackEffect(enemy, player);
  }

  if (playerDistance < 125) {
    int hpBefore = player->GetHP();
    enemy->Update(player);

    if (enemy->GetName() == "Argus Filch" && player->GetHP() < hpBefore) {
      TriggerFilchCatAttackEffect(enemy, player);
    }
  } else {
    enemy->MoveToward(targetX, targetY);
  }
}

void BattleScene::UpdateDeathEaterCaster(Character* player) {
  Vector2 playerCenter = {
      player->GetX() + player->GetWidth() / 2,
      player->GetY() + player->GetHeight() / 2
  };
  Vector2 goalCenter = {
      goalBounds.x + goalBounds.width / 2,
      goalBounds.y + goalBounds.height / 2
  };

  float targetX = (playerCenter.x + goalCenter.x) / 2 + 55;
  float targetY = (playerCenter.y + goalCenter.y) / 2 - 35;

  if (targetX < 520) {
    targetX = 520;
  }

  if (targetY < 165) {
    targetY = 165;
  }

  if (targetX + deathEaterBounds.width > GetScreenWidth() - 30) {
    targetX = GetScreenWidth() - deathEaterBounds.width - 30;
  }

  if (targetY + deathEaterBounds.height > 600) {
    targetY = 600 - deathEaterBounds.height;
  }

  float dx = targetX - deathEaterBounds.x;
  float dy = targetY - deathEaterBounds.y;
  float distance = sqrt(dx * dx + dy * dy);

  if (distance > 2.0f) {
    deathEaterBounds.x += dx / distance * 2.15f;
    deathEaterBounds.y += dy / distance * 2.15f;
  } else {
    deathEaterBounds.x += deathEaterVelocity.x;
    deathEaterBounds.y += deathEaterVelocity.y;
  }

  if (deathEaterBounds.x < 500 ||
      deathEaterBounds.x + deathEaterBounds.width > GetScreenWidth() - 25) {
    deathEaterVelocity.x *= -1;
  }

  if (deathEaterBounds.y < 165 || deathEaterBounds.y > 600) {
    deathEaterVelocity.y *= -1;
  }
}

bool BattleScene::HasObstacleChallenge(Game* game) {
  return game->GetDifficulty() == Difficulty::LEVEL_TWO ||
         game->GetDifficulty() == Difficulty::LEVEL_THREE;
}

bool BattleScene::HasDeathEaterChallenge(Game* game) {
  return game->GetDifficulty() == Difficulty::LEVEL_THREE;
}

bool BattleScene::CanCastSpell() {
  if (spellCooldown > 0) {
    ShowBattleMessage("咒语冷却中");
    return false;
  }

  return true;
}

void BattleScene::StartSpellCooldown() {
  spellCooldown = 1.0f;
}

bool BattleScene::IsCastleStaircaseMap() {
  return !obstacles.empty() && obstacles[0].name == "Moving Staircase";
}

bool BattleScene::IsPlayerOnStaircase(Character* player) {
  Rectangle playerBounds = GetPlayerBounds(player);
  Vector2 feet = {
      playerBounds.x + playerBounds.width / 2,
      playerBounds.y + playerBounds.height - 3
  };
  Rectangle startSafe = {42, 650, 170, 95};
  Rectangle goalSafe = {goalBounds.x - 35,
                        goalBounds.y - 35,
                        goalBounds.width + 70,
                        goalBounds.height + 70};

  if (CheckCollisionPointRec(feet, startSafe) ||
      CheckCollisionPointRec(feet, goalSafe)) {
    return true;
  }

  for (const auto& obstacle : obstacles) {
    Rectangle walkable = {obstacle.bounds.x - 6,
                          obstacle.bounds.y - 16,
                          obstacle.bounds.width + 12,
                          obstacle.bounds.height + 34};

    if (CheckCollisionPointRec(feet, walkable)) {
      return true;
    }
  }

  return false;
}

bool BattleScene::UpdateCastleStaircases(Game* game, Character* player) {
  float dt = GetFrameTime();
  Rectangle playerBounds = GetPlayerBounds(player);
  Vector2 feetBefore = {
      playerBounds.x + playerBounds.width / 2,
      playerBounds.y + playerBounds.height - 3
  };

  staircaseShuffleTimer -= dt;

  if (staircaseShuffleTimer <= 0 && !obstacles.empty()) {
    int index = GetRandomValue(0, static_cast<int>(obstacles.size()) - 1);
    float vx = GetRandomValue(-115, 115) / 100.0f;
    float vy = GetRandomValue(-80, 80) / 100.0f;

    if (fabs(vx) < 0.35f) {
      vx = vx < 0 ? -0.55f : 0.55f;
    }

    if (fabs(vy) < 0.22f) {
      vy = vy < 0 ? -0.35f : 0.35f;
    }

    obstacles[index].velocity = Vector2{vx, vy};
    staircaseShuffleTimer = GetRandomValue(75, 135) / 100.0f;
  }

  for (auto& obstacle : obstacles) {
    Rectangle oldBounds = obstacle.bounds;
    Rectangle oldWalkable = {oldBounds.x - 6,
                             oldBounds.y - 16,
                             oldBounds.width + 12,
                             oldBounds.height + 34};
    bool carryingPlayer = CheckCollisionPointRec(feetBefore, oldWalkable);

    obstacle.bounds.x += obstacle.velocity.x;
    obstacle.bounds.y += obstacle.velocity.y;

    if (obstacle.bounds.x < obstacle.homeBounds.x - 46 ||
        obstacle.bounds.x > obstacle.homeBounds.x + 46 ||
        obstacle.bounds.x < 18 ||
        obstacle.bounds.x + obstacle.bounds.width > GetScreenWidth() - 18) {
      obstacle.velocity.x *= -1;
      obstacle.bounds.x = oldBounds.x;
    }

    if (obstacle.bounds.y < obstacle.homeBounds.y - 34 ||
        obstacle.bounds.y > obstacle.homeBounds.y + 34 ||
        obstacle.bounds.y < 170 ||
        obstacle.bounds.y + obstacle.bounds.height > GetScreenHeight() - 46) {
      obstacle.velocity.y *= -1;
      obstacle.bounds.y = oldBounds.y;
    }

    if (carryingPlayer) {
      player->Move(obstacle.bounds.x - oldBounds.x,
                   obstacle.bounds.y - oldBounds.y);
    }
  }

  if (!IsPlayerOnStaircase(player)) {
    RestartBattle(game);
    ShowBattleMessage("从楼梯空隙坠落，重新开始！");
    return false;
  }

  return true;
}

void BattleScene::ApplyCastleEdgeConstraint(Game* game, Character* player) {
  if (game == nullptr || player == nullptr) {
    return;
  }

  Map* map = game->GetMap();

  if (map == nullptr || map->GetName() != "Hogwarts Castle") {
    return;
  }

  Rectangle playerBounds = GetPlayerBounds(player);
  Rectangle startZone = {18, 600, 280, 180};
  Rectangle goalZone = {920, 118, 260, 230};

  if (CheckCollisionRecs(playerBounds, startZone) ||
      CheckCollisionRecs(playerBounds, goalZone)) {
    return;
  }

  float minX = 96.0f;
  float maxX = GetScreenWidth() - 96.0f - playerBounds.width;
  float minY = 122.0f;
  float maxY = GetScreenHeight() - 96.0f - playerBounds.height;

  if (playerBounds.x < minX) {
    playerBounds.x = minX;
  }

  if (playerBounds.x > maxX) {
    playerBounds.x = maxX;
  }

  if (playerBounds.y < minY) {
    playerBounds.y = minY;
  }

  if (playerBounds.y > maxY) {
    playerBounds.y = maxY;
  }

  player->SetPosition(playerBounds.x, playerBounds.y);
}

void BattleScene::UpdateFilchOnStairRoute(Enemy* enemy, Character* player) {
  if (enemy == nullptr || player == nullptr || obstacles.empty()) {
    return;
  }

  if (enemyContactCooldown > 0) {
    enemyContactCooldown -= GetFrameTime();

    if (enemyContactCooldown < 0) {
      enemyContactCooldown = 0;
    }
  }

  if (filchWaypointIndex < 0 ||
      filchWaypointIndex >= static_cast<int>(obstacles.size())) {
    filchWaypointIndex = 0;
  }

  Rectangle enemyBounds = {enemy->GetX(),
                           enemy->GetY(),
                           enemy->GetWidth(),
                           enemy->GetHeight()};
  Rectangle playerBounds = GetPlayerBounds(player);
  Vector2 enemyCenter = {
      enemyBounds.x + enemyBounds.width / 2,
      enemyBounds.y + enemyBounds.height / 2
  };
  Vector2 playerCenter = {
      playerBounds.x + playerBounds.width / 2,
      playerBounds.y + playerBounds.height / 2
  };
  float playerDx = playerCenter.x - enemyCenter.x;
  float playerDy = playerCenter.y - enemyCenter.y;
  float playerDistance = sqrt(playerDx * playerDx + playerDy * playerDy);
  bool playerSpotted = playerDistance < 260.0f;
  bool playerInAttackRange =
      playerDistance < 82.0f ||
      CheckCollisionRecs(AddPadding(enemyBounds, 18.0f), playerBounds);

  if (playerSpotted) {
    TriggerFilchCatAttackEffect(enemy, player);
    enemy->MoveToward(playerBounds.x, playerBounds.y);
  } else {
    Rectangle target = obstacles[filchWaypointIndex].bounds;
    float targetX = target.x + target.width / 2 - enemy->GetWidth() / 2;
    float targetY = target.y + target.height / 2 - enemy->GetHeight() / 2;

    enemy->MoveToward(targetX, targetY);

    float dx = targetX - enemy->GetX();
    float dy = targetY - enemy->GetY();

    if (sqrt(dx * dx + dy * dy) < 12.0f) {
      filchWaypointIndex++;

      if (filchWaypointIndex >= static_cast<int>(obstacles.size())) {
        filchWaypointIndex = 0;
      }
    }
  }

  enemyBounds = {enemy->GetX(),
                 enemy->GetY(),
                 enemy->GetWidth(),
                 enemy->GetHeight()};

  if (playerInAttackRange && enemyContactCooldown <= 0) {
    int hpBefore = player->GetHP();
    enemy->Attack(player);
    if (enemy->GetName() == "Argus Filch" && player->GetHP() < hpBefore) {
      TriggerFilchCatAttackEffect(enemy, player);
    }
    enemyContactCooldown = 0.85f;
    ShowBattleMessage("费尔奇沿楼梯追上来了！");
  }
}

void BattleScene::TriggerFilchCatAttackEffect(Enemy* enemy, Character* player) {
  if (enemy == nullptr || player == nullptr || enemy->GetName() != "Argus Filch") {
    return;
  }

  if (catAttackEffect.active || catAttackEffect.cooldown > 0) {
    return;
  }

  if (darkSpell.active) {
    catAttackEffect.cooldown = 0.55f;
    return;
  }

  Rectangle enemyBounds = {enemy->GetX(),
                           enemy->GetY(),
                           enemy->GetWidth(),
                           enemy->GetHeight()};
  Rectangle playerBounds = GetPlayerBounds(player);
  Vector2 start = {
      enemyBounds.x + enemyBounds.width / 2,
      enemyBounds.y + enemyBounds.height / 2
  };
  Vector2 target = {
      playerBounds.x + playerBounds.width / 2,
      playerBounds.y + playerBounds.height / 2
  };
  float dx = target.x - start.x;
  float dy = target.y - start.y;
  float distance = sqrt(dx * dx + dy * dy);

  if (distance < 1.0f) {
    return;
  }

  dx /= distance;
  dy /= distance;

  catAttackEffect = CatAttackEffect{
      true,
      1.35f,
      1.65f,
      Vector2{start.x + dx * 28.0f, start.y + dy * 28.0f},
      Vector2{dx * 560.0f, dy * 560.0f},
      start
  };
  Assets::PlayEnemyMagicSound();
}

void BattleScene::ResolveIconOverlaps(Game* game,
                                      Character* player,
                                      Enemy* enemy) {
  if (player == nullptr || enemy == nullptr) {
    return;
  }

  Rectangle playerBounds = GetPlayerBounds(player);
  Rectangle enemyBounds = {enemy->GetX(),
                           enemy->GetY(),
                           enemy->GetWidth(),
                           enemy->GetHeight()};
  Rectangle enemyRect = enemyBounds;
  Vector2 push = GetOverlapPush(enemyRect, playerBounds);

  if (push.x != 0 || push.y != 0) {
    enemyRect.x += push.x;
    enemyRect.y += push.y;

    if (push.x == 0 && push.y == 0) {
      enemyRect.x += enemyRect.x < playerBounds.x ? -6.0f : 6.0f;
    }
  }

  push = GetOverlapPush(enemyRect, goalBounds);

  if (push.x != 0 || push.y != 0) {
    enemyRect.x += push.x;
    enemyRect.y += push.y;
  }

  if (snitchAvailable) {
    push = GetOverlapPush(enemyRect, snitchBounds);

    if (push.x != 0 || push.y != 0) {
      enemyRect.x += push.x;
      enemyRect.y += push.y;
    }
  }

  ClampRectToScreen(enemyRect, 150.0f);
  enemy->SetPosition(enemyRect.x, enemyRect.y);

  playerBounds = GetPlayerBounds(player);
  push = GetOverlapPush(playerBounds, goalBounds);

  if (push.x != 0 || push.y != 0) {
    Rectangle pushedPlayer = playerBounds;
    pushedPlayer.x += push.x;
    pushedPlayer.y += push.y;
    ClampRectToScreen(pushedPlayer, 0.0f);
    player->SetPosition(pushedPlayer.x, pushedPlayer.y);
  }

  if (!HasDeathEaterChallenge(game)) {
    return;
  }

  Rectangle deathRect = deathEaterBounds;
  playerBounds = GetPlayerBounds(player);
  enemyBounds = {enemy->GetX(),
                 enemy->GetY(),
                 enemy->GetWidth(),
                 enemy->GetHeight()};

  push = GetOverlapPush(deathRect, playerBounds);

  if (push.x != 0 || push.y != 0) {
    deathRect.x += push.x;
    deathRect.y += push.y;
  }

  push = GetOverlapPush(deathRect, enemyBounds);

  if (push.x != 0 || push.y != 0) {
    deathRect.x += push.x;
    deathRect.y += push.y;
  }

  push = GetOverlapPush(deathRect, goalBounds);

  if (push.x != 0 || push.y != 0) {
    deathRect.x += push.x;
    deathRect.y += push.y;
  }

  if (snitchAvailable) {
    push = GetOverlapPush(deathRect, snitchBounds);

    if (push.x != 0 || push.y != 0) {
      deathRect.x += push.x;
      deathRect.y += push.y;
    }
  }

  ClampRectToScreen(deathRect, 155.0f);
  deathEaterBounds = deathRect;

}

void BattleScene::ResolveObstacleCollision(Character* player,
                                           const MapObstacle& obstacle) {
  Rectangle playerBounds = GetPlayerBounds(player);

  if (!CheckCollisionRecs(playerBounds, obstacle.bounds)) {
    return;
  }

  float playerCenterX = playerBounds.x + playerBounds.width / 2;
  float playerCenterY = playerBounds.y + playerBounds.height / 2;
  float obstacleCenterX = obstacle.bounds.x + obstacle.bounds.width / 2;
  float obstacleCenterY = obstacle.bounds.y + obstacle.bounds.height / 2;
  float overlapX = playerBounds.width / 2 + obstacle.bounds.width / 2 -
                   fabs(playerCenterX - obstacleCenterX);
  float overlapY = playerBounds.height / 2 + obstacle.bounds.height / 2 -
                   fabs(playerCenterY - obstacleCenterY);

  float pushX = 0;
  float pushY = 0;

  if (overlapX < overlapY) {
    pushX = (playerCenterX < obstacleCenterX) ? -overlapX : overlapX;
  } else {
    pushY = (playerCenterY < obstacleCenterY) ? -overlapY : overlapY;
  }

  player->Move(pushX * 1.35f, pushY * 1.35f);

  Rectangle resolved = GetPlayerBounds(player);

  if (resolved.x < 0) {
    player->SetPosition(0, resolved.y);
  }

  if (resolved.y < 0) {
    player->SetPosition(resolved.x, 0);
  }

  resolved = GetPlayerBounds(player);

  if (resolved.x + resolved.width > GetScreenWidth()) {
    player->SetPosition(GetScreenWidth() - resolved.width, resolved.y);
  }

  if (resolved.y + resolved.height > GetScreenHeight()) {
    player->SetPosition(resolved.x, GetScreenHeight() - resolved.height);
  }

  bounceEffect = BounceEffect{
      true,
      0.42f,
      Vector2{playerCenterX, playerCenterY},
      YELLOW
  };
}

void BattleScene::KeepEnemyAwayFromObstacles(Enemy* enemy) {
  Rectangle enemyBounds = Rectangle{
      enemy->GetX(),
      enemy->GetY(),
      enemy->GetWidth(),
      enemy->GetHeight()
  };

  for (const auto& obstacle : obstacles) {
    if (!CheckCollisionRecs(enemyBounds, obstacle.bounds)) {
      continue;
    }

    float enemyCenterX = enemyBounds.x + enemyBounds.width / 2;
    float enemyCenterY = enemyBounds.y + enemyBounds.height / 2;
    float obstacleCenterX = obstacle.bounds.x + obstacle.bounds.width / 2;
    float obstacleCenterY = obstacle.bounds.y + obstacle.bounds.height / 2;
    float overlapX = enemyBounds.width / 2 + obstacle.bounds.width / 2 -
                     fabs(enemyCenterX - obstacleCenterX);
    float overlapY = enemyBounds.height / 2 + obstacle.bounds.height / 2 -
                     fabs(enemyCenterY - obstacleCenterY);

    if (overlapX < overlapY) {
      enemy->Move((enemyCenterX < obstacleCenterX ? -overlapX : overlapX) * 1.2f,
                  0);
    } else {
      enemy->Move(0,
                  (enemyCenterY < obstacleCenterY ? -overlapY : overlapY) *
                      1.2f);
    }

    enemyBounds = Rectangle{
        enemy->GetX(),
        enemy->GetY(),
        enemy->GetWidth(),
        enemy->GetHeight()
    };
  }
}

void BattleScene::PlaceFelixFelicisPickups() {
  felixPickups.clear();
  Rectangle safeArea = GetFelixSafeArea();
  Rectangle spawnSafe = {0.0f,
                         static_cast<float>(GetScreenHeight()) - 180.0f,
                         260.0f,
                         180.0f};
  Rectangle goalSafe = AddPadding(goalBounds, 96.0f);

  for (int i = 0; i < 3; ++i) {
    Rectangle candidate = {safeArea.x, safeArea.y, 34.0f, 48.0f};
    bool placed = false;

    for (int attempt = 0; attempt < 180 && !placed; ++attempt) {
      candidate.x = static_cast<float>(
          GetRandomValue(static_cast<int>(safeArea.x),
                         static_cast<int>(safeArea.x + safeArea.width -
                                          candidate.width)));
      candidate.y = static_cast<float>(
          GetRandomValue(static_cast<int>(safeArea.y),
                         static_cast<int>(safeArea.y + safeArea.height -
                                          candidate.height)));

      Rectangle padded = AddPadding(candidate, 22.0f);

      if (CheckCollisionRecs(padded, spawnSafe) ||
          CheckCollisionRecs(padded, goalSafe)) {
        continue;
      }

      bool blocked = false;

      for (const auto& obstacle : obstacles) {
        if (CheckCollisionRecs(padded, obstacle.bounds)) {
          blocked = true;
          break;
        }
      }

      for (const auto& pickup : felixPickups) {
        Vector2 candidateCenter = {
            candidate.x + candidate.width / 2,
            candidate.y + candidate.height / 2
        };
        Vector2 pickupCenter = {
            pickup.bounds.x + pickup.bounds.width / 2,
            pickup.bounds.y + pickup.bounds.height / 2
        };
        float dx = candidateCenter.x - pickupCenter.x;
        float dy = candidateCenter.y - pickupCenter.y;

        if (sqrt(dx * dx + dy * dy) < 220.0f) {
          blocked = true;
          break;
        }
      }

      if (!blocked) {
        placed = true;
      }
    }

    if (!placed) {
      for (int attempt = 0; attempt < 120 && !placed; ++attempt) {
        candidate.x = static_cast<float>(
            GetRandomValue(static_cast<int>(safeArea.x),
                           static_cast<int>(safeArea.x + safeArea.width -
                                            candidate.width)));
        candidate.y = static_cast<float>(
            GetRandomValue(static_cast<int>(safeArea.y),
                           static_cast<int>(safeArea.y + safeArea.height -
                                            candidate.height)));

        Rectangle padded = AddPadding(candidate, 18.0f);

        if (CheckCollisionRecs(padded, spawnSafe) ||
            CheckCollisionRecs(padded, goalSafe)) {
          continue;
        }

        bool blocked = false;

        for (const auto& obstacle : obstacles) {
          if (CheckCollisionRecs(padded, obstacle.bounds)) {
            blocked = true;
            break;
          }
        }

        for (const auto& pickup : felixPickups) {
          Vector2 candidateCenter = {
              candidate.x + candidate.width / 2,
              candidate.y + candidate.height / 2
          };
          Vector2 pickupCenter = {
              pickup.bounds.x + pickup.bounds.width / 2,
              pickup.bounds.y + pickup.bounds.height / 2
          };
          float dx = candidateCenter.x - pickupCenter.x;
          float dy = candidateCenter.y - pickupCenter.y;

          if (sqrt(dx * dx + dy * dy) < 150.0f) {
            blocked = true;
            break;
          }
        }

        if (!blocked) {
          placed = true;
        }
      }
    }

    felixPickups.push_back(FelixFelicisPickup{candidate, false});
  }
}

void BattleScene::UpdateFelixFelicisPickups(Character* player) {
  if (player == nullptr) {
    return;
  }

  Rectangle playerBounds = GetPlayerBounds(player);

  for (auto& pickup : felixPickups) {
    if (pickup.collected || !CheckCollisionRecs(playerBounds, pickup.bounds)) {
      continue;
    }

    pickup.collected = true;
    felixCollected++;
    player->RestoreHealth(15);
    ShowBattleMessage(TextFormat("获得福灵剂！生命 +15（%d/3）",
                                 felixCollected));
  }
}

void BattleScene::DrawFelixFelicisPickups() {
  float time = static_cast<float>(GetTime());

  for (const auto& pickup : felixPickups) {
    if (pickup.collected) {
      continue;
    }

    Rectangle bounds = pickup.bounds;
    float bob = sin(time * 2.6f + bounds.x * 0.03f) * 4.0f;
    Rectangle visual = {bounds.x - 6.0f,
                        bounds.y - 9.0f + bob,
                        bounds.width + 12.0f,
                        bounds.height + 16.0f};
    Vector2 center = {bounds.x + bounds.width / 2,
                      bounds.y + bounds.height / 2 + bob};

    DrawCircle(center.x, center.y, 31.0f, Fade(GOLD, 0.20f));
    DrawCircleLines(center.x, center.y, 33.0f, Fade(YELLOW, 0.70f));
    DrawLineEx(Vector2{center.x - 24.0f, center.y},
               Vector2{center.x + 24.0f, center.y},
               2.0f,
               Fade(WHITE, 0.45f));
    Assets::DrawTextureInRect(Assets::GetFelixFelicisTexture(),
                              visual,
                              WHITE);
  }
}

bool BattleScene::UpdateMapMechanics(Game* game, Character* player) {
  float dt = GetFrameTime();

  if (hazardDamageCooldown > 0) {
    hazardDamageCooldown -= dt;
  }

  if (specialCooldown > 0) {
    specialCooldown -= dt;

    if (specialCooldown < 0) {
      specialCooldown = 0;
    }
  }

  if (spellCooldown > 0) {
    spellCooldown -= dt;

    if (spellCooldown < 0) {
      spellCooldown = 0;
    }
  }

  if (battleMessageTimer > 0) {
    battleMessageTimer -= dt;

    if (battleMessageTimer < 0) {
      battleMessageTimer = 0;
    }
  }

  if (specialEffect.active) {
    specialEffect.timer -= dt;

    if (specialEffect.timer <= 0) {
      specialEffect.active = false;
    }
  }

  if (bounceEffect.active) {
    bounceEffect.timer -= dt;

    if (bounceEffect.timer <= 0) {
      bounceEffect.active = false;
    }
  }

  if (catAttackEffect.cooldown > 0) {
    catAttackEffect.cooldown -= dt;

    if (catAttackEffect.cooldown < 0) {
      catAttackEffect.cooldown = 0;
    }
  }

  if (catAttackEffect.active) {
    catAttackEffect.timer -= dt;
    catAttackEffect.position.x += catAttackEffect.velocity.x * dt;
    catAttackEffect.position.y += catAttackEffect.velocity.y * dt;

    Rectangle catBounds = {catAttackEffect.position.x - 17.0f,
                           catAttackEffect.position.y - 17.0f,
                           34.0f,
                           34.0f};

    if (CheckCollisionRecs(catBounds, GetPlayerBounds(player))) {
      catAttackEffect.active = false;
      player->TakeDamage(12);
      bounceEffect = BounceEffect{
          true,
          0.34f,
          catAttackEffect.position,
          ORANGE
      };
      ShowBattleMessage("洛丽丝夫人扑中了你！");
    } else if (catAttackEffect.timer <= 0 ||
               catAttackEffect.position.x < -40 ||
               catAttackEffect.position.x > GetScreenWidth() + 40 ||
               catAttackEffect.position.y < 80 ||
               catAttackEffect.position.y > GetScreenHeight() + 40) {
      catAttackEffect.active = false;
    }
  }

  for (auto& obstacle : obstacles) {
    obstacle.bounds.x += obstacle.velocity.x;
    obstacle.bounds.y += obstacle.velocity.y;

    if (obstacle.bounds.x < 0 ||
        obstacle.bounds.x + obstacle.bounds.width > GetScreenWidth()) {
      obstacle.velocity.x *= -1;
    }

    if (obstacle.bounds.y < 120 ||
        obstacle.bounds.y + obstacle.bounds.height > GetScreenHeight() - 80) {
      obstacle.velocity.y *= -1;
    }

    Rectangle playerBounds = GetPlayerBounds(player);

    if (hazardDamageCooldown <= 0 &&
        CheckCollisionRecs(playerBounds, obstacle.bounds)) {
      obstacleHitCount++;
      hazardDamageCooldown = 0.8f;
      player->TakeDamage(obstacle.damage);
      ResolveObstacleCollision(player, obstacle);

      if (player->IsDead()) {
        ShowBattleMessage("撞到障碍，生命耗尽！");
      } else {
        ShowBattleMessage(TextFormat("撞到障碍！生命 -%d", obstacle.damage));
      }
    } else if (CheckCollisionRecs(playerBounds, obstacle.bounds)) {
      ResolveObstacleCollision(player, obstacle);
    }
  }

  UpdateFelixFelicisPickups(player);

  if (snitchAvailable) {
    if (fabs(snitchVelocity.x) < 0.2f) {
      snitchVelocity.x = 2.8f;
    }

    if (fabs(snitchVelocity.y) < 0.2f) {
      snitchVelocity.y = 1.75f;
    }

    snitchBounds.x += snitchVelocity.x;
    snitchBounds.y += snitchVelocity.y;

    if (snitchBounds.x < 105 ||
        snitchBounds.x + snitchBounds.width > GetScreenWidth() - 105) {
      snitchVelocity.x *= -1;
      snitchBounds.x += snitchVelocity.x;
    }

    if (snitchBounds.y < 165 ||
        snitchBounds.y + snitchBounds.height > GetScreenHeight() - 130) {
      snitchVelocity.y *= -1;
      snitchBounds.y += snitchVelocity.y;
    }

    if (CheckCollisionRecs(GetPlayerBounds(player), snitchBounds)) {
      snitchAvailable = false;
      player->RestoreHealth(30);
      ShowBattleMessage("抓到金色飞贼！生命恢复");
    }
  }

  return true;
}

void BattleScene::UpdateDeathEaterMagic(Character* player) {
  float dt = GetFrameTime();

  if (darkSpell.active) {
    darkSpell.timer -= dt;
    Rectangle playerBounds = GetPlayerBounds(player);
    float spellCenterX = darkSpell.bounds.x + darkSpell.bounds.width / 2;
    float spellCenterY = darkSpell.bounds.y + darkSpell.bounds.height / 2;
    float playerCenterX = playerBounds.x + playerBounds.width / 2;
    float playerCenterY = playerBounds.y + playerBounds.height / 2;
    float dx = playerCenterX - spellCenterX;
    float dy = playerCenterY - spellCenterY;
    float distance = sqrt(dx * dx + dy * dy);

    if (distance > 1.0f) {
      dx /= distance;
      dy /= distance;
    }

    float chaseSpeed = 4.35f;
    darkSpell.velocity.x = darkSpell.velocity.x * 0.72f + dx * chaseSpeed * 0.28f;
    darkSpell.velocity.y = darkSpell.velocity.y * 0.72f + dy * chaseSpeed * 0.28f;
    darkSpell.bounds.x += darkSpell.velocity.x;
    darkSpell.bounds.y += darkSpell.velocity.y;

    if (darkSpell.bounds.x < 0 ||
        darkSpell.bounds.x + darkSpell.bounds.width > GetScreenWidth()) {
      darkSpell.velocity.x *= -0.65f;
    }

    if (darkSpell.bounds.y < 130 ||
        darkSpell.bounds.y + darkSpell.bounds.height > GetScreenHeight()) {
      darkSpell.velocity.y *= -0.65f;
    }

    if (darkSpell.bounds.x < 0) {
      darkSpell.bounds.x = 0;
    }

    if (darkSpell.bounds.y < 130) {
      darkSpell.bounds.y = 130;
    }

    if (darkSpell.bounds.x + darkSpell.bounds.width > GetScreenWidth()) {
      darkSpell.bounds.x = GetScreenWidth() - darkSpell.bounds.width;
    }

    if (darkSpell.bounds.y + darkSpell.bounds.height > GetScreenHeight()) {
      darkSpell.bounds.y = GetScreenHeight() - darkSpell.bounds.height;
    }

    if (CheckCollisionRecs(playerBounds, darkSpell.bounds)) {
      std::string spellNameCN = "黑魔法";

      if (darkSpell.name == "Avada Kedavra") {
        spellNameCN = "阿瓦达索命";
      } else if (darkSpell.name == "Crucio") {
        spellNameCN = "钻心剜骨";
      } else if (darkSpell.name == "Imperio") {
        spellNameCN = "魂魄出窍";
      }

      darkSpellHitCount++;
      player->TakeDamage(darkSpell.damage);

      if (darkSpell.name == "Imperio") {
        player->TakeDamage(10);
        ShowBattleMessage("魂魄出窍追踪命中！生命下降");
      } else {
        ShowBattleMessage(spellNameCN + "追踪命中！生命下降");
      }

      if (player->IsDead()) {
        ShowBattleMessage("被黑魔法命中，生命耗尽！");
      }

      darkSpell.active = false;
      deathEaterCastTimer = 1.55f;
      return;
    }

    if (darkSpell.timer <= 0) {
      darkSpell.active = false;
      deathEaterCastTimer = 1.65f;
      ShowBattleMessage("黑魔法擦身而过，食死徒继续追击");
    }

    return;
  }

  deathEaterCastTimer += dt;

  if (deathEaterCastTimer < 2.35f) {
    return;
  }

  if (catAttackEffect.active || venomEffect.projectileActive ||
      dementorNetEffect.active) {
    deathEaterCastTimer = 1.45f;
    return;
  }

  deathEaterCastTimer = 0;

  int spellIndex = GetRandomValue(0, 2);

  if (spellIndex == 0) {
    darkSpell.name = "Avada Kedavra";
    darkSpell.damage = 40;
    darkSpell.color = LIME;
  } else if (spellIndex == 1) {
    darkSpell.name = "Crucio";
    darkSpell.damage = 25;
    darkSpell.color = PURPLE;
  } else {
    darkSpell.name = "Imperio";
    darkSpell.damage = 15;
    darkSpell.color = SKYBLUE;
  }

  float casterCenterX = deathEaterBounds.x + deathEaterBounds.width / 2;
  float casterCenterY = deathEaterBounds.y + deathEaterBounds.height / 2;
  float playerCenterX = player->GetX() + player->GetWidth() / 2;
  float playerCenterY = player->GetY() + player->GetHeight() / 2;
  float dx = playerCenterX - casterCenterX;
  float dy = playerCenterY - casterCenterY;
  float distance = sqrt(dx * dx + dy * dy);

  if (distance > 1.0f) {
    dx /= distance;
    dy /= distance;
  }

  float spawnX = casterCenterX + dx * 42.0f;
  float spawnY = casterCenterY + dy * 42.0f;

  darkSpell.bounds = Rectangle{spawnX - 26,
                               spawnY - 26,
                               52,
                               52};
  darkSpell.velocity = Vector2{dx * 4.25f, dy * 4.25f};
  darkSpell.timer = 3.6f;
  darkSpell.active = true;
  Assets::PlayDeathEaterMagicSound();

  std::string spellNameCN = "阿瓦达索命";

  if (darkSpell.name == "Crucio") {
    spellNameCN = "钻心剜骨";
  } else if (darkSpell.name == "Imperio") {
    spellNameCN = "魂魄出窍";
  }

  ShowBattleMessage("食死徒施放" + spellNameCN + "！");
}

void BattleScene::UpdateDementorNet(Enemy* enemy, Character* player) {
  float dt = GetFrameTime();

  if (enemy == nullptr || player == nullptr || enemy->GetName() != "Dementor" ||
      enemy->IsDead()) {
    dementorNetEffect.active = false;
    dementorNetEffect.cooldown = 1.0f;
    return;
  }

  if (dementorNetEffect.active) {
    dementorNetEffect.timer -= dt;
    dementorNetEffect.bounds.x += dementorNetEffect.velocity.x;
    dementorNetEffect.bounds.y += dementorNetEffect.velocity.y;

    float grow = 0.25f;
    dementorNetEffect.bounds.x -= grow;
    dementorNetEffect.bounds.y -= grow * 0.70f;
    dementorNetEffect.bounds.width += grow * 2;
    dementorNetEffect.bounds.height += grow * 1.4f;

    if (!dementorNetEffect.damaged &&
        CheckCollisionRecs(GetPlayerBounds(player), dementorNetEffect.bounds)) {
      dementorNetEffect.damaged = true;
      player->TakeDamage(18);
      player->ApplySlow(1.6f);
      ShowBattleMessage("黑雾网捕捉命中！生命下降");
    }

    if (dementorNetEffect.timer <= 0 ||
        dementorNetEffect.bounds.x + dementorNetEffect.bounds.width < 0 ||
        dementorNetEffect.bounds.x > GetScreenWidth() ||
        dementorNetEffect.bounds.y + dementorNetEffect.bounds.height < 120 ||
        dementorNetEffect.bounds.y > GetScreenHeight()) {
      dementorNetEffect.active = false;
      dementorNetEffect.cooldown = 1.4f;
    }

    return;
  }

  dementorNetEffect.cooldown -= dt;

  if (dementorNetEffect.cooldown > 0) {
    return;
  }

  if (darkSpell.active) {
    dementorNetEffect.cooldown = 0.65f;
    return;
  }

  Vector2 start = {
      enemy->GetX() + enemy->GetWidth() / 2,
      enemy->GetY() + enemy->GetHeight() / 2
  };
  Vector2 target = {
      player->GetX() + player->GetWidth() / 2,
      player->GetY() + player->GetHeight() / 2
  };
  float dx = target.x - start.x;
  float dy = target.y - start.y;
  float distance = sqrt(dx * dx + dy * dy);

  if (distance > 1.0f) {
    dx /= distance;
    dy /= distance;
  }

  dementorNetEffect.active = true;
  dementorNetEffect.damaged = false;
  dementorNetEffect.timer = 2.4f;
  dementorNetEffect.bounds = Rectangle{start.x - 28, start.y - 22, 56, 44};
  dementorNetEffect.velocity = Vector2{dx * 4.1f, dy * 4.1f};
  dementorNetEffect.cooldown = 2.0f;
  Assets::PlayEnemyMagicSound();
}

void BattleScene::UpdateSpiderVenom(Enemy* enemy, Character* player) {
  float dt = GetFrameTime();

  if (enemy == nullptr || player == nullptr || enemy->GetName() != "Acromantula" ||
      enemy->IsDead()) {
    venomEffect.projectileActive = false;
    venomEffect.poolActive = false;
    return;
  }

  if (venomEffect.poolActive) {
    venomEffect.poolTimer -= dt;

    if (venomEffect.poolTimer <= 0) {
      venomEffect.poolActive = false;
    } else if (!venomEffect.poolDamaged &&
               CheckCollisionRecs(GetPlayerBounds(player),
                                  venomEffect.poolBounds)) {
      venomEffect.poolDamaged = true;
      venomEffect.hitCount++;
      player->TakeDamage(10);
      player->ApplySlow(2.2f);
      ShowBattleMessage("踩到毒液！被腐蚀减速");
    }
  }

  if (venomEffect.projectileActive) {
    venomEffect.projectileTimer -= dt;
    venomEffect.projectileBounds.x += venomEffect.velocity.x;
    venomEffect.projectileBounds.y += venomEffect.velocity.y;

    Rectangle playerBounds = GetPlayerBounds(player);
    Vector2 venomCenter = {
        venomEffect.projectileBounds.x + venomEffect.projectileBounds.width / 2,
        venomEffect.projectileBounds.y + venomEffect.projectileBounds.height / 2
    };
    float dx = venomEffect.target.x - venomCenter.x;
    float dy = venomEffect.target.y - venomCenter.y;
    float distanceToTarget = sqrt(dx * dx + dy * dy);

    if (CheckCollisionRecs(playerBounds, venomEffect.projectileBounds)) {
      venomEffect.projectileActive = false;
      venomEffect.hitCount++;
      player->TakeDamage(14);
      player->ApplySlow(2.6f);
      ShowBattleMessage("毒液喷射命中！被腐蚀减速");
      venomEffect.poolActive = true;
      venomEffect.poolDamaged = true;
      venomEffect.poolTimer = 1.35f;
      venomEffect.poolBounds = Rectangle{venomCenter.x - 34,
                                         venomCenter.y - 24,
                                         68,
                                         48};
      return;
    }

    if (venomEffect.projectileTimer <= 0 || distanceToTarget < 16.0f ||
        venomEffect.projectileBounds.x < 0 ||
        venomEffect.projectileBounds.x > GetScreenWidth() ||
        venomEffect.projectileBounds.y < 120 ||
        venomEffect.projectileBounds.y > GetScreenHeight()) {
      venomEffect.projectileActive = false;
      venomEffect.poolActive = true;
      venomEffect.poolDamaged = false;
      venomEffect.poolTimer = 2.2f;
      venomEffect.poolBounds = Rectangle{venomCenter.x - 38,
                                         venomCenter.y - 26,
                                         76,
                                         52};
    }

    return;
  }

  venomEffect.castTimer -= dt;

  if (venomEffect.castTimer > 0) {
    return;
  }

  if (darkSpell.active) {
    venomEffect.castTimer = 0.65f;
    return;
  }

  Vector2 start = {
      enemy->GetX() + enemy->GetWidth() / 2,
      enemy->GetY() + enemy->GetHeight() / 2
  };
  Vector2 target = {
      player->GetX() + player->GetWidth() / 2,
      player->GetY() + player->GetHeight() / 2
  };
  float dx = target.x - start.x;
  float dy = target.y - start.y;
  float distance = sqrt(dx * dx + dy * dy);

  if (distance > 1.0f) {
    dx /= distance;
    dy /= distance;
  }

  venomEffect.projectileActive = true;
  venomEffect.projectileTimer = 1.7f;
  venomEffect.projectileBounds = Rectangle{start.x - 12, start.y - 12, 24, 24};
  venomEffect.velocity = Vector2{dx * 5.4f, dy * 5.4f};
  venomEffect.start = start;
  venomEffect.target = target;
  venomEffect.castTimer = 1.25f;
  Assets::PlayEnemyMagicSound();
  ShowBattleMessage("八眼巨蛛喷出毒液！");
}

void BattleScene::CastPlayerSpecial(Character* player, Enemy* enemy) {
  if (!CanCastSpell()) {
    return;
  }

  if (specialCooldown > 0) {
    ShowBattleMessage("专属技能冷却中");
    return;
  }

  std::string playerName = player->GetName();
  std::string enemyName = enemy->GetName();

  int healthCost = 45;
  int damage = 70;
  std::string spellName = "专属技能";

  if (playerName == "Harry Potter") {
    spellName = "呼神护卫";
    healthCost = 50;
    damage = (enemyName == "Dementor") ? 125 : 82;
  } else if (playerName == "Ron Weasley") {
    spellName = "漂浮咒";
    healthCost = 40;
    damage = 68;
  } else if (playerName == "Hermione Granger") {
    spellName = "霹雳爆炸";
    healthCost = 55;
    damage = 112;
  }

  if (!player->UseMagic(healthCost)) {
    ShowBattleMessage("生命不足，无法施放" + spellName);
    return;
  }

  enemy->TakeDamage(damage);
  std::string extraEffect = "";

  if (playerName == "Ron Weasley") {
    enemy->ApplyStun(4.0f);
    catAttackEffect.cooldown += 1.4f;
    venomEffect.castTimer += 1.4f;
    dementorNetEffect.cooldown += 1.4f;
    deathEaterCastTimer = 0.0f;
    extraEffect = "敌人被控场打断";
  } else if (playerName == "Harry Potter") {
    if (enemyName == "Dementor") {
      dementorNetEffect.active = false;
    }

    darkSpell.active = false;
    player->ApplyDefenseBoost(2.4f);
    extraEffect = "黑暗魔法被驱散";
  } else if (playerName == "Hermione Granger") {
    catAttackEffect.active = false;
    venomEffect.projectileActive = false;
    dementorNetEffect.active = false;
    darkSpell.active = false;
    bounceEffect = BounceEffect{
        true,
        0.40f,
        Vector2{enemy->GetX() + enemy->GetWidth() / 2,
                enemy->GetY() + enemy->GetHeight() / 2},
        ORANGE
    };
    extraEffect = "爆炸清除了飞来的危险";
  }

  specialEffect = SpecialEffect{
      true,
      0.65f,
      Vector2{enemy->GetX() + enemy->GetWidth() / 2,
              enemy->GetY() + enemy->GetHeight() / 2},
      (playerName == "Harry Potter") ? SKYBLUE :
          (playerName == "Hermione Granger") ? ORANGE : PURPLE,
      spellName
  };

  specialCooldown = 4.0f;
  StartSpellCooldown();
  Assets::PlayPlayerMagicSound();

  if (!extraEffect.empty()) {
    ShowBattleMessage(Assets::CharacterNameCN(playerName) + "施放" + spellName +
                      "！" + extraEffect);
  } else {
    ShowBattleMessage(Assets::CharacterNameCN(playerName) + "施放" + spellName +
                      "！");
  }
}

void BattleScene::Update(Game* game) {
  Character* player = game->GetPlayer();

  if (player == nullptr)
    return;

  /*
      第一次进入战斗
      创建敌人
  */

  if (!initialized) {
    if (game->GetEnemy() == nullptr) {
      game->SetEnemy(CreateEnemyForMap(game));
    }

    SetupMapMechanics(game);

    player->SetPosition(70, GetScreenHeight() - 120);

    battleSystem = new BattleSystem(player, game->GetEnemy());

    initialized = true;

    introStep = 0;
    rulesVisible = game->IsBeginnerMode() && ShouldShowBattleRulesOnce(game);
  }

  Enemy* enemy = game->GetEnemy();

  if (enemy == nullptr)
    return;

  if (rulesVisible && battleSystem != nullptr &&
      battleSystem->GetState() == BattleState::RUNNING) {
    if (Input::ConfirmPressed()) {
      introStep++;

      if (introStep >= GetBattleIntroStepCount()) {
        rulesVisible = false;
        ShowBattleMessage("挑战开始！");
      }
    }

    return;
  }

  if (battleSystem->GetState() != BattleState::RUNNING) {
    if (battleSystem->GetState() == BattleState::PLAYER_WIN &&
        HasNextDifficulty(game) &&
        IsKeyPressed(KEY_Y)) {
      ChallengeNextDifficulty(game);
      return;
    }

    if (battleSystem->GetState() == BattleState::PLAYER_WIN &&
        HasNextDifficulty(game) &&
        IsKeyPressed(KEY_N)) {
      ReturnToMenu(game);
      return;
    }

    if (Input::ConfirmPressed()) {
      RestartBattle(game);
    }

    if (IsKeyPressed(KEY_M)) {
      ReturnToMenu(game);
    }

    return;
  }

  /*
      玩家移动
  */

  player->Update();

  if (!UpdateMapMechanics(game, player)) {
    return;
  }

  ApplyCastleEdgeConstraint(game, player);

  CheckGoalReached(player);

  if (battleSystem->GetState() != BattleState::RUNNING) {
    return;
  }

  if (HasDeathEaterChallenge(game)) {
    UpdateDeathEaterCaster(player);
    UpdateDeathEaterMagic(player);
  }

  UpdateSpiderVenom(enemy, player);

  UpdateDementorNet(enemy, player);

  /*
      敌人AI

      移动 + 攻击
  */

  if (!enemy->IsDead()) {
    if (enemy->GetName() == "Argus Filch" && IsCastleStaircaseMap()) {
      UpdateFilchOnStairRoute(enemy, player);
    } else {
      UpdateEnemyInterception(enemy, player);
      KeepEnemyAwayFromObstacles(enemy);
    }
  }

  ResolveIconOverlaps(game, player, enemy);

  /*
      J:

      Expelliarmus
  */

  if (IsKeyPressed(KEY_J)) {
    if (CanCastSpell()) {
      if (!player->HasMagic(expelliarmus.GetMagicCost())) {
        ShowBattleMessage("生命不足，无法施放缴械咒");
      } else {
        Projectile* projectile = expelliarmus.Cast(player, enemy);

        if (projectile) {
          projectiles.push_back(projectile);
          StartSpellCooldown();
          Assets::PlayPlayerMagicSound();
        }
      }
    }
  }

  /*
      I:

      Incendio
  */

  if (IsKeyPressed(KEY_I)) {
    if (CanCastSpell()) {
      if (!player->HasMagic(incendio.GetMagicCost())) {
        ShowBattleMessage("生命不足，无法施放火焰咒");
      } else {
        Projectile* projectile = incendio.Cast(player, enemy);

        if (projectile) {
          projectiles.push_back(projectile);
          StartSpellCooldown();
          Assets::PlayPlayerMagicSound();
        }
      }
    }
  }

  /*
      K:

      Protego
  */

  if (IsKeyPressed(KEY_K)) {
    if (CanCastSpell()) {
      if (player->HasShield()) {
        ShowBattleMessage("护盾已经存在");
      } else if (!player->HasMagic(protego.GetMagicCost())) {
        ShowBattleMessage("生命不足，无法施放护盾");
      } else {
        Projectile* projectile = protego.Cast(player, enemy);
        (void)projectile;
        StartSpellCooldown();
        Assets::PlayPlayerMagicSound();
      }
    }
  }

  if (IsKeyPressed(KEY_L)) {
    CastPlayerSpecial(player, enemy);
  }

  /*
      更新飞行咒语
  */

  for (auto projectile : projectiles) {
    projectile->Update();

    if (!enemy->IsDead()) {
      projectile->CheckHit(enemy);
    }
  }

  /*
      删除无效飞弹
  */

  for (auto it = projectiles.begin(); it != projectiles.end();) {
    if (!(*it)->IsActive()) {
      delete *it;

      it = projectiles.erase(it);

    } else {
      ++it;
    }
  }

  /*
      战斗状态检测

  */

  battleSystem->Update();
}

void BattleScene::DrawGoal() {
  float centerX = goalBounds.x + goalBounds.width / 2;
  float centerY = goalBounds.y + goalBounds.height / 2;

  DrawCircle(centerX + 4,
             centerY + 5,
             goalBounds.width / 2 + 2,
             Fade(BLACK, 0.24f));
  DrawCircle(goalBounds.x + goalBounds.width / 2,
             goalBounds.y + goalBounds.height / 2,
             goalBounds.width / 2 + 9,
             Fade(GOLD, 0.18f));
  Assets::DrawTextureInRect(Assets::GetHedwigTexture(), goalBounds, WHITE);
  DrawCircleLines(goalBounds.x + goalBounds.width / 2,
                  goalBounds.y + goalBounds.height / 2,
                  goalBounds.width / 2 + 4,
                  GOLD);
  Assets::DrawTextCNCentered("海德薇",
                             goalBounds.x + goalBounds.width / 2,
                             goalBounds.y + goalBounds.height + 4,
                             14,
                             WHITE);
}

void BattleScene::DrawDeathEaterCaster() {
  float centerX = deathEaterBounds.x + deathEaterBounds.width / 2;
  float centerY = deathEaterBounds.y + deathEaterBounds.height / 2;

  DrawCircle(centerX,
             centerY,
             28,
             Fade(PURPLE, 0.16f));
  Assets::DrawTextureInRect(Assets::GetEnemyTexture("Death Eater"),
                            deathEaterBounds,
                            WHITE);
  DrawCircleLines(centerX,
                  centerY,
                  29,
                  PURPLE);
  Assets::DrawTextCNCentered("食死徒",
                             centerX,
                             deathEaterBounds.y + deathEaterBounds.height + 4,
                             14,
                             PURPLE);
}

void BattleScene::DrawDementorFog(Enemy* enemy, Character* player) {
  if (enemy == nullptr || player == nullptr || enemy->GetName() != "Dementor") {
    return;
  }

  Vector2 enemyCenter = {
      enemy->GetX() + enemy->GetWidth() / 2,
      enemy->GetY() + enemy->GetHeight() / 2
  };
  float pulse = static_cast<float>(sin(GetTime() * 6.0) * 0.5 + 0.5);
  Color fog = Color{22, 20, 32, 255};
  Color edge = Color{92, 82, 118, 255};

  DrawCircle(enemyCenter.x,
             enemyCenter.y,
             46 + pulse * 12,
             Fade(fog, 0.38f));
  DrawCircleLines(enemyCenter.x,
                  enemyCenter.y,
                  58 + pulse * 10,
                  Fade(PURPLE, 0.58f));

  for (int i = 0; i < 5; ++i) {
    float angle = static_cast<float>(GetTime() * 2.2 + i * 1.256f);
    Vector2 inner = {
        enemyCenter.x + static_cast<float>(cos(angle)) * 18.0f,
        enemyCenter.y + static_cast<float>(sin(angle)) * 14.0f
    };
    Vector2 outer = {
        enemyCenter.x + static_cast<float>(cos(angle + 0.25f)) * (48.0f + pulse * 10.0f),
        enemyCenter.y + static_cast<float>(sin(angle + 0.25f)) * (38.0f + pulse * 8.0f)
    };

    DrawLineEx(inner, outer, 8.0f - i, Fade(fog, 0.30f + pulse * 0.12f));
    DrawLineEx(inner, outer, 2.0f, Fade(edge, 0.34f));
  }
}

void BattleScene::DrawDementorNet() {
  if (!dementorNetEffect.active) {
    return;
  }

  Rectangle net = dementorNetEffect.bounds;
  Vector2 center = {net.x + net.width / 2, net.y + net.height / 2};
  float pulse = static_cast<float>(sin(GetTime() * 10.0) * 0.5 + 0.5);
  Color fog = Color{25, 23, 36, 255};
  Color edge = Color{125, 111, 158, 255};

  DrawEllipse(center.x,
              center.y,
              net.width / 2,
              net.height / 2,
              Fade(fog, 0.26f));
  DrawEllipseLines(center.x,
                   center.y,
                   net.width / 2 + pulse * 4.0f,
                   net.height / 2 + pulse * 3.0f,
                   Fade(edge, 0.90f));

  for (int i = 1; i <= 4; ++i) {
    float x = net.x + net.width * i / 5.0f;
    DrawLineEx(Vector2{x, net.y + 5.0f},
               Vector2{x, net.y + net.height - 5.0f},
               2.0f,
               Fade(edge, 0.62f));
  }

  for (int i = 1; i <= 3; ++i) {
    float y = net.y + net.height * i / 4.0f;
    DrawLineEx(Vector2{net.x + 6.0f, y},
               Vector2{net.x + net.width - 6.0f, y},
               2.0f,
               Fade(edge, 0.62f));
  }

  DrawLineEx(Vector2{net.x + 8.0f, net.y + 8.0f},
             Vector2{net.x + net.width - 8.0f, net.y + net.height - 8.0f},
             2.0f,
             Fade(RAYWHITE, 0.42f));
  DrawLineEx(Vector2{net.x + net.width - 8.0f, net.y + 8.0f},
             Vector2{net.x + 8.0f, net.y + net.height - 8.0f},
             2.0f,
             Fade(RAYWHITE, 0.42f));
}

void BattleScene::DrawBattlefield(Game* game) {
  Map* map = game->GetMap();

  std::string mapName = "Unknown Battlefield";

  Color background = DARKGREEN;

  if (map != nullptr) {
    mapName = map->GetName();

    if (mapName == "Hogwarts Castle") {
      background = Color{42, 49, 72, 255};
    } else if (mapName == "Forbidden Forest") {
      background = Color{21, 61, 43, 255};
    } else if (mapName == "Quidditch Pitch") {
      background = Color{68, 118, 67, 255};
    }
  }

  Texture2D* backgroundTexture = Assets::GetMapBackground(mapName);

  if (backgroundTexture != nullptr && backgroundTexture->id != 0) {
    Assets::DrawTextureCover(backgroundTexture,
                             GetScreenWidth(),
                             GetScreenHeight(),
                             WHITE);
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(),
                  Fade(RAYWHITE, 0.20f));
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(),
                  Fade(background, 0.30f));
  } else {
    ClearBackground(background);
  }

  DrawRectangle(0, 0, GetScreenWidth(), 155, Fade(BLACK, 0.42f));

  std::string title = Assets::MapNameCN(mapName) + "战斗";
  Assets::DrawTextCNCentered(title.c_str(), GetScreenWidth() / 2, 32, 30, WHITE);
}

void BattleScene::DrawBattleIntro(Game* game) {
  Character* player = game->GetPlayer();
  Enemy* enemy = game->GetEnemy();
  Map* map = game->GetMap();
  std::string mapName = map == nullptr ? "" : map->GetName();
  std::string difficultyText = "一级";

  if (game->GetDifficulty() == Difficulty::LEVEL_TWO) {
    difficultyText = "二级";
  } else if (game->GetDifficulty() == Difficulty::LEVEL_THREE) {
    difficultyText = "三级";
  }

  DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.42f));

  Rectangle panel = {230, 176, 740, 420};
  DrawRectangleRounded(panel, 0.08f, 10, Fade(BLACK, 0.74f));
  DrawRectangleLinesEx(panel, 3, Fade(GOLD, 0.68f));

  Assets::DrawTextCNCentered("新手引导",
                             GetScreenWidth() / 2,
                             210,
                             38,
                             GOLD);
  Assets::DrawTextCNCentered(TextFormat("%s · %s难度",
                                        Assets::MapNameCN(mapName).c_str(),
                                        difficultyText.c_str()),
                             GetScreenWidth() / 2,
                             258,
                             23,
                             RAYWHITE);

  std::string difficultyLine = "一级：只有特色敌人";
  std::string dangerLine = "躲开敌人技能，生命归零会失败";

  if (game->GetDifficulty() == Difficulty::LEVEL_TWO) {
    difficultyLine = "二级：特色敌人 + 地图障碍";
    dangerLine = "敌人技能和障碍都会扣生命";
  } else if (game->GetDifficulty() == Difficulty::LEVEL_THREE) {
    difficultyLine = "三级：敌人、障碍、黑魔法一起出现";
    dangerLine = "优先躲黑魔法，阿瓦达伤害最高";
  }

  std::string mapTip = "躲避特色敌人技能";

  if (mapName == "Hogwarts Castle") {
    mapTip = "小猫像流星一样扑来，横向绕开";
  } else if (mapName == "Forbidden Forest") {
    mapTip = "毒液落地会留毒池，别踩绿色区域";
  } else if (mapName == "Quidditch Pitch") {
    mapTip = "黑雾网会捕捉你，看到网就立刻侧移";
  }

  std::string specialTip = "L 是专属技能，看准危险时使用";

  if (player != nullptr && player->GetName() == "Harry Potter") {
    specialTip = "哈利：驱散黑暗技能，还能短暂防御";
  } else if (player != nullptr && player->GetName() == "Hermione Granger") {
    specialTip = "赫敏：爆炸伤害高，还能清掉飞来的危险";
  } else if (player != nullptr && player->GetName() == "Ron Weasley") {
    specialTip = "罗恩：让敌人停更久，打断施法节奏";
  }

  std::string title = "目标";
  std::string lines[3] = {
      "收集至少 2 瓶福灵剂",
      "再靠近右上角海德薇",
      "生命不够时先找福灵剂回血"
  };
  Color accent = GOLD;

  if (introStep == 0) {
    title = "先做什么";
    accent = GOLD;
  } else if (introStep == 1) {
    title = "怎么活下来";
    lines[0] = "WASD 或方向键移动";
    lines[1] = difficultyLine;
    lines[2] = dangerLine;
    accent = SKYBLUE;
  } else {
    title = "关键技巧";
    lines[0] = mapTip;
    lines[1] = specialTip;
    lines[2] = "J/I/K 普通咒语，L 留给关键时刻";
    accent = PURPLE;
  }

  Rectangle focus = {300, 306, 600, 176};
  DrawRectangleRounded(focus, 0.10f, 10, Fade(BLACK, 0.46f));
  DrawRectangleLinesEx(focus, 2, Fade(accent, 0.68f));
  Assets::DrawTextCNCentered(title.c_str(),
                             GetScreenWidth() / 2,
                             328,
                             32,
                             accent);

  for (int i = 0; i < 3; ++i) {
    float y = 380.0f + i * 34.0f;
    DrawCircle(354.0f, y + 10.0f, 5.0f, accent);
    Assets::DrawTextCN(lines[i].c_str(), 374.0f, y, 21, RAYWHITE);
  }

  if (player != nullptr) {
    Assets::DrawTextCN(TextFormat("当前生命：%d", player->GetHP()),
                       300,
                       520,
                       19,
                       GREEN);
  }

  if (enemy != nullptr) {
    Assets::DrawTextCN(("敌人：" + Assets::EnemyNameCN(enemy->GetName())).c_str(),
                       720,
                       520,
                       19,
                       ORANGE);
  }

  Assets::DrawTextCNCentered(TextFormat("第 %d / %d 页",
                                        introStep + 1,
                                        GetBattleIntroStepCount()),
                             GetScreenWidth() / 2,
                             548,
                             18,
                             LIGHTGRAY);
  Assets::DrawTextCNCentered(introStep + 1 >= GetBattleIntroStepCount() ?
                                 "按 ENTER 或 SPACE 开始" :
                                 "按 ENTER 或 SPACE 下一步",
                             GetScreenWidth() / 2,
                             570,
                             25,
                             GOLD);
}

void BattleScene::DrawBattleResult(Game* game) {
  if (battleSystem == nullptr) {
    return;
  }

  BattleState state = battleSystem->GetState();

  if (state == BattleState::RUNNING) {
    return;
  }

  DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.55f));

  if (state == BattleState::PLAYER_WIN) {
    const bool hasNextDifficulty = HasNextDifficulty(game);
    const bool finalWin =
        game != nullptr && game->GetDifficulty() == Difficulty::LEVEL_THREE;
    Assets::DrawTextCNCentered(finalWin ? "最终胜利！" : "你赢了！",
                               GetScreenWidth() / 2,
                               242,
                               50,
                               GREEN);
    Rectangle winPanel = {235, 305, 730, hasNextDifficulty ? 150.0f : 112.0f};
    DrawRectangleRounded(winPanel, 0.16f, 8, Fade(BLACK, 0.58f));
    DrawRectangleLinesEx(winPanel, 2, Fade(GREEN, 0.42f));
    const char* successText = battleMessage.empty() ? "靠近海德薇，关卡胜利！"
                                                    : battleMessage.c_str();
    Assets::DrawTextCNCentered(successText,
                               GetScreenWidth() / 2,
                               330,
                               28,
                               Fade(YELLOW, 0.98f));

    if (hasNextDifficulty) {
      const char* nextDifficultyText =
          game->GetDifficulty() == Difficulty::LEVEL_ONE
              ? "是否挑战二级难度？"
              : "是否挑战三级难度？";
      Assets::DrawTextCNCentered(nextDifficultyText,
                                 GetScreenWidth() / 2,
                                 374,
                                 25,
                                 WHITE);
      Assets::DrawTextCNCentered("按 Y 接受挑战    按 N 返回菜单",
                                 GetScreenWidth() / 2,
                                 414,
                                 22,
                                 GOLD);
    } else {
      Assets::DrawTextCNCentered("全部挑战完成",
                                 GetScreenWidth() / 2,
                                 384,
                                 25,
                                 GOLD);
    }
  }

  if (state == BattleState::PLAYER_LOSE) {
    Assets::DrawTextCNCentered("你失败了", GetScreenWidth() / 2, 258, 50, RED);
  }

  Assets::DrawTextCNCentered("按 ENTER 再战一次",
                             GetScreenWidth() / 2,
                             state == BattleState::PLAYER_WIN ? 488 : 388,
                             25,
                             WHITE);

  Assets::DrawTextCNCentered("按 M 返回菜单",
                             GetScreenWidth() / 2,
                             state == BattleState::PLAYER_WIN ? 528 : 428,
                             25,
                             YELLOW);
}

void BattleScene::DrawMapMechanics() {
  for (auto& obstacle : obstacles) {
    if (obstacle.name == "Bludger") {
      DrawCircle(obstacle.bounds.x + obstacle.bounds.width / 2 + 5,
                 obstacle.bounds.y + obstacle.bounds.height / 2 + 7,
                 obstacle.bounds.width / 2,
                 Fade(BLACK, 0.35f));
      DrawCircle(obstacle.bounds.x + obstacle.bounds.width / 2,
                 obstacle.bounds.y + obstacle.bounds.height / 2,
                 obstacle.bounds.width / 2 + 7,
                 Fade(MAROON, 0.24f));
      Assets::DrawTextureInRect(Assets::GetBludgerTexture(),
                                obstacle.bounds,
                                WHITE);
      DrawCircle(obstacle.bounds.x + obstacle.bounds.width * 0.38f,
                 obstacle.bounds.y + obstacle.bounds.height * 0.34f,
                 5,
                 Fade(WHITE, 0.55f));
      DrawCircle(obstacle.bounds.x + obstacle.bounds.width * 0.62f,
                 obstacle.bounds.y + obstacle.bounds.height * 0.67f,
                 4,
                 Fade(BLACK, 0.45f));
      DrawLineEx(Vector2{obstacle.bounds.x + 8, obstacle.bounds.y + 10},
                 Vector2{obstacle.bounds.x + obstacle.bounds.width - 9,
                         obstacle.bounds.y + obstacle.bounds.height - 11},
                 2,
                 Fade(Color{80, 39, 18, 255}, 0.65f));
      DrawCircleLines(obstacle.bounds.x + obstacle.bounds.width / 2,
                      obstacle.bounds.y + obstacle.bounds.height / 2,
                      obstacle.bounds.width / 2 + 4,
                      MAROON);
    } else if (obstacle.name == "Moving Staircase") {
      float visualHeight = obstacle.bounds.width * 0.48f;
      Rectangle visualBounds = {obstacle.bounds.x - 8,
                                obstacle.bounds.y + obstacle.bounds.height -
                                    visualHeight + 8,
                                obstacle.bounds.width + 16,
                                visualHeight};
      DrawImageObstacle(Assets::GetStaircaseObstacleTexture(),
                        visualBounds,
                        obstacle.bounds,
                        Color{226, 171, 96, 255});
    } else if (obstacle.name == "Moving Plant") {
      Rectangle visualBounds;

      if (obstacle.bounds.height > obstacle.bounds.width) {
        float visualHeight = obstacle.bounds.height + 66;
        float visualWidth = visualHeight * 0.64f;
        visualBounds = Rectangle{obstacle.bounds.x + obstacle.bounds.width / 2 -
                                     visualWidth / 2,
                                 obstacle.bounds.y + obstacle.bounds.height -
                                     visualHeight + 20,
                                 visualWidth,
                                 visualHeight};
      } else {
        float visualHeight = 118;
        visualBounds = Rectangle{obstacle.bounds.x - 28,
                                 obstacle.bounds.y + obstacle.bounds.height -
                                     visualHeight + 20,
                                 obstacle.bounds.width + 56,
                                 visualHeight};
      }

      DrawImageObstacle(Assets::GetForestObstacleTexture(),
                        visualBounds,
                        obstacle.bounds,
                        Color{47, 121, 72, 255});
    } else {
      DrawRectangleRec(obstacle.bounds, obstacle.color);
    }

    DrawRectangleLinesEx(obstacle.bounds, 2, Fade(WHITE, 0.65f));
  }

  DrawFelixFelicisPickups();

  if (snitchAvailable) {
    Vector2 center = {
        snitchBounds.x + snitchBounds.width / 2,
        snitchBounds.y + snitchBounds.height / 2
    };
    Vector2 tail = {
        center.x - snitchVelocity.x * 10.0f,
        center.y - snitchVelocity.y * 10.0f
    };

    DrawLineEx(tail, center, 9, Fade(GOLD, 0.24f));
    DrawLineEx(Vector2{center.x - 22, center.y - 5},
               Vector2{center.x - 44, center.y - 15},
               3,
               Fade(RAYWHITE, 0.72f));
    DrawLineEx(Vector2{center.x + 22, center.y - 5},
               Vector2{center.x + 44, center.y - 15},
               3,
               Fade(RAYWHITE, 0.72f));
    Assets::DrawTextureInRect(Assets::GetSnitchTexture(), snitchBounds, WHITE);
    DrawCircleLines(snitchBounds.x + snitchBounds.width / 2,
                    snitchBounds.y + snitchBounds.height / 2,
                    snitchBounds.width / 2 + 5,
                    YELLOW);
  }
}

void BattleScene::DrawDeathEaterMagic() {
  if (!darkSpell.active) {
    return;
  }

  Vector2 center = {
      darkSpell.bounds.x + darkSpell.bounds.width / 2,
      darkSpell.bounds.y + darkSpell.bounds.height / 2
  };
  Vector2 tail = {
      center.x - darkSpell.velocity.x * 7.0f,
      center.y - darkSpell.velocity.y * 7.0f
  };

  DrawLineEx(tail, center, 16, Fade(darkSpell.color, 0.28f));
  DrawLineEx(tail, center, 7, Fade(WHITE, 0.24f));
  DrawCircle(center.x + 3, center.y + 5, 28, Fade(BLACK, 0.28f));
  DrawCircle(center.x, center.y, 29, Fade(darkSpell.color, 0.30f));
  DrawCircle(center.x, center.y, 18, darkSpell.color);
  DrawCircle(center.x - 5, center.y - 6, 6, Fade(WHITE, 0.75f));
  DrawCircleLines(center.x, center.y, 31, WHITE);
  DrawCircleLines(center.x, center.y, 38, Fade(darkSpell.color, 0.65f));

  std::string spellName = darkSpell.name;

  if (spellName == "Avada Kedavra") {
    spellName = "阿瓦达索命";
  } else if (spellName == "Crucio") {
    spellName = "钻心剜骨";
  } else if (spellName == "Imperio") {
    spellName = "魂魄出窍";
  }

  Assets::DrawTextCN(spellName.c_str(),
                     center.x - 42,
                     center.y + 34,
                     16,
                     WHITE);
}

void BattleScene::DrawSpiderVenom() {
  Color venom = Color{126, 230, 62, 255};
  Color acid = Color{38, 116, 35, 255};
  float time = static_cast<float>(GetTime());

  if (venomEffect.poolActive) {
    float progress = 1.0f - venomEffect.poolTimer / 2.2f;

    if (progress < 0) {
      progress = 0;
    }

    if (progress > 1) {
      progress = 1;
    }

    Vector2 center = {
        venomEffect.poolBounds.x + venomEffect.poolBounds.width / 2,
        venomEffect.poolBounds.y + venomEffect.poolBounds.height / 2
    };
    DrawEllipse(center.x,
                center.y,
                venomEffect.poolBounds.width / 2,
                venomEffect.poolBounds.height / 2,
                Fade(acid, 0.42f));
    DrawEllipse(center.x,
                center.y,
                venomEffect.poolBounds.width / 2 - 8,
                venomEffect.poolBounds.height / 2 - 7,
                Fade(venom, 0.30f));
    DrawEllipseLines(center.x,
                     center.y,
                     venomEffect.poolBounds.width / 2 + 3,
                     venomEffect.poolBounds.height / 2 + 2,
                     Fade(LIME, 0.84f - progress * 0.30f));

    for (int i = 0; i < 7; ++i) {
      float angle = time * 1.8f + i * 0.9f;
      float bubbleX = center.x + static_cast<float>(cos(angle)) *
          (12 + i * 3);
      float bubbleY = center.y + static_cast<float>(sin(angle * 1.25f)) *
          (7 + i);
      float bubbleRadius = 2.5f + static_cast<float>((i % 3));
      DrawCircle(bubbleX, bubbleY, bubbleRadius, Fade(RAYWHITE, 0.38f));
      DrawCircleLines(bubbleX, bubbleY, bubbleRadius + 2, Fade(LIME, 0.42f));
    }
  }

  if (!venomEffect.projectileActive) {
    return;
  }

  Vector2 center = {
      venomEffect.projectileBounds.x + venomEffect.projectileBounds.width / 2,
      venomEffect.projectileBounds.y + venomEffect.projectileBounds.height / 2
  };
  Vector2 tail = {
      center.x - venomEffect.velocity.x * 8.0f,
      center.y - venomEffect.velocity.y * 8.0f
  };

  DrawLineEx(tail, center, 14, Fade(acid, 0.42f));
  DrawLineEx(tail, center, 6, Fade(venom, 0.64f));
  DrawCircle(center.x + 4, center.y + 5, 16, Fade(BLACK, 0.25f));
  DrawCircle(center.x, center.y, 15, Fade(venom, 0.78f));
  DrawCircle(center.x - 4, center.y - 5, 5, Fade(RAYWHITE, 0.70f));
  DrawCircleLines(center.x, center.y, 19, Fade(LIME, 0.86f));
}

void BattleScene::DrawSpecialEffect() {
  if (!specialEffect.active) {
    return;
  }

  float progress = 1.0f - specialEffect.timer / 0.65f;
  float radius = 34 + progress * 72;
  Color color = Fade(specialEffect.color, 1.0f - progress * 0.55f);
  float time = static_cast<float>(GetTime());

  DrawCircle(specialEffect.position.x,
             specialEffect.position.y,
             radius,
             Fade(color, 0.22f));
  DrawCircle(specialEffect.position.x,
             specialEffect.position.y,
             radius * 0.38f,
             Fade(WHITE, 0.16f));
  DrawCircleLines(specialEffect.position.x,
                  specialEffect.position.y,
                  radius,
                  color);
  DrawCircleLines(specialEffect.position.x,
                  specialEffect.position.y,
                  radius * 0.62f,
                  Fade(WHITE, 0.85f));

  for (int i = 0; i < 12; ++i) {
    float angle = time * 1.8f + i * 0.523f;
    float inner = radius * 0.34f;
    float outer = radius * (0.82f + (i % 3) * 0.05f);
    Vector2 start = {
        specialEffect.position.x + static_cast<float>(cos(angle)) * inner,
        specialEffect.position.y + static_cast<float>(sin(angle)) * inner
    };
    Vector2 end = {
        specialEffect.position.x + static_cast<float>(cos(angle)) * outer,
        specialEffect.position.y + static_cast<float>(sin(angle)) * outer
    };
    DrawLineEx(start, end, 3, Fade(color, 0.70f - progress * 0.35f));
    DrawCircle(end.x,
               end.y,
               2.5f + (i % 2),
              Fade(WHITE, 0.78f - progress * 0.35f));
  }
}

void BattleScene::DrawFilchCatAttackEffect() {
  if (!catAttackEffect.active) {
    return;
  }

  Vector2 center = catAttackEffect.position;
  Vector2 velocity = catAttackEffect.velocity;
  float speed = sqrt(velocity.x * velocity.x + velocity.y * velocity.y);
  Vector2 forward = {1.0f, 0};

  if (speed > 1.0f) {
    forward = Vector2{velocity.x / speed, velocity.y / speed};
  }

  Vector2 side = {-forward.y, forward.x};
  float pulse = static_cast<float>(sin(GetTime() * 18.0) * 0.5 + 0.5);
  float radius = 15.0f + pulse * 1.5f;
  Color fur = Color{248, 196, 92, 255};
  Vector2 tail = {center.x - forward.x * 66.0f,
                  center.y - forward.y * 66.0f};
  Vector2 midTail = {center.x - forward.x * 36.0f,
                     center.y - forward.y * 36.0f};
  Vector2 leftTail = {tail.x + side.x * 10.0f, tail.y + side.y * 10.0f};
  Vector2 rightTail = {tail.x - side.x * 10.0f, tail.y - side.y * 10.0f};
  Vector2 nose = {center.x + forward.x * 18.0f,
                  center.y + forward.y * 18.0f};

  DrawLineEx(leftTail, nose, 10.0f, Fade(ORANGE, 0.22f));
  DrawLineEx(rightTail, nose, 10.0f, Fade(GOLD, 0.20f));
  DrawLineEx(midTail, center, 18.0f, Fade(Color{255, 120, 40, 255}, 0.34f));
  DrawCircle(tail.x, tail.y, 7.0f, Fade(GOLD, 0.18f));

  DrawCircle(center.x + 2.0f, center.y + 4.0f, radius + 3.0f, Fade(BLACK, 0.24f));
  DrawTriangle(Vector2{center.x + side.x * 14.0f - forward.x * 5.0f,
                       center.y + side.y * 14.0f - forward.y * 5.0f},
               Vector2{center.x + side.x * 9.0f - forward.x * 25.0f,
                       center.y + side.y * 9.0f - forward.y * 25.0f},
               Vector2{center.x + side.x * 3.0f - forward.x * 8.0f,
                       center.y + side.y * 3.0f - forward.y * 8.0f},
               fur);
  DrawTriangle(Vector2{center.x - side.x * 14.0f - forward.x * 5.0f,
                       center.y - side.y * 14.0f - forward.y * 5.0f},
               Vector2{center.x - side.x * 9.0f - forward.x * 25.0f,
                       center.y - side.y * 9.0f - forward.y * 25.0f},
               Vector2{center.x - side.x * 3.0f - forward.x * 8.0f,
                       center.y - side.y * 3.0f - forward.y * 8.0f},
               fur);
  DrawCircle(center.x, center.y, radius, fur);
  DrawCircle(center.x + side.x * 6.0f + forward.x * 4.0f,
             center.y + side.y * 6.0f + forward.y * 4.0f,
             2.8f,
             BLACK);
  DrawCircle(center.x - side.x * 6.0f + forward.x * 4.0f,
             center.y - side.y * 6.0f + forward.y * 4.0f,
             2.8f,
             BLACK);
  DrawTriangle(Vector2{center.x + side.x * 3.0f + forward.x * 10.0f,
                       center.y + side.y * 3.0f + forward.y * 10.0f},
               Vector2{center.x - side.x * 3.0f + forward.x * 10.0f,
                       center.y - side.y * 3.0f + forward.y * 10.0f},
               Vector2{center.x + forward.x * 15.0f,
                       center.y + forward.y * 15.0f},
               MAROON);
  DrawCircleLines(center.x, center.y, radius + 4.0f, Fade(ORANGE, 0.82f));
  DrawCircle(center.x + forward.x * 22.0f,
             center.y + forward.y * 22.0f,
             3.0f,
             Fade(WHITE, 0.80f));
}

void BattleScene::DrawBounceEffect() {
  if (!bounceEffect.active) {
    return;
  }

  float progress = 1.0f - bounceEffect.timer / 0.42f;
  float radius = 22 + progress * 54;
  Color color = Fade(bounceEffect.color, 0.75f - progress * 0.45f);

  DrawCircleLines(bounceEffect.position.x,
                  bounceEffect.position.y,
                  radius,
                  color);
  DrawCircleLines(bounceEffect.position.x,
                  bounceEffect.position.y,
                  radius * 0.58f,
                  Fade(WHITE, 0.55f));
  DrawLineEx(Vector2{bounceEffect.position.x - radius,
                     bounceEffect.position.y},
             Vector2{bounceEffect.position.x + radius,
                     bounceEffect.position.y},
             3,
             Fade(color, 0.65f));
  DrawLineEx(Vector2{bounceEffect.position.x,
                     bounceEffect.position.y - radius},
             Vector2{bounceEffect.position.x,
                     bounceEffect.position.y + radius},
             3,
             Fade(color, 0.65f));
}

void BattleScene::Draw(Game* game) {
  DrawBattlefield(game);

  Character* player = game->GetPlayer();

  Enemy* enemy = game->GetEnemy();

  if (player == nullptr || enemy == nullptr)
    return;

  if (rulesVisible && battleSystem != nullptr &&
      battleSystem->GetState() == BattleState::RUNNING) {
    DrawBattleIntro(game);
    return;
  }

  /*
      玩家
  */

  DrawMapMechanics();

  DrawGoal();

  if (HasDeathEaterChallenge(game)) {
    DrawDeathEaterCaster();
    DrawDeathEaterMagic();
  }

  DrawDementorFog(enemy, player);
  DrawDementorNet();
  DrawSpiderVenom();

  player->Draw();

  /*
      敌人
  */

  enemy->Draw();

  /*
      咒语飞弹
  */

  for (auto projectile : projectiles) {
    projectile->Draw();
  }

  DrawSpecialEffect();

  DrawFilchCatAttackEffect();

  DrawBounceEffect();

  /*
      UI
  */

  std::string difficultyText = "一级";

  if (game->GetDifficulty() == Difficulty::LEVEL_TWO) {
    difficultyText = "二级";
  } else if (game->GetDifficulty() == Difficulty::LEVEL_THREE) {
    difficultyText = "三级";
  }

  std::string attackText = "敌人攻击：" +
      Assets::AttackNameCN(enemy->GetAttackName());
  Rectangle hudPanel = {22, 76, 1156, 72};
  Rectangle infoBlocks[4] = {
      Rectangle{42, 92, 258, 42},
      Rectangle{320, 92, 258, 42},
      Rectangle{598, 92, 258, 42},
      Rectangle{876, 92, 282, 42}
  };

  auto DrawPanel = [](const Rectangle& panel, Color fill, Color border) {
    DrawRectangleRounded(panel, 0.04f, 8, fill);
    DrawRectangleLinesEx(panel, 2, border);
  };

  auto BeginClip = [](const Rectangle& rect) {
    BeginScissorMode(static_cast<int>(rect.x),
                     static_cast<int>(rect.y),
                     static_cast<int>(rect.width),
                     static_cast<int>(rect.height));
  };

  DrawPanel(hudPanel, Fade(BLACK, 0.58f), Fade(GOLD, 0.30f));

  std::string obstacleText =
      HasObstacleChallenge(game) ? "障碍会扣生命" : "无障碍";
  std::string darkText =
      HasDeathEaterChallenge(game) ? "黑魔法会扣生命" : "无黑魔法";
  std::string mapThreat = obstacleText + " · " + darkText;
  std::string goalText = TextFormat("福灵剂 %d/3  海德薇", felixCollected);

  if (enemy->GetName() == "Acromantula") {
    mapThreat = "毒液会扣生命 · " + obstacleText;
  } else if (enemy->GetName() == "Argus Filch") {
    mapThreat = "小猫攻击扣生命 · " + obstacleText;
  } else if (enemy->GetName() == "Dementor") {
    mapThreat = "黑雾网扣生命 · " + obstacleText;
  }

  const char* labels[4] = {"难度", "目标", "地图威胁", "敌人"};
  std::string values[4] = {
      difficultyText,
      goalText,
      mapThreat,
      Assets::EnemyNameCN(enemy->GetName()) + " 生命:" +
          TextFormat("%d", enemy->GetHP())
  };
  Color valueColors[4] = {GOLD, WHITE, YELLOW, ORANGE};

  for (int i = 0; i < 4; ++i) {
    DrawRectangleRounded(infoBlocks[i], 0.10f, 8, Fade(BLACK, 0.36f));
    BeginClip(Rectangle{infoBlocks[i].x + 10,
                        infoBlocks[i].y + 4,
                        infoBlocks[i].width - 20,
                        infoBlocks[i].height - 8});
    Assets::DrawTextCN(labels[i], infoBlocks[i].x + 12, infoBlocks[i].y + 4, 14, LIGHTGRAY);
    Assets::DrawTextCN(values[i].c_str(),
                       infoBlocks[i].x + 12,
                       infoBlocks[i].y + 21,
                       16,
                       valueColors[i]);
    EndScissorMode();
  }

  Rectangle commandPanel = {22, 642, 1156, 112};
  DrawPanel(commandPanel, Fade(BLACK, 0.54f), Fade(WHITE, 0.24f));

  float columnX[4] = {38, 322, 606, 890};
  float columnW[4] = {262, 262, 262, 262};

  for (int i = 0; i < 4; ++i) {
    BeginClip(Rectangle{columnX[i], 652, columnW[i], 92});

    if (i == 0) {
      Assets::DrawTextCN("移动", columnX[i], 658, 17, WHITE);
      Assets::DrawTextCN("WASD 或方向键移动", columnX[i], 687, 17, RAYWHITE);
      Assets::DrawTextCN("更靠近海德薇才通关", columnX[i], 714, 17, GOLD);
    } else if (i == 1) {
      Assets::DrawTextCN("普通咒语", columnX[i], 658, 17, WHITE);
      Assets::DrawTextCN("J 缴械咒  I 火焰咒", columnX[i], 687, 17, YELLOW);
      Assets::DrawTextCN("K 护盾  消耗生命", columnX[i], 714, 17, SKYBLUE);
    } else if (i == 2) {
      Assets::DrawTextCN("专属技能", columnX[i], 658, 17, WHITE);
      Assets::DrawTextCN("L 释放  消耗生命", columnX[i], 687, 17, MAGENTA);

      if (specialCooldown > 0) {
        Assets::DrawTextCN(TextFormat("专属冷却：%.1f", specialCooldown),
                           columnX[i],
                           714,
                           17,
                           MAGENTA);
      } else {
        Assets::DrawTextCN("专属技能已就绪", columnX[i], 714, 17, LIGHTGRAY);
      }
    } else {
      Assets::DrawTextCN("当前状态", columnX[i], 658, 17, WHITE);

      if (spellCooldown > 0) {
        Assets::DrawTextCN(TextFormat("施法间隔：%.1f", spellCooldown),
                           columnX[i],
                           687,
                           17,
                           YELLOW);
      } else {
        Assets::DrawTextCN("施法间隔已就绪", columnX[i], 687, 17, LIGHTGRAY);
      }

      if (player->HasDefenseBoost()) {
        Assets::DrawTextCN("防御强化中", columnX[i], 714, 17, GOLD);
      } else if (player->IsSlowed()) {
        Assets::DrawTextCN("蛛丝/毒液减速", columnX[i], 714, 17, LIGHTGRAY);
      } else if (HasDeathEaterChallenge(game)) {
        Assets::DrawTextCN("黑魔法会追踪", columnX[i], 714, 17, PURPLE);
      } else {
        Assets::DrawTextCN("注意地图障碍", columnX[i], 714, 17, RAYWHITE);
      }
    }

    EndScissorMode();
  }

  if (battleMessageTimer > 0) {
    float alpha = battleMessageTimer > 0.4f ? 0.72f : battleMessageTimer / 0.4f;
    DrawRectangleRounded(Rectangle{240, 318, 720, 78},
                         0.20f,
                         8,
                         Fade(BLACK, 0.46f * alpha));
    Assets::DrawTextCNCentered(battleMessage.c_str(),
                               GetScreenWidth() / 2,
                               336,
                               30,
                               Fade(YELLOW, alpha));
  }

  DrawBattleResult(game);
}
