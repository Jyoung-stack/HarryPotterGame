#include "MenuScene.h"

#include "../core/sceneType.h"

#include "../core/Assets.h"
#include "../core/Input.h"
#include "../core/game.h"

#include "raylib.h"

MenuScene::MenuScene() {
  selectedOption = 0;
}

void MenuScene::Update(Game* game) {
  Rectangle beginnerCard = {238, 330, 330, 164};
  Rectangle normalCard = {632, 330, 330, 164};
  bool confirm = Input::ConfirmPressed();

  if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
    Vector2 mouse = GetMousePosition();

    if (CheckCollisionPointRec(mouse, beginnerCard)) {
      selectedOption = 0;
      confirm = true;
    } else if (CheckCollisionPointRec(mouse, normalCard)) {
      selectedOption = 1;
      confirm = true;
    }
  }

  if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_A) ||
      IsKeyPressed(KEY_W)) {
    selectedOption = 0;
  }

  if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_D) ||
      IsKeyPressed(KEY_S)) {
    selectedOption = 1;
  }

  if (confirm) {
    game->SetBeginnerMode(selectedOption == 0);
    game->ChangeScene(SceneType::DIFFICULTY_SELECT);
  }
}

void MenuScene::Draw(Game* game) {
  (void)game;

  Assets::DrawTextureCover(Assets::GetMenuBackground(),
                           GetScreenWidth(),
                           GetScreenHeight(),
                           WHITE);
  DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(),
                Fade(BLACK, 0.38f));

  Assets::DrawTextCNCentered("哈利波特魔法冒险",
                             GetScreenWidth() / 2,
                             120,
                             66,
                             WHITE);

  Assets::DrawTextCNCentered("选择玩家类型",
                             GetScreenWidth() / 2,
                             246,
                             36,
                             YELLOW);

  Rectangle beginnerCard = {238, 330, 330, 164};
  Rectangle normalCard = {632, 330, 330, 164};

  auto DrawOption = [](Rectangle card,
                       const char* title,
                       const char* line1,
                       const char* line2,
                       bool selected) {
    Color accent = selected ? GOLD : Fade(RAYWHITE, 0.72f);
    DrawRectangleRounded(card, 0.08f, 8, Fade(BLACK, selected ? 0.62f : 0.46f));
    DrawRectangleLinesEx(card, selected ? 4 : 2, accent);
    Assets::DrawTextCNCentered(title,
                               card.x + card.width / 2,
                               card.y + 30,
                               30,
                               selected ? GOLD : WHITE);
    Assets::DrawTextCNCentered(line1,
                               card.x + card.width / 2,
                               card.y + 84,
                               20,
                               RAYWHITE);
    Assets::DrawTextCNCentered(line2,
                               card.x + card.width / 2,
                               card.y + 118,
                               20,
                               LIGHTGRAY);
  };

  DrawOption(beginnerCard,
             "新手玩家",
             "进入战斗前逐页引导",
             "适合第一次试玩",
             selectedOption == 0);
  DrawOption(normalCard,
             "普通玩家",
             "直接进入实战",
             "不显示战斗说明",
             selectedOption == 1);

  Assets::DrawTextCNCentered("方向键或 WASD 切换，ENTER 确认",
                             GetScreenWidth() / 2,
                             560,
                             31,
                             RAYWHITE);
}
