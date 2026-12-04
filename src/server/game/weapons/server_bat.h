#ifndef SERVER_BAT_H
#define SERVER_BAT_H

#include "server_weapon.h"
#include "../../world/baseball_bat_callback.h"
#include <memory>

#define BAT_LENGTH 3
#define BAT_POWER 10
#define BAT_DAMAGE 30

class ServerBat : public ServerWeapon {
 private:
  std::unique_ptr<BaseballBatCallback> current_bat_callback =
      std::make_unique<BaseballBatCallback>(b2Vec2(0, 0), nullptr);

 public:
  explicit ServerBat(WormBody* worm) : ServerWeapon(worm, BAT) {}
  void attack(World& world, float charge_intensity, int& proj_id_counter) override;
  void apply_attack_to_all_bodies();
};

#endif
