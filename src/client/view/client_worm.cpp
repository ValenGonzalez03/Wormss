#include "client_worm.h"
#include "../../common/game_state.h"
#include "team_color_utils.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

Worm::Worm(uint8_t id, uint8_t player_id, uint32_t health, int pos_x, int pos_y,
           int width, int height, float aim_angle, uint8_t direction,
           TeamColor team_color, WormState worm_state, JumpPhase jump_phase,
           uint8_t jump_type, SDL2pp::Renderer &rend, ResourcePool &res_pool) :
    id(id), player_id(player_id), health(health), pos_x(pos_x), pos_y(pos_y),
    width(width), height(height), aim_angle(aim_angle), direction(direction),
    team_color(team_color), worm_state(worm_state), jump_phase(jump_phase),
    jump_type(jump_type), resource_pool(res_pool), renderer(rend) {
  jump_phase_started_ticks = SDL_GetTicks();
  weapon = new Bazooka(BAZOOKA);
}

int Worm::get_id() { return id; }

void Worm::update(const WormData &data, TeamColor team_color) {
  id = data.id;
  player_id = data.player_id;
  health = data.health;
  this->team_color = team_color;

  pos_x = convert_meters_to_pixels_x(data.pos_x) - width / 2;
  pos_y = convert_meters_to_pixels_y(data.pos_y) - height / 2;

  worm_state = data.state;
  if (jump_phase != data.jump_phase) {
    jump_phase = data.jump_phase;
    jump_phase_started_ticks = SDL_GetTicks();
  }
  jump_type = data.jump_type;
  direction = data.direction;
  aim_angle = data.aim_angle;

  WeaponType w_type = data.current_weapon;
  update_weapon_selected(w_type);
}

void Worm::update_weapon_selected(WeaponType type) {
  if (weapon->is_same_weapon(type))
    return;

  assign_new_weapon(type);
}

void Worm::assign_new_weapon(WeaponType type) {
  if (weapon) {
    delete weapon;
  }

  switch (type) {
    case BAZOOKA:
      weapon = new Bazooka(BAZOOKA);
      break;
    case BAT:
      weapon = new Bat(BAT);
      break;
    case GRENADE:
      weapon = new Grenade(GRENADE);
      break;
    default:
      throw std::runtime_error("Weapon type not supported");
  }
}

void Worm::render(int frame, int camera_x, int camera_y) {
  if (jump_phase != JumpPhase::NONE) {
    render_worm_jumping(frame, camera_x, camera_y);
  } else if (this->worm_state == MOVING) {
    render_worm_running(frame, camera_x, camera_y);
  } else if (this->worm_state == AIMING) {
    render_worm_aiming(frame, camera_x, camera_y);
  } else if (this->worm_state == CHARGING_ATTACK) {
    render_worm_attacking(frame, camera_x, camera_y);
  } else if (this->worm_state == ATTACKING) {
    render_worm_attacking(frame, camera_x, camera_y);
    if (std::getenv("DEBUG") != NULL) {
      render_bat_raycast_debug(camera_x, camera_y);
    }
  } else {
    render_worm_idle(frame, camera_x, camera_y);
  }

  render_health_indicator(camera_x, camera_y);

  if (std::getenv("DEBUG") != NULL) {
    SDL2pp::Rect box(pos_x - camera_x, pos_y - camera_y, width, height);

    SDL2pp::Color c(255, 0, 0);
    renderer.SetDrawColor(c);
    renderer.DrawRect(box);
  }
}

void Worm::render_worm_idle(int frame, int camera_x, int camera_y) {
  SDL_RendererFlip flip = choose_flip_direction();

  auto walk_texture = resource_pool.get_texture(WORM_WALKING);
  // std::cout << "LLEGO?" << std::endl;
  walk_texture.front()->SetAlphaMod(255);
  walk_texture.front()->SetBlendMode(SDL_BLENDMODE_BLEND);

  renderer.Copy(
      *walk_texture.front(), SDL2pp::NullOpt,
      SDL2pp::Rect(pos_x - camera_x, pos_y - 3 - camera_y, width + 2, height + 4), 0.0,
      SDL2pp::NullOpt, flip);
}

void Worm::render_worm_running(int frame, int camera_x, int camera_y) {
  SDL_RendererFlip flip = choose_flip_direction();

  auto walk_texture = resource_pool.get_texture(WORM_WALKING);
  auto normalized_frame = frame / 40;
  auto frame_position = normalized_frame % walk_texture.size();
  walk_texture[frame_position]->SetBlendMode(SDL_BLENDMODE_BLEND);
  walk_texture[frame_position]->SetAlphaMod(255);  // sprite is fully opaque

  renderer.Copy(
      *walk_texture[frame_position], SDL2pp::NullOpt,
      SDL2pp::Rect(pos_x - camera_x, pos_y - 3 - camera_y, width + 2, height + 4), 0.0,
      SDL2pp::NullOpt, flip);
}

void Worm::render_worm_jumping(int frame, int camera_x, int camera_y) {
  std::vector<SDL2pp::Texture *> animation;
  bool loop = true;
  uint32_t frame_duration = 40;
  switch (jump_phase) {
    case JumpPhase::TAKEOFF:
      animation = resource_pool.get_texture(WORM_START_JUMP);
      loop = false;
      break;
    case JumpPhase::RISING:
      if (jump_type == JUMP_BACKWARD) {
        animation = resource_pool.get_texture(WORM_BACK_JUMP);
        loop = false;
        frame_duration = 20;
      } else {
        animation = resource_pool.get_texture(WORM_FLY_UP);
      }
      break;
    case JumpPhase::FALLING:
      animation = resource_pool.get_texture(WORM_FLY_DOWN);
      break;
    case JumpPhase::LANDING:
      animation = resource_pool.get_texture(WORM_LANDING);
      loop = false;
      break;
    case JumpPhase::NONE:
      return;
  }

  const uint32_t elapsed = frame - jump_phase_started_ticks;
  const size_t frame_index = elapsed / frame_duration;
  const size_t animation_index =
      loop ? frame_index % animation.size() : std::min(frame_index, animation.size() - 1);
  SDL2pp::Texture *texture = animation.at(animation_index);
  texture->SetBlendMode(SDL_BLENDMODE_BLEND);
  texture->SetAlphaMod(255);

  renderer.Copy(
      *texture, SDL2pp::NullOpt,
      SDL2pp::Rect(pos_x - camera_x, pos_y - 3 - camera_y, width + 2, height + 4), 0.0,
      SDL2pp::NullOpt, choose_flip_direction());
}

void Worm::render_worm_aiming(int frame, int camera_x, int camera_y) {
  SDL_RendererFlip flip = choose_flip_direction();

  auto aim_texture = weapon->get_aim_textures(resource_pool);

  auto normalized_angle = (aim_angle / M_PI_2);
  auto frame_position =
      16 + static_cast<int>(normalized_angle * ((aim_texture.size() / 2)));
  aim_texture[frame_position]->SetBlendMode(SDL_BLENDMODE_BLEND);
  aim_texture[frame_position]->SetAlphaMod(255);


  auto vals =
      weapon->get_fixed_vals_aim(direction, texture_vals{pos_x, pos_y, width, height});
  renderer.Copy(
      *aim_texture[frame_position], SDL2pp::NullOpt,
      SDL2pp::Rect(vals.x - camera_x, vals.y - camera_y, vals.width, vals.height), 0.0,
      SDL2pp::NullOpt, flip);
}

void Worm::render_worm_attacking(int frame, int camera_x, int camera_y) {
  SDL_RendererFlip flip = choose_flip_direction();

  auto attack_texture = weapon->get_attack_textures(resource_pool);

  auto normalized_angle = (aim_angle / M_PI_2);
  auto frame_position =
      16 + static_cast<int>(normalized_angle * ((attack_texture.size() / 2)));
  attack_texture[frame_position]->SetBlendMode(SDL_BLENDMODE_BLEND);
  attack_texture[frame_position]->SetAlphaMod(255);

  auto vals =
      weapon->get_fixed_vals_attack(direction, texture_vals{pos_x, pos_y, width, height});
  renderer.Copy(
      *attack_texture[frame_position], SDL2pp::NullOpt,
      SDL2pp::Rect(vals.x - camera_x, vals.y - camera_y, vals.width, vals.height), 0.0,
      SDL2pp::NullOpt, flip);
}

void Worm::render_health_indicator(int camera_x, int camera_y) {
  SDL2pp::Font font(RESOURCES_PATH "/Vera.ttf", 12);

  std::string health_text = std::to_string(health);

  SDL2pp::Texture text_texture(
      renderer, font.RenderText_Blended(health_text, team_color_to_sdl(team_color)));

  int text_w = text_texture.GetWidth();
  int text_h = text_texture.GetHeight();

  // Centrado encima de la cabeza
  int center_x = pos_x - camera_x + width / 2;
  int text_x = center_x - text_w / 2;
  int text_y = pos_y - camera_y - text_h - 16;

  // Fondo gris oscuro
  const int pad = 3;
  renderer.SetDrawColor(SDL2pp::Color(40, 40, 40, 210));
  renderer.FillRect(
      SDL2pp::Rect(text_x - pad, text_y - pad, text_w + 2 * pad, text_h + 2 * pad));

  renderer.Copy(text_texture, SDL2pp::NullOpt,
                SDL2pp::Rect(text_x, text_y, text_w, text_h));
}

void Worm::render_bat_raycast_debug(int camera_x, int camera_y) {
  if (worm_state != ATTACKING || !weapon->is_same_weapon(BAT))
    return;

  // Mismo cálculo que ServerBat::attack(), pero en píxeles.
  float length_px = convert_meters_to_pixels_x(3.0f);
  float dir_sign = (direction == RIGHT ? 1.0f : -1.0f);

  int start_x = pos_x - camera_x + width / 2;
  int start_y = pos_y - camera_y + height / 2;
  int end_x = start_x + static_cast<int>(dir_sign * cosf(aim_angle) * length_px);
  int end_y = start_y - static_cast<int>(sinf(aim_angle) * length_px);

  renderer.SetDrawColor(SDL2pp::Color(0, 255, 0));
  renderer.DrawLine(SDL2pp::Point(start_x, start_y), SDL2pp::Point(end_x, end_y));
}

SDL_RendererFlip Worm::choose_flip_direction() {
  // Chequeo solo si la direccion es a la derecha ya que todos los sprites miran por defecto hacia la izquierda
  return (direction == RIGHT ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
}

int Worm::get_pos_x() const { return pos_x; }
int Worm::get_pos_y() const { return pos_y; }
int Worm::get_width() const { return width; }
int Worm::get_height() const { return height; }
uint32_t Worm::get_health() const { return health; }
Weapon *Worm::get_weapon() const { return weapon; }
bool Worm::is_dead() const { return dead; }
void Worm::set_dead() { dead = true; }

Worm::~Worm() {
  // delete weapon;
}
