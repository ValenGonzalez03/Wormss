#ifndef CLIENT_WORLDVIEW_H_
#define CLIENT_WORLDVIEW_H_

#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "../client_resource_pool.h"
#include "client_worm.h"
#include "client_beam.h"
#include "client_explodable.h"
#include "client_explosion.h"
#include "client_camera.h"

enum BODY_TYPES : uint8_t;
enum PlayerFinalStatus : uint8_t;

struct GameState;
struct WormData;
struct ExplodableData;
struct ExplosionData;

class WorldView {
 private:
  ResourcePool &resource_pool;
  SDL2pp::Renderer &renderer;
  Camera &camera;
  std::vector<Beam> beams;
  std::map<uint8_t, Worm> worms;
  std::map<uint8_t, Explodable> explodables;
  std::vector<Explosion> explosions;
  const uint8_t &player_id;

  // Renderiza el fondo del mundo.
  void render_background();

  // Renderiza el agua en el mundo.
  void render_water();

  // Recibe un tipo de proyectil y devuelve el tamaño fijo del mismo en pixeles.
  std::pair<float, float> get_explodable_size(BODY_TYPES type);

  // Muestra el estado del gusano
  std::string print_state(WormState state);

  // Muestra el arma seleccionada del gusano
  std::string print_weapon_selected(WeaponType weapon);

 public:
  // Crea una WorldView con una referencia a una resource pool y a un renderer
  WorldView(ResourcePool &res_pool, SDL2pp::Renderer &rend,  // NOLINT(runtime/references)
            Camera &camera,                                  // NOLINT(runtime/references)
            const uint8_t &player_id);

  // Recibe datos del gusano y crea un Worm con esos datos.
  void add_worm(const WormData &data);

  // Convierte la posicion pasada por parámetro de m a px, crea la long_beam y la agrega al WorldView
  void add_beam(float pos_x, float pos_y, float width, float height, float angle);

  // Recibe datos del proyectil y crea un Explodable con esos datos.
  Explodable add_explodable(ExplodableData data);

  // Recibe datos de la explosion y crea una Explosion con esos datos.
  void add_explosion(const ExplosionData &data, int frame);

  // Recibe el estado de juego y actualiza la world_view con los nuevos datos.
  void update(const GameState &game_state, int frame);

  // Renderiza la world_view.
  void render(int frame);

  // // Renderiza texto en pantalla del estado actual del juego (En forma de debug).
  // void render_text(const WormData &worm_data, const GameState &game_state);

  // // Renderiza el texto final del juego en pantalla para cada cliente.
  // void render_final_text(PlayerFinalStatus status);

  // // Renderiza la barra de carga del ataque del gusano en pantalla.
  // void render_charge_bar(uint8_t worm_id, float charge, float max_charge);

  // // Renderiza las cajas vacías de la grilla de armas.
  // void render_weapon_grid();

  // // Renderiza el tiempo restante del turno actual.
  // void render_turn_timer(float time_remaining);

  // // Renderiza el intervalo de gracia post ataque.
  // void render_post_attack_grace_timer(float time_remaining);

  // Setea un background al mundo
  void set_background(const std::string &path);

  Worm &get_worm(uint8_t worm_id);
};

#endif
