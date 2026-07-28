#include "raylib.h"

#include <cstdint>
#include <cstdio>

void AmplifyWave(Wave* wave, float gain) {
  if (wave == nullptr || wave->data == nullptr || wave->sampleSize != 16) {
    return;
  }

  int sampleCount = static_cast<int>(wave->frameCount * wave->channels);
  int16_t* samples = static_cast<int16_t*>(wave->data);

  for (int i = 0; i < sampleCount; ++i) {
    int value = static_cast<int>(samples[i] * gain);

    if (value > 32767) {
      value = 32767;
    } else if (value < -32768) {
      value = -32768;
    }

    samples[i] = static_cast<int16_t>(value);
  }
}

bool ExportOneSecondPreview(const char* input, const char* output) {
  Wave wave = LoadWave(input);

  if (!IsWaveValid(wave)) {
    std::printf("failed to load %s\n", input);
    return false;
  }

  unsigned int finalFrame = wave.sampleRate;

  if (wave.frameCount < finalFrame) {
    finalFrame = wave.frameCount;
  }

  WaveCrop(&wave, 0, static_cast<int>(finalFrame));
  WaveFormat(&wave, 44100, 16, 2);
  AmplifyWave(&wave, 7.0f);
  bool ok = ExportWave(wave, output);
  UnloadWave(wave);
  return ok;
}

int main() {
  bool ok = true;
  ok = ExportOneSecondPreview("assets/audio/player_magic.mp3",
                              "assets/audio/player_magic_preview.wav") && ok;
  ok = ExportOneSecondPreview("assets/audio/enemy_magic.mp3",
                              "assets/audio/enemy_magic_preview.wav") && ok;
  ok = ExportOneSecondPreview("assets/audio/death_eater_magic.mp3",
                              "assets/audio/death_eater_magic_preview.wav") && ok;
  return ok ? 0 : 1;
}
