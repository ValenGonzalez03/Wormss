#ifndef CLIENT_WORM_H_
#define CLIENT_WORM_H_

#include <cstdint>

#include "../weapons/client_bazooka.h"
#include "../weapons/client_bat.h"
#include "../weapons/client_grenade.h"

struct WormData;
enum WormState : uint8_t;
enum WeaponType : uint8_t;
enum class JumpPhase : uint8_t;
enum class TeamColor : uint8_t;

class Worm {
 private:
  uint8_t id;
  uint8_t player_id;
  uint32_t health;
  int pos_x;   // En pixeles
  int pos_y;   // En pixeles
  int width;   // En pixeles
  int height;  // En pixeles
  float aim_angle;
  uint8_t direction;
  TeamColor team_color;
  WormState worm_state;
  JumpPhase jump_phase;
  uint8_t jump_type;
  uint32_t jump_phase_started_ticks = 0;
  Weapon *weapon;
  bool dead = false;
  ResourcePool &resource_pool;
  SDL2pp::Renderer &renderer;
  // SDL2pp::Texture &shooting_texture;

  void update_weapon_selected(WeaponType type);

  void assign_new_weapon(WeaponType type);

  SDL_RendererFlip choose_flip_direction();

  // Renderiza el worm cuando se encuentra en estado "idle"
  void render_worm_idle(int frame, int camera_x, int camera_y);

  // Renderiza el worm cuando se encuentra en estado "running"
  void render_worm_running(int frame, int camera_x, int camera_y);

  // Renderiza al worm cuando se encuentra en estado "jumping" (NO TERMINADA)
  void render_worm_jumping(int frame, int camera_x, int camera_y);

  // Renderiza el worm cuando se encuentra en estado "aiming" en funcion del arma seleccionada
  void render_worm_aiming(int frame, int camera_x, int camera_y);

  // Renderiza el worm cuando se encuentra en estado "attacking" en funcion del arma seleccionada
  void render_worm_attacking(int frame, int camera_x, int camera_y);

  void render_health_indicator(int camera_x, int camera_y);

  void render_bat_raycast_debug(int camera_x, int camera_y);

 public:
  Worm();

  // Crea un Worm con un renderer y las texturas correspondientes
  explicit Worm(uint8_t id, uint8_t player_id, uint32_t health, int pos_x, int pos_y,
                int width, int heigth, float aim_angle, uint8_t direction,
                TeamColor team_color, WormState worm_state, JumpPhase jump_phase,
                uint8_t jump_type,
                SDL2pp::Renderer &rend,   // NOLINT(runtime/references)
                ResourcePool &res_pool);  // NOLINT(runtime/references)

  int get_id();

  // Actualiza el estado del Worm con la informacion del server
  void update(const WormData &data, TeamColor team_color);

  // Renderiza el worm en función de su estado actual
  void render(int frame, int camera_x, int camera_y);

  int get_pos_x() const;
  int get_pos_y() const;
  int get_width() const;
  int get_height() const;
  uint32_t get_health() const;
  Weapon *get_weapon() const;
  bool is_dead() const;
  void set_dead();

  ~Worm();

  Worm(const Worm &other) :
      id(other.id), player_id(other.player_id), health(other.health), pos_x(other.pos_x),
      pos_y(other.pos_y), width(other.width), height(other.height),
      aim_angle(other.aim_angle), direction(other.direction),
      team_color(other.team_color), worm_state(other.worm_state),
      jump_phase(other.jump_phase), jump_type(other.jump_type),
      jump_phase_started_ticks(other.jump_phase_started_ticks), weapon(nullptr),
      resource_pool(other.resource_pool), renderer(other.renderer) {
    assign_new_weapon(other.weapon->get_type());
  }

  Worm &operator=(const Worm &other) = delete;
};


#endif
