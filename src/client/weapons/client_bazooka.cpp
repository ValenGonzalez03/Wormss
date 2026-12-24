#include "client_bazooka.h"
#include "../../common/game_constants.h"


std::vector<SDL2pp::Texture *> Bazooka::get_aim_textures(const ResourcePool &pool) {
  return pool.get_texture(WORM_AIMING_BAZ);
}

std::vector<SDL2pp::Texture *> Bazooka::get_attack_textures(const ResourcePool &pool) {
  return pool.get_texture(WORM_AIMING_BAZ);
}

SDL2pp::Texture *Bazooka::get_icon_texture(const ResourcePool &pool) {
  return pool.get_texture(BAZOOKA_ICON)[0];
}

texture_vals Bazooka::get_fixed_vals_aim(uint8_t worm_dir, texture_vals vals) {
  return vals + texture_vals{-4, -2, 8, 2};
}

texture_vals Bazooka::get_fixed_vals_attack(uint8_t worm_dir, texture_vals vals) {
  return vals + texture_vals{-4, -2, 8, 2};
}
