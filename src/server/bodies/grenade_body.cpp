#include "grenade_body.h"
#include "../../common/game_constants.h"

GrenadeBody::GrenadeBody(const BodyBasicData& basic_data, uint8_t dir,
                         const BodyAdvData& adv_data, const GameConfig& game_config,
                         b2World* world) :
    Explodable(basic_data, dir, adv_data, GRENADE_BODY, game_config, world),
    grenade_config(game_config.grenade), fps(game_config.simulation.fps) {}

void GrenadeBody::update() {
  if (check_boundaries()) {
    explode();
  }

  if (started_countdown) {
    if (frames_counted >= grenade_config.seconds_to_detonation * fps) {
      explode();
    } else {
      frames_counted++;
    }
  } else {
    check_grenade_in_movement();
  }
}

Explosion GrenadeBody::intialize_explosion(float pos_x, float pos_y,
                                           float charge_intensity) {
  return Explosion(pos_x, pos_y, grenade_config.intensity, explosion_config);
}

void GrenadeBody::check_grenade_in_movement() {
  b2Vec2 velocity = body->GetLinearVelocity();
  if (velocity.Length() < 0.01f) {
    started_countdown = true;
  }
}

bool GrenadeBody::has_exceeded_width_limit() { return get_pos_x() < 0; }

bool GrenadeBody::has_exceeded_height_limit() { return get_pos_y() < 0; }

void GrenadeBody::start_contact_with_water(b2Fixture self_fixt) { explode(); }

BODY_TYPES GrenadeBody::get_type() { return GRENADE_BODY; }

GrenadeBody::~GrenadeBody() {
  free(reinterpret_cast<UserData*>(body->GetUserData().pointer));
}
