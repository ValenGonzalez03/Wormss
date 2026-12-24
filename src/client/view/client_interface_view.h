#ifndef CLIENT_INTERFACE_VIEW_H_
#define CLIENT_INTERFACE_VIEW_H_

#include <SDL2pp/SDL2pp.hh>
#include <string>
#include <list>
#include <memory>
#include "../../common/game_state.h"

struct GameState;
class Worm;
class Camera;
class ResourcePool;
class Weapon;

class InterfaceView {
 private:
  ResourcePool &resource_pool;
  SDL2pp::Renderer &renderer;
  Camera &camera;
  std::list<std::unique_ptr<Weapon>> weapons_list;

  // Muestra el estado del gusano
  std::string print_state(WormState state);

  // Muestra el arma seleccionada del gusano
  std::string print_weapon_selected(WeaponType weapon);

 public:
  explicit InterfaceView(ResourcePool &res_pool,  // NOLINT(runtime/references)
                         SDL2pp::Renderer &rend,  // NOLINT(runtime/references)
                         Camera &cam);            // NOLINT(runtime/references)

  // Renderiza la barra de carga del ataque del gusano en pantalla.
  void render_charge_bar(const Worm &worm, float charge, float max_charge);

  // Renderiza las cajas vacías de la grilla de armas.
  void render_weapon_grid();

  // Renderiza el tiempo restante del turno actual.
  void render_turn_timer(float time_remaining);

  // Renderiza el intervalo de gracia post ataque.
  void render_post_attack_grace_timer(float time_remaining);

  // Renderiza texto en pantalla del estado actual del juego (En forma de debug).
  void render_text(const WormData &worm_data, const GameState &game_state);

  // Renderiza el texto final del juego en pantalla para cada cliente.
  void render_final_text(PlayerFinalStatus status);
};

#endif
