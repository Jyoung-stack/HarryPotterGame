#include "DifficultyScene.h"
#include "../core/Assets.h"
#include "../core/Difficulty.h"
#include "../core/Input.h"
#include "../core/game.h"
#include "../core/sceneType.h"
#include "raylib.h"

DifficultyScene::DifficultyScene() {
  selected = 0;
}

void DifficultyScene::Update(Game* game) {
  bool confirm = Input::ConfirmPressed();

  if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
    Vector2 mouse = GetMousePosition();

    for (int i = 0; i < 3; ++i) {
      Rectangle card = {80.0f + i * 373.0f, 205, 300, 420};

      if (CheckCollisionPointRec(mouse, card)) {
        selected = i;
        confirm = true;
      }
    }
  }

  if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_DOWN)) {
    selected++;

    if (selected > 2) {
      selected = 0;
    }
  }

  if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_UP)) {
    selected--;

    if (selected < 0) {
      selected = 2;
    }
  }

  if (confirm) {
    if (selected == 0) {
      game->SetDifficulty(Difficulty::LEVEL_ONE);
    } else if (selected == 1) {
      game->SetDifficulty(Difficulty::LEVEL_TWO);
    } else {
      game->SetDifficulty(Difficulty::LEVEL_THREE);
    }

    game->ChangeScene(SceneType::CHARACTER_SELECT);
  }
}

void DifficultyScene::Draw(Game* game) {
  (void)game;

  Assets::DrawTextureCover(Assets::GetDifficultyBackground(), GetScreenWidth(),
                           GetScreenHeight(), WHITE);
  DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.30f));

  Assets::DrawTextCNCentered("难度选择", GetScreenWidth() / 2, 58, 44, WHITE);
  DrawRectangleRounded(Rectangle{320, 112, 560, 42}, 0.22f, 8,
                       Fade(BLACK, 0.48f));
  Assets::DrawTextCNCentered("左右/上下切换，ENTER 确认", GetScreenWidth() / 2,
                             119, 25, RAYWHITE);

  const char* titles[3] = {"一级：简单", "二级：标准", "三级：困难"};
  const char* subtitles[3] = {"特色敌人", "障碍挑战", "黑魔法来袭"};
  const char* line1[3] = {"每张地图只有特色敌人", "加入地图特色障碍",
                          "加入食死徒黑魔法"};
  const char* line2[3] = {"城堡费尔奇、禁林蜘蛛、魁地奇摄魂怪",
                          "撞到障碍会扣生命", "黑魔法命中会扣生命"};
  const char* line3[3] = {"适合新手熟悉操作和技能",
                          "躲避移动楼梯、植物、游走球",
                          "阿瓦达索命、钻心剜骨、魂魄出窍"};

  for (int i = 0; i < 3; ++i) {
    float x = 80 + i * 373;
    Rectangle card = {x, 205, 300, 420};
    bool isSelected = (i == selected);

    DrawRectangleRounded(card, 0.04f, 8, Fade(BLACK, 0.60f));

    if (isSelected) {
      DrawRectangleRounded(card, 0.04f, 8, Fade(GOLD, 0.18f));
      DrawRectangleLinesEx(Rectangle{x - 7, 198, 314, 434}, 7, GOLD);
      DrawRectangleRec(Rectangle{x, 205, 300, 44}, Fade(GOLD, 0.94f));
      Assets::DrawTextCNCentered("当前选择", x + 150, 213, 22,
                                 Color{35, 28, 8, 255});
    } else {
      DrawRectangleLinesEx(card, 2, Fade(WHITE, 0.42f));
    }

    Assets::DrawTextCNCentered(titles[i], x + 150, 285, isSelected ? 34 : 31,
                               isSelected ? GOLD : WHITE);
    Assets::DrawTextCNCentered(subtitles[i], x + 150, 340, 24, YELLOW);
    float detailX = x + ((i == 0) ? 14 : 28);

    Assets::DrawTextCN(line1[i], detailX, 405, 20, RAYWHITE);
    Assets::DrawTextCN(line2[i], detailX, 455, 20, RAYWHITE);
    Assets::DrawTextCN(line3[i], detailX, 525, 20, LIGHTGRAY);
  }
}
