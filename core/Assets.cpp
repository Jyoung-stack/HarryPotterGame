#include "Assets.h"

#ifndef __EMSCRIPTEN__
#include <sys/wait.h>
#include <unistd.h>
#include <signal.h>
#endif

#include <algorithm>
#include <string>
#include <vector>

namespace {

Texture2D harry = {};
Texture2D hermione = {};
Texture2D ron = {};
Texture2D filch = {};
Texture2D acromantula = {};
Texture2D dementor = {};
Texture2D deathEater = {};
Texture2D hogwartsBg = {};
Texture2D forestBg = {};
Texture2D quidditchBg = {};
Texture2D menuBg = {};
Texture2D difficultyBg = {};
Texture2D characterSelectBg = {};
Texture2D mapSelectBg = {};
Texture2D bludger = {};
Texture2D snitch = {};
Texture2D felixFelicis = {};
Texture2D hedwig = {};
Texture2D hogwartsStairs = {};
Texture2D forestObstacle = {};
Texture2D staircaseObstacle = {};
Sound playerMagicSound = {};
Sound enemyMagicSound = {};
Sound deathEaterMagicSound = {};
Font chineseFont = {};
bool loaded = false;
bool backgroundMusicLoaded = false;
bool backgroundMusicStarted = false;
#ifndef __EMSCRIPTEN__
pid_t backgroundMusicPid = -1;
#endif
std::string backgroundMusicPath;
float backgroundMusicVolume = 1.0f;

bool IsReady(Texture2D texture) {
  return texture.id != 0;
}

void LoadTextureInto(Texture2D& texture, const char* path) {
  texture = LoadTexture(path);

  if (IsReady(texture)) {
    SetTextureFilter(texture, TEXTURE_FILTER_BILINEAR);
  }
}

void UnloadTextureIfReady(Texture2D& texture) {
  if (IsReady(texture)) {
    UnloadTexture(texture);
    texture = {};
  }
}

bool IsSoundReady(Sound sound) {
  return sound.stream.buffer != nullptr;
}

void LoadSoundInto(Sound& sound, const char* path, float volume) {
  if (!FileExists(path)) {
    return;
  }

  sound = LoadSound(path);

  if (IsSoundReady(sound)) {
    SetSoundVolume(sound, volume);
  }
}

void UnloadSoundIfReady(Sound& sound) {
  if (IsSoundReady(sound)) {
    UnloadSound(sound);
    sound = {};
  }
}

std::vector<int> BuildFontCodepoints() {
  const char* text =
      " !\"#$%&'()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ"
      "[\\]^_`abcdefghijklmnopqrstuvwxyz{|}~"
      "·：！。，、/（）；"
      "哈利波特赫敏格兰杰罗恩韦斯莱费尔奇八眼巨蛛摄魂怪食死徒"
      "霍格沃茨城堡禁林魁地奇球场选择你的巫师选择战斗地图按回车确认"
      "上下左右切换角色地图特色技能生命魔法攻击敌人主线威胁"
      "呼神护卫对摄魂怪造成更高伤害漂浮咒控制敌人霹雳爆炸高爆发"
      "移动楼梯猫咪攻击植物障碍蛛丝减速游走球金色飞贼防御强化回魔"
      "生命魔法敌人血量敌人攻击移动普通缴械咒火焰咒盔甲护身专属技能"
      "冷却防御强化中被蛛丝减速食死徒黑魔法会出现在每张地图"
      "胜利失败再次战斗返回菜单障碍命中继续移动黑魔法已躲开"
      "阿瓦达索命钻心剜骨魂魄出窍魔法被抽取撞到抓到提升施放不足"
      "额外有效适合快速击败强敌控制节奏短暂左右切换确认按开始"
      "通用不同每张出现你赢了再战一次无法猫咪蜘蛛黑雾普通"
      "能让专属使用说明巫师战斗地图进入躲避击败高架火车夜晚手绘"
      "冒险和并当前选择所选人物所选地图可"
      "难度一级二级三级特色敌人障碍挑战食死徒降临"
      "对应基础命中两次失败熟悉操作需要躲避三次机会剩余只"
      "简单标准困难适合新手加入地图障碍黑魔法来袭"
      "咒语冷却中施法间隔就玩家状态敌人状态力"
      "海德薇汇合目标抵达右上角关卡"
      "空隙坠落重新开始追踪擦身而过继续追击沿楼梯追上来了"
      "踩稳掉进会重开"
      "靠近毒液腐蚀喷射命中毒池当前状态已就绪注意"
      "贴近海德薇即胜无障碍黑魔法未启用蛛丝毒液减速专属冷却施法间隔"
      "你赢了靠近海德薇关卡胜利胜利宣告成功"
      "与亡从位创删受否屏帧幕建弹戏时是束查检毁测消添点盾碰离第经结置耗获行计距退都释销除面页"
      "喵爪扑洛丽夫恢复捉捕网全完接最终部值则后存小尽式或扣方没源繁规频也习先冲变向处据根理练脚阱陷细个于剂够少局得收灵瓶福至还随集？"
      "新手普通玩家类型逐页引导第一次试玩直接实战显示说明步下一页当前克制打乱节奏才键机"
      "久以但停危四围散断暗果正清看绕范驱"
      "么什优侧做像别刻区域巧归怎找星样横活流留立给绿起零";

  int count = 0;
  int* loadedCodepoints = LoadCodepoints(text, &count);
  std::vector<int> codepoints;

  for (int i = 0; i < count; ++i) {
    codepoints.push_back(loadedCodepoints[i]);
  }

  UnloadCodepoints(loadedCodepoints);

  std::sort(codepoints.begin(), codepoints.end());
  codepoints.erase(std::unique(codepoints.begin(), codepoints.end()),
                   codepoints.end());

  return codepoints;
}

}  // namespace

namespace Assets {

void Load() {
  if (loaded) {
    return;
  }

  std::vector<int> codepoints = BuildFontCodepoints();
  chineseFont = LoadFontEx("assets/fonts/chinese.ttf",
                           42,
                           codepoints.data(),
                           static_cast<int>(codepoints.size()));

  if (chineseFont.texture.id != 0) {
    SetTextureFilter(chineseFont.texture, TEXTURE_FILTER_BILINEAR);
  }

  LoadTextureInto(harry, "assets/images/harry_icon.png");
  LoadTextureInto(hermione, "assets/images/hermione_icon.png");
  LoadTextureInto(ron, "assets/images/ron_icon.png");
  LoadTextureInto(filch, "assets/images/filch_icon.png");
  LoadTextureInto(acromantula, "assets/images/acromantula_icon.png");
  LoadTextureInto(dementor, "assets/images/dementor_icon.png");
  LoadTextureInto(deathEater, "assets/images/death_eater_icon.png");
  LoadTextureInto(hogwartsBg, "assets/images/hogwarts_bg.jpg");
  LoadTextureInto(forestBg, "assets/images/forest_bg.jpg");
  LoadTextureInto(quidditchBg, "assets/images/quidditch_bg.jpg");
  LoadTextureInto(menuBg, "assets/images/menu_bg.jpg");
  LoadTextureInto(difficultyBg, "assets/images/difficulty_bg.jpg");
  LoadTextureInto(characterSelectBg, "assets/images/character_select_bg.jpg");
  LoadTextureInto(mapSelectBg, "assets/images/map_select_bg.jpg");
  LoadTextureInto(bludger, "assets/images/bludger_icon.png");
  LoadTextureInto(snitch, "assets/images/snitch.jpg");
  LoadTextureInto(felixFelicis, "assets/images/felix_felicis.png");
  LoadTextureInto(hedwig, "assets/images/hedwig_icon.png");
  LoadTextureInto(hogwartsStairs, "assets/images/hogwarts_stairs_tile.jpg");
  LoadTextureInto(forestObstacle, "assets/images/forest_obstacle_icon.png");
  LoadTextureInto(staircaseObstacle, "assets/images/staircase_obstacle_icon.png");
  LoadSoundInto(playerMagicSound, "assets/audio/player_magic.wav", 1.0f);
  LoadSoundInto(enemyMagicSound, "assets/audio/enemy_magic.wav", 1.0f);
  LoadSoundInto(deathEaterMagicSound,
                "assets/audio/death_eater_magic.wav",
                1.0f);

  if (FileExists("assets/audio/background_music.m4a")) {
    backgroundMusicPath = "assets/audio/background_music.m4a";
    backgroundMusicLoaded = true;
  }

  loaded = true;
}

void Unload() {
  UnloadTextureIfReady(harry);
  UnloadTextureIfReady(hermione);
  UnloadTextureIfReady(ron);
  UnloadTextureIfReady(filch);
  UnloadTextureIfReady(acromantula);
  UnloadTextureIfReady(dementor);
  UnloadTextureIfReady(deathEater);
  UnloadTextureIfReady(hogwartsBg);
  UnloadTextureIfReady(forestBg);
  UnloadTextureIfReady(quidditchBg);
  UnloadTextureIfReady(menuBg);
  UnloadTextureIfReady(difficultyBg);
  UnloadTextureIfReady(characterSelectBg);
  UnloadTextureIfReady(mapSelectBg);
  UnloadTextureIfReady(bludger);
  UnloadTextureIfReady(snitch);
  UnloadTextureIfReady(felixFelicis);
  UnloadTextureIfReady(hedwig);
  UnloadTextureIfReady(hogwartsStairs);
  UnloadTextureIfReady(forestObstacle);
  UnloadTextureIfReady(staircaseObstacle);
  UnloadSoundIfReady(playerMagicSound);
  UnloadSoundIfReady(enemyMagicSound);
  UnloadSoundIfReady(deathEaterMagicSound);

#ifndef __EMSCRIPTEN__
  if (backgroundMusicPid > 0) {
    kill(backgroundMusicPid, SIGTERM);
    waitpid(backgroundMusicPid, nullptr, 0);
    backgroundMusicPid = -1;
  }
#endif

  backgroundMusicPath.clear();
  backgroundMusicLoaded = false;
  backgroundMusicStarted = false;

  if (chineseFont.texture.id != 0) {
    UnloadFont(chineseFont);
    chineseFont = {};
  }

  loaded = false;
}

void StartBackgroundMusic() {
#ifdef __EMSCRIPTEN__
  backgroundMusicStarted = backgroundMusicLoaded;
  return;
#else
  if (!backgroundMusicLoaded || backgroundMusicStarted) {
    return;
  }

  pid_t pid = fork();

  if (pid < 0) {
    return;
  }

  if (pid == 0) {
    std::string volume = std::to_string(backgroundMusicVolume);
    execl("/usr/bin/afplay",
          "afplay",
          "-v",
          volume.c_str(),
          backgroundMusicPath.c_str(),
          static_cast<char*>(nullptr));
    _exit(1);
  }

  backgroundMusicPid = pid;
  backgroundMusicStarted = true;
#endif
}

void UpdateBackgroundMusic() {
#ifdef __EMSCRIPTEN__
  return;
#else
  if (!backgroundMusicLoaded) {
    return;
  }

  if (backgroundMusicPid <= 0) {
    backgroundMusicStarted = false;
    StartBackgroundMusic();
    return;
  }

  int status = 0;
  pid_t result = waitpid(backgroundMusicPid, &status, WNOHANG);

  if (result == 0) {
    return;
  }

  if (result == backgroundMusicPid) {
    backgroundMusicPid = -1;
    backgroundMusicStarted = false;
    StartBackgroundMusic();
  }
#endif
}

void PlayPlayerMagicSound() {
  if (IsSoundReady(playerMagicSound)) {
    PlaySound(playerMagicSound);
  }
}

void PlayEnemyMagicSound() {
  if (IsSoundReady(enemyMagicSound)) {
    PlaySound(enemyMagicSound);
  }
}

void PlayDeathEaterMagicSound() {
  if (IsSoundReady(deathEaterMagicSound)) {
    PlaySound(deathEaterMagicSound);
  }
}

Font GetChineseFont() {
  return chineseFont;
}

void DrawTextCN(const char* text, float x, float y, float size, Color color) {
  if (chineseFont.texture.id != 0) {
    DrawTextEx(chineseFont, text, Vector2{x, y}, size, 1.5f, color);
    return;
  }

  DrawText(text, static_cast<int>(x), static_cast<int>(y),
           static_cast<int>(size), color);
}

void DrawTextCNCentered(const char* text,
                        float centerX,
                        float y,
                        float size,
                        Color color) {
  if (chineseFont.texture.id == 0) {
    float textWidth = MeasureText(text, static_cast<int>(size));
    DrawTextCN(text, centerX - textWidth / 2, y, size, color);
    return;
  }

  Vector2 textSize = MeasureTextEx(chineseFont, text, size, 1.5f);
  DrawTextCN(text, centerX - textSize.x / 2, y, size, color);
}

Texture2D* GetCharacterTexture(const std::string& name) {
  if (name == "Harry Potter") {
    return &harry;
  }

  if (name == "Hermione Granger") {
    return &hermione;
  }

  if (name == "Ron Weasley") {
    return &ron;
  }

  return nullptr;
}

Texture2D* GetEnemyTexture(const std::string& name) {
  if (name == "Argus Filch") {
    return &filch;
  }

  if (name == "Acromantula") {
    return &acromantula;
  }

  if (name == "Dementor") {
    return &dementor;
  }

  if (name == "Death Eater") {
    return &deathEater;
  }

  return nullptr;
}

Texture2D* GetMapBackground(const std::string& mapName) {
  if (mapName == "Hogwarts Castle") {
    return &hogwartsBg;
  }

  if (mapName == "Forbidden Forest") {
    return &forestBg;
  }

  if (mapName == "Quidditch Pitch") {
    return &quidditchBg;
  }

  return nullptr;
}

Texture2D* GetMenuBackground() {
  return &menuBg;
}

Texture2D* GetDifficultyBackground() {
  return &difficultyBg;
}

Texture2D* GetCharacterSelectBackground() {
  return &characterSelectBg;
}

Texture2D* GetMapSelectBackground() {
  return &mapSelectBg;
}

Texture2D* GetBludgerTexture() {
  return &bludger;
}

Texture2D* GetSnitchTexture() {
  return &snitch;
}

Texture2D* GetFelixFelicisTexture() {
  return &felixFelicis;
}

Texture2D* GetHedwigTexture() {
  return &hedwig;
}

Texture2D* GetHogwartsStairsTexture() {
  return &hogwartsStairs;
}

Texture2D* GetForestObstacleTexture() {
  return &forestObstacle;
}

Texture2D* GetStaircaseObstacleTexture() {
  return &staircaseObstacle;
}

void DrawTextureCover(Texture2D* texture, int width, int height, Color tint) {
  if (texture == nullptr || !IsReady(*texture)) {
    return;
  }

  float scaleX = static_cast<float>(width) / texture->width;
  float scaleY = static_cast<float>(height) / texture->height;
  float scale = (scaleX > scaleY) ? scaleX : scaleY;
  float drawWidth = texture->width * scale;
  float drawHeight = texture->height * scale;

  Rectangle source = {0, 0, static_cast<float>(texture->width),
                      static_cast<float>(texture->height)};
  Rectangle dest = {(width - drawWidth) / 2,
                    (height - drawHeight) / 2,
                    drawWidth,
                    drawHeight};

  DrawTexturePro(*texture, source, dest, Vector2{0, 0}, 0, tint);
}

void DrawTextureInRect(Texture2D* texture, Rectangle dest, Color tint) {
  if (texture == nullptr || !IsReady(*texture)) {
    return;
  }

  Rectangle source = {0, 0, static_cast<float>(texture->width),
                      static_cast<float>(texture->height)};
  DrawTexturePro(*texture, source, dest, Vector2{0, 0}, 0, tint);
}

std::string CharacterNameCN(const std::string& name) {
  if (name == "Harry Potter") {
    return "哈利·波特";
  }

  if (name == "Hermione Granger") {
    return "赫敏·格兰杰";
  }

  if (name == "Ron Weasley") {
    return "罗恩·韦斯莱";
  }

  return name;
}

std::string EnemyNameCN(const std::string& name) {
  if (name == "Argus Filch") {
    return "费尔奇";
  }

  if (name == "Acromantula") {
    return "八眼巨蛛";
  }

  if (name == "Dementor") {
    return "摄魂怪";
  }

  if (name == "Death Eater") {
    return "食死徒";
  }

  return name;
}

std::string AttackNameCN(const std::string& name) {
  if (name == "Cat Attack") {
    return "猫咪攻击";
  }

  if (name == "Web Attack") {
    return "蛛丝攻击";
  }

  if (name == "Venom Web Attack") {
    return "蛛丝毒液攻击";
  }

  if (name == "Black Fog Attack") {
    return "黑雾攻击";
  }

  if (name == "Dark Curse") {
    return "黑魔法";
  }

  return name;
}

std::string MapNameCN(const std::string& name) {
  if (name == "Hogwarts Castle") {
    return "霍格沃茨城堡";
  }

  if (name == "Forbidden Forest") {
    return "禁林";
  }

  if (name == "Quidditch Pitch") {
    return "魁地奇球场";
  }

  return name;
}

}  // namespace Assets
