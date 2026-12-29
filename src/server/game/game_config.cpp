#include "game_config.h"

#include <yaml-cpp/yaml.h>

#include <stdexcept>

GameConfig::GameConfig(const std::string& filename) {
  const YAML::Node file = YAML::LoadFile(filename);

  worms.speed = file["worm_speed"].as<float>();
  worms.health = file["worm_health"].as<uint32_t>();

  explosions.radius = file["explosion_radius"].as<float>();
  explosions.blast_power = file["blast_power"].as<float>();
  explosions.launch_power = file["explosion_launch_power"].as<float>();

  explodables.throw_power = file["explodable_throw_power"].as<float>();
  grenade.intensity = file["grenade_intensity"].as<float>();
  grenade.seconds_to_detonation = file["seconds_to_detonation"].as<float>();

  bat.length = file["bat_length"].as<float>();
  bat.launch_power = file["bat_launch_power"].as<float>();
  bat.damage = file["bat_damage"].as<float>();

  simulation.fps = file["fps"].as<float>();
  simulation.worms_per_team = file["worms_per_team"].as<uint32_t>();
  turns.duration = file["turn_duration"].as<float>();
  turns.post_attack_grace_duration = file["post_attack_grace_duration"].as<float>();

  if (simulation.fps <= 0.0f || simulation.worms_per_team == 0 ||
      turns.duration <= 0.0f || turns.post_attack_grace_duration < 0.0f) {
    throw std::runtime_error(
        "fps, turn duration, and worms_per_team must be positive; grace duration cannot "
        "be negative");
  }
  if (worms.health == 0 || worms.speed <= 0.0f || explosions.radius <= 0.0f ||
      explosions.blast_power < 0.0f || explosions.launch_power < 0.0f ||
      explodables.throw_power < 0.0f || grenade.intensity < 0.0f ||
      grenade.seconds_to_detonation < 0.0f || bat.length <= 0.0f ||
      bat.launch_power < 0.0f || bat.damage < 0.0f) {
    throw std::runtime_error("Game configuration contains an invalid gameplay value");
  }
}
