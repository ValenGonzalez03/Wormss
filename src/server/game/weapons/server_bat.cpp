#include "server_bat.h"
#include "../../bodies/worm_body.h"
#include "../../world/server_world.h"
#include "../../../common/game_constants.h"

void ServerBat::attack(World& world, float charge_intensity, int& proj_id_counter) {
  b2Vec2 worm_pos = b2Vec2(worm->get_pos_x(), worm->get_pos_y());
  UserData* data = worm->get_user_data();
  current_bat_callback = std::make_unique<BaseballBatCallback>(worm_pos, data);

  float aim_angle = worm->get_aiming_angle();
  uint8_t worm_dir = worm->get_direction();
  float bat_end_x = (worm_dir == RIGHT ? 1 : -1) * cosf(aim_angle);
  b2Vec2 bat_end_pos = worm_pos + (BAT_LENGTH * b2Vec2(bat_end_x, sinf(aim_angle)));

  std::cout << "Worm pos: (" << worm_pos.x << ", " << worm_pos.y << ")" << std::endl;
  std::cout << "Bat end pos: (" << bat_end_pos.x << ", " << bat_end_pos.y << ")"
            << std::endl;

  world.ray_cast(current_bat_callback.get(), worm_pos, bat_end_pos);

  apply_attack_to_all_bodies();
}

void ServerBat::apply_attack_to_all_bodies() {
  auto hit_bodies = current_bat_callback->get_hit_bodies();
  for (const auto& hit_info : hit_bodies) {
    Body* body = hit_info.body_affected;
    body->apply_impulse(BAT_POWER * hit_info.hit_direction, hit_info.hit_point);
    body->take_damage(BAT_DAMAGE);
  }
}
