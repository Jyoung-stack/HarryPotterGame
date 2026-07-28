#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$ROOT_DIR"

RAYLIB_WEB_DIR="$ROOT_DIR/vendor/raylib-5.5_webassembly"
BUILD_DIR="$ROOT_DIR/web-build"
EM_CACHE="${EM_CACHE:-/private/tmp/em-cache}"
export EM_CACHE

mkdir -p "$BUILD_DIR"
mkdir -p "$EM_CACHE"
mkdir -p "$BUILD_DIR/assets/audio"
cp assets/audio/background_music.m4a "$BUILD_DIR/assets/audio/background_music.m4a"

SOURCES=()
while IFS= read -r source; do
  SOURCES+=("$source")
done < <(find . \
  -path "./vendor" -prune -o \
  -path "./web-build" -prune -o \
  -path "./tools" -prune -o \
  -name "*.cpp" -print | sort)

em++ -std=c++17 "${SOURCES[@]}" \
  -I"$RAYLIB_WEB_DIR/include" \
  -L"$RAYLIB_WEB_DIR/lib" \
  -lraylib \
  -DPLATFORM_WEB \
  -s USE_GLFW=3 \
  -s ALLOW_MEMORY_GROWTH=1 \
  -s STACK_SIZE=1048576 \
  -s EXPORTED_RUNTIME_METHODS=HEAPF32 \
  --shell-file web_shell.html \
  --preload-file assets/fonts/chinese.ttf@assets/fonts/chinese.ttf \
  --preload-file assets/audio/player_magic.wav@assets/audio/player_magic.wav \
  --preload-file assets/audio/enemy_magic.wav@assets/audio/enemy_magic.wav \
  --preload-file assets/audio/death_eater_magic.wav@assets/audio/death_eater_magic.wav \
  --preload-file assets/images/harry_icon.png@assets/images/harry_icon.png \
  --preload-file assets/images/hermione_icon.png@assets/images/hermione_icon.png \
  --preload-file assets/images/ron_icon.png@assets/images/ron_icon.png \
  --preload-file assets/images/filch_icon.png@assets/images/filch_icon.png \
  --preload-file assets/images/acromantula_icon.png@assets/images/acromantula_icon.png \
  --preload-file assets/images/dementor_icon.png@assets/images/dementor_icon.png \
  --preload-file assets/images/death_eater_icon.png@assets/images/death_eater_icon.png \
  --preload-file assets/images/hogwarts_bg.jpg@assets/images/hogwarts_bg.jpg \
  --preload-file assets/images/forest_bg.jpg@assets/images/forest_bg.jpg \
  --preload-file assets/images/quidditch_bg.jpg@assets/images/quidditch_bg.jpg \
  --preload-file assets/images/menu_bg.jpg@assets/images/menu_bg.jpg \
  --preload-file assets/images/difficulty_bg.jpg@assets/images/difficulty_bg.jpg \
  --preload-file assets/images/character_select_bg.jpg@assets/images/character_select_bg.jpg \
  --preload-file assets/images/map_select_bg.jpg@assets/images/map_select_bg.jpg \
  --preload-file assets/images/bludger_icon.png@assets/images/bludger_icon.png \
  --preload-file assets/images/snitch.jpg@assets/images/snitch.jpg \
  --preload-file assets/images/felix_felicis.png@assets/images/felix_felicis.png \
  --preload-file assets/images/hedwig_icon.png@assets/images/hedwig_icon.png \
  --preload-file assets/images/hogwarts_stairs_tile.jpg@assets/images/hogwarts_stairs_tile.jpg \
  --preload-file assets/images/forest_obstacle_icon.png@assets/images/forest_obstacle_icon.png \
  --preload-file assets/images/staircase_obstacle_icon.png@assets/images/staircase_obstacle_icon.png \
  -o "$BUILD_DIR/index.html"

echo "Web build created at: $BUILD_DIR/index.html"
