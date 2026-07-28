#ifndef ASSETS_H
#define ASSETS_H

#include "raylib.h"

#include <string>

namespace Assets {

void Load();
void Unload();
void StartBackgroundMusic();
void UpdateBackgroundMusic();
void PlayPlayerMagicSound();
void PlayEnemyMagicSound();
void PlayDeathEaterMagicSound();

Font GetChineseFont();
void DrawTextCN(const char* text, float x, float y, float size, Color color);
void DrawTextCNCentered(const char* text,
                        float centerX,
                        float y,
                        float size,
                        Color color);

Texture2D* GetCharacterTexture(const std::string& name);
Texture2D* GetEnemyTexture(const std::string& name);
Texture2D* GetMapBackground(const std::string& mapName);
Texture2D* GetMenuBackground();
Texture2D* GetDifficultyBackground();
Texture2D* GetCharacterSelectBackground();
Texture2D* GetMapSelectBackground();
Texture2D* GetBludgerTexture();
Texture2D* GetSnitchTexture();
Texture2D* GetFelixFelicisTexture();
Texture2D* GetHedwigTexture();
Texture2D* GetHogwartsStairsTexture();
Texture2D* GetForestObstacleTexture();
Texture2D* GetStaircaseObstacleTexture();

void DrawTextureCover(Texture2D* texture, int width, int height, Color tint);
void DrawTextureInRect(Texture2D* texture, Rectangle dest, Color tint);

std::string CharacterNameCN(const std::string& name);
std::string EnemyNameCN(const std::string& name);
std::string AttackNameCN(const std::string& name);
std::string MapNameCN(const std::string& name);

}  // namespace Assets

#endif
