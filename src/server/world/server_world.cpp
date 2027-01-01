#include "server_world.h"
#include "../bodies/beam_body.h"
#include "../bodies/body.h"
#include "../bodies/explodable.h"
#include "../bodies/grenade_body.h"
#include "../bodies/missile_body.h"
#include "../bodies/water_body.h"
#include "../bodies/worm_body.h"
#include "../game/game_config.h"
#include "explosion_callback.h"

#include <algorithm>
#include <chrono>
#include <stdexcept>
#include <string>
#include <thread>

// Tiempo en segundos entre la resolución de daño de cada gusano al final del turno
#define DAMAGE_RESOLUTION_INTERVAL 0.2f

enum BODY_CATEGORIES {
  WORM_CATEGORY = 0x0001,
  BEAM_CATEGORY = 0x0002,
  MISSILE_CATEGORY = 0x0004,
  GRENADE_CATEGORY = 0x0008,
  WATER_CATEGORY = 0x0010
};

World::World(const World& other) :
    game_config(other.game_config),
    world(std::make_shared<b2World>(b2Vec2(0.0f, -10.0f))), worms(other.worms),
    name(other.name), background(other.background),
    contact_listener(other.contact_listener) {
  world->SetContactListener(&contact_listener);
  for (const auto& beam : other.beams) {
    create_beam(beam->get_pos_x(), beam->get_pos_y(), beam->get_angle(),
                beam->get_width());
  }
  for (const auto& spawn_point : other.spawn_points) {
    add_spawn_point(spawn_point[0], spawn_point[1]);
  }
}

World::World(const World& other, const GameConfig& config) : World(other) {
  game_config = config;
}

World& World::operator=(const World& other) {
  if (this == &other) {
    return *this;
  }

  this->name = other.name;
  this->background = other.background;
  this->contact_listener = other.contact_listener;
  this->game_config = other.game_config;
  this->water = nullptr;
  world->SetContactListener(&contact_listener);
  this->world = std::make_shared<b2World>(b2Vec2(0.0f, -10.0f));

  for (const auto& beam : other.beams) {
    this->create_beam(beam->get_pos_x(), beam->get_pos_y(), beam->get_angle(),
                      beam->get_width());
  }
  for (const auto& spawn_point : other.spawn_points) {
    this->add_spawn_point(spawn_point[0], spawn_point[1]);
  }

  return *this;
}

World::World() : world(std::make_shared<b2World>(b2Vec2(0.0f, -10.0f))) {
  world->SetContactListener(&contact_listener);
}

BeamBody* World::create_beam(float pos_x, float pos_y, float angle, float length) {
  BodyBasicData basic_data{0, pos_x, pos_y, angle, length, BEAM_HEIGHT};
  BodyAdvData adv_data{
      1.0f, 0.5f, BEAM_CATEGORY,
      BEAM_CATEGORY | WORM_CATEGORY | MISSILE_CATEGORY | GRENADE_CATEGORY};
  BeamBody* beam = new BeamBody(basic_data, adv_data, world.get());

  beams.push_back(beam);
  // beam->print_beam();
  return beam;
}

WormBody* World::create_worm(const uint8_t worm_id, const uint8_t player_id,
                             float spawn_x, float spawn_y) {
  BodyBasicData basic_data{worm_id, spawn_x, spawn_y, 0.0f, WORM_WIDTH, WORM_HEIGHT};
  BodyAdvData adv_data{
      1.0f, 0.2f, WORM_CATEGORY,
      BEAM_CATEGORY | MISSILE_CATEGORY | GRENADE_CATEGORY | WATER_CATEGORY};
  WormBody* worm =
      new WormBody(basic_data, adv_data, player_id, game_config, world.get());

  worms.push_back(worm);
  return worm;
}

MissileBody* World::create_missile(uint8_t id, float pos_x, float pos_y, float angle,
                                   uint8_t direction, float charge_intensity) {
  BodyBasicData basic_data{id, pos_x, pos_y, angle, MISSILE_WIDTH, MISSILE_HEIGHT};
  BodyAdvData adv_data{
      1.0f, 0.3f, MISSILE_CATEGORY,
      BEAM_CATEGORY | WORM_CATEGORY | MISSILE_CATEGORY | GRENADE_CATEGORY};
  MissileBody* missile =
      new MissileBody(basic_data, direction, adv_data, game_config, world.get());

  missile->apply_initial_impulse(charge_intensity, angle);
  explodables.push_back(missile);
  // std::cout << "Angle: " << angle << "  Direction: " << (int)direction << "  Initial force: " << initial_force << std::endl;
  return missile;
}

GrenadeBody* World::create_grenade(uint8_t id, float pos_x, float pos_y, float angle,
                                   uint8_t direction, float charge_intensity) {
  BodyBasicData basic_data{id, pos_x, pos_y, angle, GRENADE_WIDTH, GRENADE_HEIGHT};
  BodyAdvData adv_data{1.0f, 0.3f, GRENADE_CATEGORY,
                       BEAM_CATEGORY | MISSILE_CATEGORY | GRENADE_CATEGORY};
  GrenadeBody* grenade =
      new GrenadeBody(basic_data, direction, adv_data, game_config, world.get());
  grenade->apply_initial_impulse(charge_intensity, angle);
  explodables.push_back(grenade);
  return grenade;
}

void World::create_water() {
  BodyBasicData basic_data{0,    WATER_CENTER_X, WATER_CENTER_Y,
                           0.0f, WATER_WIDTH,    WATER_HEIGHT};
  BodyAdvData adv_data{1.0f, 0.0f, WATER_CATEGORY,
                       WORM_CATEGORY | MISSILE_CATEGORY | GRENADE_CATEGORY};
  water = new WaterBody(basic_data, adv_data, world.get());
}

WormBody* World::get_worm(const uint8_t& worm_id) {
  auto it = std::find_if(worms.begin(), worms.end(),
                         [worm_id](WormBody* worm) { return worm->get_id() == worm_id; });

  if (it != worms.end()) {
    return *it;
  }
  throw std::runtime_error("Worm with id " + std::to_string(worm_id) +
                           " not found in the world.");
}

void World::update_worms(float dt) {
  for (WormBody* worm : worms) {
    if (!worm->is_dead()) {
      worm->update(dt);
    }
  }
}

void World::update_explodables() {
  for (std::list<Explodable*>::iterator it = explodables.begin();
       it != explodables.end();) {
    auto explodable = *it;
    if (explodable->has_exploded()) {
      Explosion explosion = explodable->create_explosion(
          this, explodable->get_pos_x(), explodable->get_pos_y(),
          explodable->get_charge_intensity());
      explosions.push_back(explosion);

      destroy_body(explodable);
      it = explodables.erase(it);
    } else {
      explodable->update();
      ++it;
    }
  }
}

void World::update_explosions() {
  for (std::list<Explosion>::iterator it = explosions.begin(); it != explosions.end();) {
    if ((it)->has_ended()) {
      it = explosions.erase(it);
    } else {
      (it)->update();
      ++it;
    }
  }
}

bool World::are_all_bodies_at_rest() const {
  if (!explodables.empty())
    return false;
  if (!explosions.empty())
    return false;

  // Los gusanos sumergidos o muertos se ignoran: ya no interactúan con la física activa.
  bool any_awake = std::any_of(worms.begin(), worms.end(), [](const WormBody* worm) {
    return (!worm->is_dead() && !worm->is_submerged() && worm->is_awake());
  });
  if (any_awake)
    return false;

  return true;
}

void World::apply_pending_damage_to_worms() {
  for (auto worm : worms) {
    if (worm->has_pending_damage()) {
      std::this_thread::sleep_for(
          std::chrono::duration<float>(DAMAGE_RESOLUTION_INTERVAL));
      worm->apply_pending_damage();
    }
  }
}

void World::step(float timeStep, int32 velocityIterations, int32 positionIterations) {
  world->Step(timeStep, velocityIterations, positionIterations);
}

void World::ray_cast(b2RayCastCallback* callback, const b2Vec2& point1,
                     const b2Vec2& point2) {
  world->RayCast(callback, point1, point2);
}

int World::get_worms_number() { return worms.size(); }

int World::get_explodables_number() { return explodables.size(); }

Explosion World::make_explosion(float pos_x, float pos_y, float charge_intensity) const {
  return Explosion(pos_x, pos_y, charge_intensity, game_config.explosions);
}

std::list<WormAttr> World::get_worms_attr() {
  std::list<WormAttr> worms_attr;
  for (auto worm : worms) {
    // Los gusanos muertos o sumergidos (agua/fuera de mapa) no se envían al cliente.
    if (worm->is_dead() || worm->is_submerged()) {
      continue;
    }
    WormAttr attr({worm->get_id(), worm->get_player_id(), worm->get_health(),
                   worm->get_pos_x(), worm->get_pos_y(), worm->get_direction(),
                   worm->get_state(), worm->get_jump_phase(), worm->get_jump_type(),
                   worm->get_weapon_selected()->get_type(), worm->get_aiming_angle()});
    worms_attr.emplace_back(attr);
  }
  return worms_attr;
}

std::list<ExplodableAttr> World::get_explodables_attr() {
  std::list<ExplodableAttr> expl_attr;
  for (auto explodable : explodables) {
    ExplodableAttr attr{explodable->get_id(),    explodable->get_type(),
                        explodable->get_pos_x(), explodable->get_pos_y(),
                        explodable->get_angle(), explodable->get_direction()};
    expl_attr.emplace_back(attr);
  }
  return expl_attr;
}

std::list<ExplosionAttr> World::get_explosions_attr() {
  std::list<ExplosionAttr> explosions_attr;
  for (auto explosion : explosions) {
    b2Vec2 center = explosion.get_center();
    ExplosionAttr attr(
        {center.x, center.y, explosion.get_radius(), explosion.get_fraction_rays()});
    explosions_attr.emplace_back(attr);
  }
  return explosions_attr;
}

void World::delete_worms() {
  for (auto& worm : worms) {
    destroy_body(worm);
  }
  worms.clear();
}

void World::delete_beams() {
  for (auto& beam : beams) {
    destroy_body(beam);
  }
  beams.clear();
}

void World::delete_explodables() {
  for (auto& explodable : explodables) {
    destroy_body(explodable);
  }
  explodables.clear();
}

void World::destroy_body(Body* body) {
  world->DestroyBody(body->get_body());
  delete body;
}

World::~World() {
  delete_worms();

  delete_beams();

  delete_explodables();

  if (water) {
    destroy_body(water);
  }
}
