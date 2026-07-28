#pragma once

// 游戏状态（页面）
enum class GameState {
  MENU,       // 主菜单
  CHARACTER,  // 角色选择
  MAP,        // 地图选择
  BATTLE,     // 战斗
  GAMEOVER,   // 游戏结束
  EXIT        // 退出游戏
};