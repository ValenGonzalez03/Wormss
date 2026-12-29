#ifndef GAME_CONFIG_H_
#define GAME_CONFIG_H_

#include <cstdint>
#include <string>

struct WormConfig {
  float speed = 1.0f;
  uint32_t health = 100;
};

struct SimulationConfig {
  float fps = 60.0f;
  uint32_t worms_per_team = 1;
};

struct TurnConfig {
  float duration = 30.0f;
  float post_attack_grace_duration = 3.0f;
};

struct ExplosionConfig {
  float radius = 3.0f;
  float blast_power = 20.0f;
  float launch_power = 20.0f;
};

struct ExplodableConfig {
  float throw_power = 20.0f;
};

struct GrenadeConfig {
  float intensity = 0.5f;
  float seconds_to_detonation = 5.0f;
};

struct BatConfig {
  float length = 3.0f;
  float launch_power = 10.0f;
  float damage = 30.0f;
};

struct GameConfig {
  WormConfig worms;
  SimulationConfig simulation;
  TurnConfig turns;
  ExplosionConfig explosions;
  ExplodableConfig explodables;
  GrenadeConfig grenade;
  BatConfig bat;

  GameConfig() = default;
  explicit GameConfig(const std::string& filename);
};

#endif
