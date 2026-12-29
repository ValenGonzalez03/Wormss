// Fuente: https://www.iforce2d.net/b2dtut/explosions

#include "../../common/game_constants.h"
#include "server_explosion.h"
#include "../bodies/body.h"
#include "explosion_callback.h"
#include "../world/server_world.h"


Explosion::Explosion(float pos_x, float pos_y, float charge_intensity,
                     ExplosionConfig config) :
    pos_x(pos_x), pos_y(pos_y), charge_intensity(charge_intensity), config(config),
    fraction_rays(NUM_RAYS, 1) {}

void Explosion::update() { time_since_explosion_started += 1.0f; }

bool Explosion::has_ended() { return time_since_explosion_started >= 3 * 60.0f; }

void Explosion::update_ray_fraction(int ray_number, float new_fraction) {
  fraction_rays[ray_number] = new_fraction;
}

void Explosion::try_add_affected_body(Body* body) {
  if ((affected_bodies.find(body) == affected_bodies.end()) &&
      (body->is_affected_by_explosions())) {
    affected_bodies[body] = BodyExplosionInfo{b2Vec2(0, 0), b2Vec2(0, 0), 0};
  }
}

void Explosion::apply_explosion(World* world) {
  for (int i = 0; i < NUM_RAYS; i++) {
    float angle_rad = (i / static_cast<float>(NUM_RAYS)) * 2.0f * b2_pi;
    b2Vec2 center(pos_x, pos_y);
    b2Vec2 ray_dir(config.radius * sinf(angle_rad), config.radius * cosf(angle_rad));
    b2Vec2 ray_end = center + ray_dir;

    ExplosionCallback callback(i, *this);
    world->ray_cast(&callback, center, ray_end);

    update_ray_fraction(i, callback.get_ray_fraction());
    callback.evaluate_contact_for_bodies();
  }
  apply_impulse_to_bodies();
}

void Explosion::apply_impulse_to_bodies() {
  for (auto& [body_ptr, info] : affected_bodies) {
    BodyExplosionInfo expl_info = body_ptr->get_explosion_info();
    apply_explosion_impulse(body_ptr, expl_info, charge_intensity);
    apply_explosion_damage(body_ptr, 1 - expl_info.fraction_force);
  }
}

void Explosion::apply_explosion_impulse(Body* body, BodyExplosionInfo explosion_info,
                                        float charge_intensity) {
  float explotion_intensity = 1 - explosion_info.fraction_force;
  float impulse_mag = charge_intensity * explotion_intensity * config.launch_power;
  body->apply_impulse(impulse_mag * explosion_info.impulse_dir,
                      explosion_info.apply_point);
}

void Explosion::apply_explosion_damage(Body* body, float explotion_intensity) {
  int damage = static_cast<int>(config.blast_power * explotion_intensity);
  body->take_damage(damage);
}

b2Vec2 Explosion::get_center() { return b2Vec2(pos_x, pos_y); }

float Explosion::get_radius() { return config.radius; }

std::vector<float> Explosion::get_fraction_rays() { return fraction_rays; }
