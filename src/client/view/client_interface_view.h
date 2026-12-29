#ifndef CLIENT_INTERFACE_VIEW_H_
#define CLIENT_INTERFACE_VIEW_H_

#include <SDL2pp/SDL2pp.hh>
#include <cstdint>
#include <list>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "../../common/game_constants.h"

struct ChargeBarState {
  int center_x;
  int worm_top_y;
  float ratio;
};

struct TeamHealthBarState {
  uint8_t player_id;
  TeamColor color;
  double health_ratio;
};

struct InterfaceDebugState {
  float pos_x;
  float pos_y;
  WormState worm_state;
  WeaponType weapon;
  uint8_t direction;
  uint8_t worm_id;
  uint8_t current_player_id;
};

struct InterfaceState {
  WeaponType current_weapon = NONE;
  bool is_players_turn = false;
  float turn_time_remaining = 0.0f;
  float post_attack_grace_remaining = 0.0f;
  std::vector<TeamHealthBarState> team_health_bars;
  std::optional<ChargeBarState> charge_bar;
  std::optional<InterfaceDebugState> debug;
};

class ResourcePool;
class Weapon;

class InterfaceView {
 private:
  ResourcePool &resource_pool;
  SDL2pp::Renderer &renderer;
  std::list<std::unique_ptr<Weapon>> weapons_list;
  std::map<int, std::unique_ptr<SDL2pp::Font>> font_cache;

  SDL2pp::Font &font_for_size(int size);

  void render_charge_bar(const ChargeBarState &charge_bar);

  void render_weapon_grid(WeaponType current_weapon, bool is_players_turn);

  void render_turn_timer(float time_remaining);

  void render_post_attack_grace_timer(float time_remaining);

  void render_team_health_bars(const std::vector<TeamHealthBarState> &team_health_bars);

  void render_debug(const InterfaceDebugState &debug, const InterfaceState &state);

  std::string print_state(WormState state);

  std::string print_weapon_selected(WeaponType weapon);

 public:
  explicit InterfaceView(ResourcePool &res_pool,   // NOLINT(runtime/references)
                         SDL2pp::Renderer &rend);  // NOLINT(runtime/references)

  void render(const InterfaceState &state);

  void clear_font_cache();

  // Renderiza el texto final del juego para cada cliente.
  void render_final_text(PlayerFinalStatus status);
};

#endif
