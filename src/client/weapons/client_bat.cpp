#include "client_bat.h"
#include "../../common/game_constants.h"

std::vector<SDL2pp::Texture *> Bat::get_aim_textures(const ResourcePool &pool) {
  return pool.get_texture(WORM_AIMING_BAT);
}

std::vector<SDL2pp::Texture *> Bat::get_attack_textures(const ResourcePool &pool) {
  return pool.get_texture(WORM_ATTACKING_BAT);
}

SDL2pp::Texture *Bat::get_icon_texture(const ResourcePool &pool) {
  return pool.get_texture(BASEBALL_ICON)[0];
}

texture_vals Bat::get_fixed_vals_aim(uint8_t worm_dir, texture_vals vals) {
  int offset_x = worm_dir == RIGHT ? -10 : 0;
  return vals + texture_vals{offset_x, -17, 14, 34};
}

texture_vals Bat::get_fixed_vals_attack(uint8_t worm_dir, texture_vals vals) {
  int offset_x = worm_dir == RIGHT ? -2 : -14;
  return vals + texture_vals{offset_x, -17, 16, 34};
}
