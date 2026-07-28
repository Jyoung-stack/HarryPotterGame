#include "Character.h"
#include "../core/Assets.h"
#include "raylib.h"

Character::Character(std::string name, int hp, int magic)
    : Entity(200, 300, 36, 36) {
  this->name = name;
  this->hp = hp;
  this->maxHp = hp;
  this->magic = magic;
  this->maxMagic = magic;
  speed = 5.0f;
  shieldActive = false;
  shieldTimer = 0;
  defenseBoostTimer = 0;
  slowTimer = 0;
}

Character::~Character() {}

void Character::Update() {
  float dx = 0;
  float dy = 0;
  float currentSpeed = (slowTimer > 0) ? speed * 0.55f : speed;
  if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))
    dy -= currentSpeed;

  if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN))
    dy += currentSpeed;

  if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))
    dx -= currentSpeed;

  if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT))
    dx += currentSpeed;

  Move(dx, dy);
  if (x < 0) {
    x = 0;
  }

  if (y < 0) {
    y = 0;
  }

  if (x + width > GetScreenWidth()) {
    x = GetScreenWidth() - width;
  }

  if (y + height > GetScreenHeight()) {
    y = GetScreenHeight() - height;
  }

  UpdateShield();
}

void Character::Draw() {
  Texture2D* texture = Assets::GetCharacterTexture(name);
  Rectangle portrait = {x - 5, y - 16, 44, 50};
  Vector2 center = {x + width / 2, y + 6};

  if (texture != nullptr && texture->id != 0) {
    DrawCircle(center.x + 2, center.y + 4, 27, Fade(BLACK, 0.28f));
    DrawCircle(center.x, center.y, 27, Fade(WHITE, 0.20f));
    Assets::DrawTextureInRect(texture, portrait, WHITE);
    DrawCircleLines(center.x, center.y, 28, WHITE);
    DrawCircleLines(center.x, center.y, 32, Fade(SKYBLUE, 0.62f));
  } else {
    DrawRectangle(x, y, width, height, BLUE);
  }

  std::string displayName = Assets::CharacterNameCN(name);
  Assets::DrawTextCN(displayName.c_str(), x - 12, y - 46, 16, WHITE);

  Rectangle hpBadge = {x - 9, y + 40, width + 18, 24};
  DrawRectangleRounded(hpBadge, 0.28f, 8, Fade(BLACK, 0.58f));
  DrawRectangleLinesEx(hpBadge, 1, Fade(GREEN, 0.70f));
  Assets::DrawTextCN(TextFormat("生命:%d", hp), x - 3, y + 44, 15, GREEN);
  if (shieldActive)

  {
    DrawCircleLines(

        x + width / 2,

        y + height / 2,

        27,

        SKYBLUE

    );
  }

  if (defenseBoostTimer > 0) {
    DrawCircleLines(x + width / 2, y + height / 2, 32, GOLD);
  }

  if (slowTimer > 0) {
    Assets::DrawTextCN("减速", x + 3, y + 68, 15, LIGHTGRAY);
  }
}

// 角色受到伤害
void Character::TakeDamage(int damage) {
  if (shieldActive) {
    damage *= 0.2f;
  } else if (defenseBoostTimer > 0) {
    damage *= 0.5f;
  }

  if (damage <= 0) {
    damage = 1;
  }

  hp -= damage;

  if (hp < 0) {
    hp = 0;
  }
}

bool Character::UseMagic(

    int amount

)

{
  if (hp <= amount)

  {
    return false;
  }

  hp -= amount;

  if (hp < 0) {
    hp = 0;
  }

  return true;
}

bool Character::HasMagic(int amount) {
  return hp > amount;
}

bool Character::IsDead() {
  return hp <= 0;
}

std::string Character::GetName() {
  return name;
}

int Character::GetHP() {
  return hp;
}

int Character::GetMagic() {
  return magic;
}

bool Character::ActivateShield() {
  if (shieldActive) {
    return false;
  }

  if (!UseMagic(20)) {
    return false;
  }

  shieldActive = true;

  shieldTimer = 3.0f;

  return true;
}

void Character::ApplyDefenseBoost(float duration) {
  if (duration > defenseBoostTimer) {
    defenseBoostTimer = duration;
  }
}

void Character::ApplySlow(float duration) {
  if (duration > slowTimer) {
    slowTimer = duration;
  }
}

void Character::UpdateShield() {
  if (shieldActive) {
    shieldTimer -= GetFrameTime();
    if (shieldTimer <= 0) {
      shieldActive = false;
      shieldTimer = 0;
    }
  }

  if (defenseBoostTimer > 0) {
    defenseBoostTimer -= GetFrameTime();

    if (defenseBoostTimer < 0) {
      defenseBoostTimer = 0;
    }
  }

  if (slowTimer > 0) {
    slowTimer -= GetFrameTime();

    if (slowTimer < 0) {
      slowTimer = 0;
    }
  }
}

bool Character::HasShield() {
  return shieldActive;
}

bool Character::HasDefenseBoost() {
  return defenseBoostTimer > 0;
}

bool Character::IsSlowed() {
  return slowTimer > 0;
}

void Character::RestoreHealth(int amount) {
  hp += amount;

  if (hp > maxHp) {
    hp = maxHp;
  }
}

void Character::RestoreMagic(int amount) {
  RestoreHealth(amount);
}

void Character::DrainMagic(int amount) {
  TakeDamage(amount);
}

void Character::Defeat() {
  hp = 0;
}

void Character::Reset() {
  hp = maxHp;
  magic = maxMagic;
  x = 70;
  y = GetScreenHeight() - 120;

  shieldActive = false;
  shieldTimer = 0.0f;
  defenseBoostTimer = 0.0f;
  slowTimer = 0.0f;
}
