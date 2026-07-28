#include "CharacterScene.h"
#include "../core/Assets.h"
#include "../core/Input.h"
#include "../core/game.h"
#include "../core/sceneType.h"
#include "../player/Harry.h"
#include "../player/Hermione.h"
#include "../player/Ron.h"
#include "raylib.h"

CharacterSelectScene::CharacterSelectScene() {
  selected = 0;
}

void CharacterSelectScene::Update(Game* game) {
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
    if (selected == 0)
      game->SetPlayer(new Harry());

    else if (selected == 1)
      game->SetPlayer(new Hermione());

    else
      game->SetPlayer(new Ron());

    game->ChangeScene(SceneType::MAP_SELECT);
  }
}

void CharacterSelectScene::Draw(Game* game) {
  (void)game;

  Assets::DrawTextureCover(Assets::GetCharacterSelectBackground(),
                           GetScreenWidth(), GetScreenHeight(), WHITE);
  DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(),
                Fade(RAYWHITE, 0.12f));
  DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.18f));

  Assets::DrawTextCNCentered("选择你的巫师", GetScreenWidth() / 2, 55, 40,
                             WHITE);
  DrawRectangleRounded(Rectangle{330, 103, 540, 42}, 0.22f, 8,
                       Fade(BLACK, 0.42f));
  Assets::DrawTextCNCentered("左右/上下切换,ENTER 确认", GetScreenWidth() / 2,
                             110, 26, RAYWHITE);

  const char* names[3] = {"哈利·波特", "赫敏·格兰杰", "罗恩·韦斯莱"};
  const char* englishNames[3] = {"Harry Potter", "Hermione Granger",
                                 "Ron Weasley"};
  const char* skills[3] = {"专属：呼神护卫", "专属：霹雳爆炸", "专属：漂浮咒"};
  const char* details[3] = {"对摄魂怪额外有效，适合魁地奇球场",
                            "高爆发伤害，适合快速击败强敌",
                            "能让敌人短暂漂浮，适合控制节奏"};
  const char* stats[3] = {"生命 100 / 咒语消耗生命", "生命 90 / 咒语消耗生命",
                          "生命 110 / 咒语消耗生命"};

  for (int i = 0; i < 3; i++) {
    float x = 80 + i * 373;
    Rectangle card = {x, 165, 300, 485};
    bool isSelected = (i == selected);
    Color border = isSelected ? GOLD : Fade(WHITE, 0.40f);

    DrawRectangleRounded(card, 0.04f, 8, Fade(BLACK, 0.52f));
    if (isSelected) {
      DrawRectangleRounded(card, 0.04f, 8, Fade(GOLD, 0.16f));
      DrawRectangleLinesEx(Rectangle{x - 7, 158, 314, 499}, 7, GOLD);
      DrawRectangleRec(Rectangle{x, 165, 300, 42}, Fade(GOLD, 0.92f));
      Assets::DrawTextCNCentered("当前选择", x + 150, 172, 22,
                                 Color{35, 28, 8, 255});
    }
    DrawRectangleRoundedLines(card, 0.04f, 8, border);

    Texture2D* texture = Assets::GetCharacterTexture(englishNames[i]);
    Assets::DrawTextureInRect(texture, Rectangle{x + 55, 195, 190, 190}, WHITE);
    DrawRectangleLinesEx(Rectangle{x + 55, 195, 190, 190}, 2,
                         Fade(WHITE, 0.65f));

    Assets::DrawTextCNCentered(names[i], x + 150, 415, isSelected ? 31 : 28,
                               isSelected ? GOLD : WHITE);
    Assets::DrawTextCN(skills[i], x + 35, 470, 23, YELLOW);
    Assets::DrawTextCN(details[i], x + 35, 510, 20, RAYWHITE);
    Assets::DrawTextCN(stats[i], x + 35, 565, 20, LIGHTGRAY);
  }
}
