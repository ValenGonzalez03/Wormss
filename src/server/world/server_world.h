#ifndef SERVER_WORLD_H
#define SERVER_WORLD_H

#include "box2d/box2d.h"
#include "../game/game_config.h"
#include "contact_listener.h"
#include "../bodies/worm_body.h"
#include "../bodies/beam_body.h"
#include "../bodies/missile_body.h"
#include "../bodies/grenade_body.h"
#include "../bodies/water_body.h"
#include "server_explosion.h"
#include <list>
#include <vector>
#include <stdio.h>
#include <iostream>
#include <memory>
#include <string>

class World {
 private:
  std::shared_ptr<b2World> world;
  std::list<WormBody*> worms;
  std::list<BeamBody*> beams;
  std::list<Explodable*> explodables;
  std::list<Explosion> explosions;
  std::list<Body*> bodies;
  WaterBody* water = nullptr;
  std::string name = "";
  std::string background = "";
  std::vector<std::vector<float>> spawn_points;
  ContactListener contact_listener;

  void destroy_body(Body* body);

  void delete_worms();

  void delete_beams();

  void delete_explodables();

 public:
  World();

  // Recibe todos los atributos necesarios para crear un gusano y lo agrega al mundo.
  WormBody* create_worm(const uint8_t worm_id, const uint8_t player_id,
                        const float spawn_x, const float spawn_y,
                        const GameConfig& config);

  // Recibe todos los atributos necesarios para crear una viga y la agrega al mundo.
  BeamBody* create_beam(float pos_x, float pos_y, float angle, float length);

  // Recibe todos los atributos necesarios para crear un misil y lo agrega al mundo.
  MissileBody* create_missile(uint8_t id, float pos_x, float pos_y, float angle,
                              uint8_t direction, float charge_intensity);

  // Recibe todos los atributos necesarios para crear una granada y la agrega al mundo.
  GrenadeBody* create_grenade(uint8_t id, float pos_x, float pos_y, float angle,
                              uint8_t direction, float charge_intensity);

  // Agrega un cuerpo de agua al mundo, que ocupa todo el ancho del mismo y una porción de su altura. El agua se encuentra en la parte inferior del mundo.
  void create_water();

  // Agrega un punto de spawn al mundo.
  void add_spawn_point(float pos_x, float pos_y) {
    std::vector<float> spawn_point;
    spawn_point.push_back(pos_x);
    spawn_point.push_back(pos_y);
    spawn_points.push_back(spawn_point);
  }

  // Recibe un worm_id y devuelve un puntero al gusano correspondiente en el mundo.
  // Si no encuentra al gusano lanza una excepción.
  WormBody* get_worm(const uint8_t& worm_id);

  // Itera entre todos los gusanos vivos del mundo y los actualiza según su estado actual.
  void update_worms(float dt);

  // Itera entre todos los explodables del mundo y los actualiza según su estado actual.
  // Si un explodable ha explotado, se crea una explosión en su posición y se elimina el explodable del mundo.
  void update_explodables();

  // Itera entre todas las explosiones del mundo y las actualiza según su estado actual.
  void update_explosions();

  // Devuelve true si no existen explodables y explosiones activos en el mundo y si todos los
  // gusanos están reposo. Devuelve false en caso contrario.
  bool are_all_bodies_at_rest() const;

  // Aplica el daño acumulado (pending_damage) a todos los gusanos vivos en caso de tenerlo.
  void apply_pending_damage_to_worms();

  // Realiza un paso de simulación en el mundo, actualizando la posición y velocidad de todos
  // los cuerpos según las fuerzas aplicadas y las colisiones detectadas.
  void step(float timeStep, int32 velocityIterations, int32 positionIterations);

  // Realiza un raycast en el mundo, desde el punto point1 hasta el punto point2,
  void ray_cast(b2RayCastCallback* callback, const b2Vec2& point1, const b2Vec2& point2);

  // Devuelve el número de gusanos totales en el mundo.
  int get_worms_number();

  // Devuelve el número de explodables en el mundo.
  int get_explodables_number();

  std::string get_name() const { return this->name; }

  std::string get_background() const { return this->background; }

  // Devuelve una lista de WormAttr de todos los gusanos vivos.
  std::list<WormAttr> get_worms_attr();

  // Devuelve una lista de ExplodableAttr de todos los explodables activos.
  std::list<ExplodableAttr> get_explodables_attr();

  // Devuelve una lista de ExplosionAttr de todas las explosiones activas.
  std::list<ExplosionAttr> get_explosions_attr();

  std::list<BeamBody*> get_beams() const { return this->beams; }

  std::vector<std::vector<float>> get_spawn_points() { return spawn_points; }

  void set_name(const std::string& new_name) { this->name = new_name; }

  void set_background(const std::string& new_background) {
    this->background = new_background;
  }

  World(const World& other) :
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

  World& operator=(const World& other) {
    if (this == &other) {
      return *this;
    }

    this->name = other.name;
    this->background = other.background;
    this->contact_listener = other.contact_listener;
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

  ~World();
};

#endif
