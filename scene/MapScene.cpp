#include "MapScene.h"
#include "../core/Assets.h"
#include "../core/Input.h"
#include "../core/game.h"
#include "../core/sceneType.h"
#include "../maps/ForbiddenForestMap.h"
#include "../maps/HogwartsMap.h"
#include "../maps/QuidditchMap.h"
#include "raylib.h"

MapSelectScene::MapSelectScene() {
  selected = 0;
}

void MapSelectScene::Update(Game* game) {
  bool confirm = Input::ConfirmPressed();

  if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
    Vector2 mouse = GetMousePosition();

    for (int i = 0; i < 3; ++i) {
      Rectangle card = {80.0f + i * 373.0f, 165, 300, 485};

      if (CheckCollisionPointRec(mouse, card)) {
        selected = i;
        confirm = true;
      }
    }
  }

  if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_RIGHT)) {
    selected++;

    if (selected > 2)
      selected = 0;
  }

  if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_LEFT)) {
    selected--;

    if (selected < 0)
      selected = 2;
  }

  if (confirm) {
    if (selected == 0) {
      game->SetMap(new HogwartsMap());

    }

    else if (selected == 1) {
      game->SetMap(new ForbiddenForestMap());

    }

    else {
      game->SetMap(new QuidditchMap());
    }

    game->ChangeScene(SceneType::BATTLE);
  }
}

void MapSelectScene::Draw(Game* game) {
  (void)game;

  Assets::DrawTextureCover(Assets::GetMapSelectBackground(), GetScreenWidth(),
                           GetScreenHeight(), WHITE);
  DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.32f));

  Assets::DrawTextCNCentered("选择战斗地图", GetScreenWidth() / 2, 55, 40,
                             WHITE);
  DrawRectangleRounded(Rectangle{275, 103, 650, 42}, 0.22f, 8,
                       Fade(BLACK, 0.42f));
  Assets::DrawTextCNCentered("每张地图都有不同敌人、障碍和食死徒黑魔法",
                             GetScreenWidth() / 2, 110, 25, RAYWHITE);

  const char* maps[3] = {

      "Hogwarts Castle",

      "Forbidden Forest",

      "Quidditch Pitch"

  };
  const char* names[3] = {"霍格沃茨城堡", "禁林", "魁地奇球场"};
  const char* enemies[3] = {"对手：费尔奇", "对手：八眼巨蛛", "对手：摄魂怪"};
  const char* features[3] = {"移动楼梯障碍；费尔奇会用猫咪攻击",
                             "移动植物障碍；蛛丝攻击会减速",
                             "游走球障碍；金色飞贼可恢复生命"};

  for (int i = 0; i < 3; i++) {
    float x = 80 + i * 373;
    Rectangle card = {x, 165, 300, 485};
    bool isSelected = (i == selected);
    Color border = isSelected ? GOLD : Fade(WHITE, 0.40f);

    DrawRectangleRounded(card, 0.04f, 8, Fade(BLACK, 0.56f));
    if (isSelected) {
      DrawRectangleRounded(card, 0.04f, 8, Fade(GOLD, 0.16f));
      DrawRectangleLinesEx(Rectangle{x - 7, 158, 314, 499}, 7, GOLD);
      DrawRectangleRec(Rectangle{x, 165, 300, 42}, Fade(GOLD, 0.92f));
      Assets::DrawTextCNCentered("当前选择", x + 150, 172, 22,
                                 Color{35, 28, 8, 255});
    }
    DrawRectangleRoundedLines(card, 0.04f, 8, border);

    Texture2D* background = Assets::GetMapBackground(maps[i]);
    Assets::DrawTextureInRect(background, Rectangle{x + 25, 195, 250, 160},
                              WHITE);
    DrawRectangleRec(Rectangle{x + 25, 195, 250, 160}, Fade(RAYWHITE, 0.18f));
    DrawRectangleLinesEx(Rectangle{x + 25, 195, 250, 160}, 2,
                         Fade(WHITE, 0.65f));

    Assets::DrawTextCNCentered(names[i], x + 150, 390, isSelected ? 31 : 28,
                               isSelected ? GOLD : WHITE);
    Assets::DrawTextCN(enemies[i], x + 35, 455, 22, YELLOW);
    Assets::DrawTextCN(features[i], x + 35, 505, 20, RAYWHITE);
    Assets::DrawTextCN("通用威胁：食死徒黑魔法", x + 35, 565, 20, LIGHTGRAY);
  }
}
