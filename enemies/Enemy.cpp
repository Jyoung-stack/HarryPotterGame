#include "Enemy.h"

#include "../core/Assets.h"
#include "../player/Character.h"

#include "raylib.h"

#include <cmath>
#include "../core/CollisionSystem.h"

Enemy::Enemy(std::string name, int hp, int attack)
    : Entity(800, 300, 38, 38)

{
  this->name = name;

  attackName = "Close Attack";

  this->hp = hp;

  this->maxHp = hp;

  this->attack = attack;

  speed = 2.0f;

  attackRange = 80.0f;

  attackCooldown = 1.0f;

  attackTimer = 0;

  stunTimer = 0;
}

Enemy::~Enemy() {}

void Enemy::Update(Character* player) {
  if (player == nullptr)
    return;

  if (stunTimer > 0) {
    stunTimer -= GetFrameTime();

    if (stunTimer < 0) {
      stunTimer = 0;
    }

    return;
  }

  float dx = player->GetX() - x;

  float dy = player->GetY() - y;

  float distance = sqrt(dx * dx + dy * dy);

  /*
      敌人移动
  */

  if (distance > attackRange) {
    dx /= distance;
    dy /= distance;

    float oldX = x;
    float oldY = y;

    Move(dx * speed, dy * speed);

    if (CollisionSystem::CheckCollision(this, player)) {
      x = oldX;
      y = oldY;
    }
  }

  attackTimer += GetFrameTime();

  if (distance <= attackRange) {
    if (attackTimer >= attackCooldown) {
      Attack(player);

      attackTimer = 0;
    }
  }
}

void Enemy::MoveToward(float targetX, float targetY) {
  if (stunTimer > 0) {
    stunTimer -= GetFrameTime();

    if (stunTimer < 0) {
      stunTimer = 0;
    }

    return;
  }

  float dx = targetX - x;
  float dy = targetY - y;
  float distance = sqrt(dx * dx + dy * dy);

  if (distance < 1.0f) {
    return;
  }

  dx /= distance;
  dy /= distance;

  Move(dx * speed, dy * speed);
}

void Enemy::Attack(Character* player) {
  if (player == nullptr)
    return;

  player->TakeDamage(attack);
}

void Enemy::Draw() {
  Texture2D* texture = Assets::GetEnemyTexture(name);
  Rectangle portrait = {x - 6, y - 20, 48, 56};
  Vector2 center = {x + width / 2, y + 6};

  if (name == "Acromantula") {
    portrait = Rectangle{x - 12, y - 16, 60, 48};
    center = Vector2{x + width / 2, y + 6};
  } else if (name == "Dementor") {
    portrait = Rectangle{x - 6, y - 28, 48, 64};
    center = Vector2{x + width / 2, y + 4};
  }

  if (texture != nullptr && texture->id != 0) {
    DrawEllipse(center.x + 3, center.y + 5, portrait.width / 2,
                portrait.height / 2, Fade(BLACK, 0.30f));
    DrawEllipse(center.x, center.y, portrait.width / 2, portrait.height / 2,
                Fade(WHITE, 0.18f));
    Assets::DrawTextureInRect(texture, portrait, WHITE);
    DrawEllipseLines(center.x, center.y, portrait.width / 2 + 3,
                     portrait.height / 2 + 3, WHITE);

    if (name == "Acromantula") {
      DrawEllipseLines(center.x, center.y, portrait.width / 2 + 7,
                       portrait.height / 2 + 7, PURPLE);
    } else if (name == "Dementor") {
      DrawEllipseLines(center.x, center.y, portrait.width / 2 + 6,
                       portrait.height / 2 + 8, DARKGRAY);
    } else {
      DrawCircleLines(center.x, center.y, 30, RED);
    }
  } else {
    DrawRectangle(x, y, width, height, RED);
  }

  std::string displayName = Assets::EnemyNameCN(name);
  Assets::DrawTextCN(displayName.c_str(), x - 8, y - 48, 16, WHITE);

  Assets::DrawTextCN(TextFormat("生命:%d", hp), x - 2, y + 44, 16, WHITE);

  if (stunTimer > 0) {
    Assets::DrawTextCN("漂浮中", x - 6, y + 62, 15, SKYBLUE);
  }
}

void Enemy::TakeDamage(int damage) {
  hp -= damage;

  if (hp < 0) {
    hp = 0;
  }
}

bool Enemy::IsDead() {
  return hp <= 0;
}

std::string Enemy::GetName() {
  return name;
}

std::string Enemy::GetAttackName() {
  return attackName;
}

int Enemy::GetHP() {
  return hp;
}

int Enemy::GetAttack() {
  return attack;
}

void Enemy::SetAttackCooldown(float cooldown) {
  attackCooldown = cooldown;
}

void Enemy::ApplyStun(float duration) {
  if (duration > stunTimer) {
    stunTimer = duration;
  }
}

bool Enemy::IsStunned() {
  return stunTimer > 0;
}

void Enemy::Reset() {
  hp = maxHp;

  x = 800;
  y = 300;

  attackTimer = 0.0f;
  stunTimer = 0.0f;
}
