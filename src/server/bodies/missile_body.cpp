#include "missile_body.h"
#include "../../common/game_constants.h"

MissileBody::MissileBody(const BodyBasicData& basic_data, uint8_t dir,
                         const BodyAdvData& adv_data, const GameConfig& game_config,
                         b2World* world) :
    Explodable(basic_data, dir, adv_data, MISSILE_BODY, game_config, world) {}

void MissileBody::update() {
  if (check_boundaries()) {
    explode();
  }
}

Explosion MissileBody::intialize_explosion(float pos_x, float pos_y,
                                           float charge_intensity) {
  return Explosion(pos_x, pos_y, charge_intensity, explosion_config);
}

bool MissileBody::has_exceeded_width_limit() { return get_pos_x() < 0; }

bool MissileBody::has_exceeded_height_limit() { return get_pos_y() < 0; }

void MissileBody::start_contact_with_beam(b2Fixture self_fixt) { explode(); }
void MissileBody::start_contact_with_worm(b2Fixture self_fixt) { explode(); }
void MissileBody::start_contact_with_missile(b2Fixture self_fixt) { explode(); }
void MissileBody::start_contact_with_grenade(b2Fixture self_fixt) { explode(); }
void MissileBody::start_contact_with_water(b2Fixture self_fixt) { explode(); }

BODY_TYPES MissileBody::get_type() { return MISSILE_BODY; }

MissileBody::~MissileBody() {
  free(reinterpret_cast<UserData*>(body->GetUserData().pointer));
}
