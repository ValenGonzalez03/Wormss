#ifndef SERVER_BAT_H
#define SERVER_BAT_H

#include "server_weapon.h"
#include "../../world/baseball_bat_callback.h"
#include "../game_config.h"
#include <memory>

class ServerBat : public ServerWeapon {
 private:
  BatConfig config;
  std::unique_ptr<BaseballBatCallback> current_bat_callback =
      std::make_unique<BaseballBatCallback>(b2Vec2(0, 0), nullptr);

 public:
  explicit ServerBat(WormBody* worm, BatConfig config) :
      ServerWeapon(worm, BAT), config(config) {}
  void attack(World& world, float charge_intensity, int& proj_id_counter) override;
  void apply_attack_to_all_bodies();
};

#endif
