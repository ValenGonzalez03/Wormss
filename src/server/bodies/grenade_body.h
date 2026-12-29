#ifndef GRENADE_BODY_H
#define GRENADE_BODY_H

#include "explodable.h"

class GrenadeBody : public Explodable {
 private:
  GrenadeConfig grenade_config;
  float fps;
  bool m_contacting = false;
  bool started_countdown = false;
  int frames_counted = 0;

  void check_grenade_in_movement();

 public:
  explicit GrenadeBody(const BodyBasicData& basic_data, uint8_t dir,
                       const BodyAdvData& adv_data, const GameConfig& game_config,
                       b2World* world);

  void update() override;

  Explosion intialize_explosion(float pos_x, float pos_y,
                                float charge_intensity) override;

  bool has_exceeded_width_limit();

  bool has_exceeded_height_limit();

  void start_contact_with_water(b2Fixture self_fixt) override;

  BODY_TYPES get_type() override;

  ~GrenadeBody();

  GrenadeBody(const GrenadeBody&) = delete;
  GrenadeBody& operator=(const GrenadeBody&) = delete;
};

#endif
