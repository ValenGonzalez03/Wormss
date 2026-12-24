#include "client_interface_view.h"
#include "../../common/game_state.h"
#include "client_worm.h"
#include "client_camera.h"
#include "../client_resource_pool.h"

#include <vector>
#include <iomanip>
#include <memory>
#include <sstream>

InterfaceView::InterfaceView(ResourcePool &resource_pool, SDL2pp::Renderer &renderer,
                             Camera &camera) :
    resource_pool(resource_pool), renderer(renderer), camera(camera) {
  weapons_list.emplace_back(std::make_unique<Bazooka>(WeaponType::BAZOOKA));
  weapons_list.emplace_back(std::make_unique<Bat>(WeaponType::BAT));
  weapons_list.emplace_back(std::make_unique<Grenade>(WeaponType::GRENADE));
}


void InterfaceView::render_charge_bar(const Worm &worm, float charge, float max_charge) {
  const int BAR_WIDTH = 40;
  const int BAR_HEIGHT = 6;
  int bar_x =
      worm.get_pos_x() - camera.get_x() + (worm.get_width() / 2) - (BAR_WIDTH / 2);
  int bar_y = worm.get_pos_y() - camera.get_y() - 14;

  float ratio = charge / max_charge;

  // Fondo gris
  renderer.SetDrawColor(SDL2pp::Color(60, 60, 60, 200));
  renderer.FillRect(SDL2pp::Rect(bar_x, bar_y, BAR_WIDTH, BAR_HEIGHT));

  // Relleno: verde -> amarillo -> rojo según carga
  int fill_width = static_cast<int>(BAR_WIDTH * ratio);
  if (fill_width > 0) {
    Uint8 r = static_cast<Uint8>(255 * ratio);
    Uint8 g = static_cast<Uint8>(255 * (1.0f - ratio));
    renderer.SetDrawColor(SDL2pp::Color(r, g, 0, 255));
    renderer.FillRect(SDL2pp::Rect(bar_x, bar_y, fill_width, BAR_HEIGHT));
  }

  // Borde blanco
  renderer.SetDrawColor(SDL2pp::Color(255, 255, 255, 255));
  renderer.DrawRect(SDL2pp::Rect(bar_x, bar_y, BAR_WIDTH, BAR_HEIGHT));
}

void InterfaceView::render_weapon_grid() {
  const int box_size = 48;
  const int box_gap = 8;
  const int left_margin = 12;
  const int top_margin = 12;

  renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
  int i = 0;
  for (auto it = weapons_list.begin(); it != weapons_list.end(); it++, i++) {
    const int x = left_margin + i * (box_size + box_gap);
    const SDL2pp::Rect box(x, top_margin, box_size, box_size);
    renderer.SetDrawColor(SDL2pp::Color(0, 0, 0, 255));
    renderer.FillRect(box);
    renderer.SetDrawColor(SDL2pp::Color(185, 185, 185, 255));
    renderer.DrawRect(box);

    auto icon_texture = it->get()->get_icon_texture(resource_pool);
    icon_texture->SetAlphaMod(255);
    int icon_width = icon_texture->GetWidth() + 4;
    int icon_height = icon_texture->GetHeight() + 4;
    renderer.Copy(
        *icon_texture, SDL2pp::NullOpt,
        SDL2pp::Rect(x + (box_size - icon_width) / 2,
                     top_margin + (box_size - icon_height) / 2, icon_width, icon_height),
        0.0, SDL2pp::NullOpt, SDL_FLIP_NONE);
  }
  renderer.SetDrawBlendMode(SDL_BLENDMODE_NONE);
}

void InterfaceView::render_turn_timer(float time_remaining) {
  SDL2pp::Font font(RESOURCES_PATH "/Vera.ttf", 16);
  std::ostringstream timer_text;
  timer_text << std::fixed << std::setprecision(2) << time_remaining << " s";

  SDL2pp::Texture text_texture(
      renderer, font.RenderText_Blended(timer_text.str(), SDL_Color{255, 255, 255, 255}));

  const int padding = 8;
  const int margin = 12;
  const int box_width = text_texture.GetWidth() + padding * 2;
  const int box_height = text_texture.GetHeight() + padding * 2;
  const int x = margin;
  const int y = renderer.GetOutputHeight() - box_height - margin;
  const SDL2pp::Rect box(x, y, box_width, box_height);

  renderer.SetDrawColor(SDL2pp::Color(25, 25, 25, 230));
  renderer.FillRect(box);
  renderer.SetDrawColor(SDL2pp::Color(145, 145, 145, 255));
  renderer.DrawRect(box);
  renderer.Copy(text_texture, SDL2pp::NullOpt,
                SDL2pp::Rect(x + padding, y + padding, text_texture.GetWidth(),
                             text_texture.GetHeight()));
}

void InterfaceView::render_post_attack_grace_timer(float time_remaining) {
  SDL2pp::Font font(RESOURCES_PATH "/Vera.ttf", 12);
  SDL2pp::Font turn_timer_font(RESOURCES_PATH "/Vera.ttf", 16);
  std::ostringstream timer_text;
  timer_text << std::fixed << std::setprecision(2)
             << (time_remaining > 0.0f ? time_remaining : 0.0f) << " s";

  SDL2pp::Texture text_texture(
      renderer, font.RenderText_Blended(timer_text.str(), SDL_Color{190, 190, 190, 255}));

  const int padding = 8;
  const int margin = 12;
  const int gap = 4;
  const int box_width = text_texture.GetWidth() + padding * 2;
  const int box_height = text_texture.GetHeight() + padding * 2;
  const int x = margin;
  const int turn_timer_box_height = turn_timer_font.GetHeight() + padding * 2;
  const int turn_timer_y = renderer.GetOutputHeight() - turn_timer_box_height - margin;
  const int y = turn_timer_y - box_height - gap;
  const SDL2pp::Rect box(x, y, box_width, box_height);

  renderer.SetDrawColor(SDL2pp::Color(25, 25, 25, 230));
  renderer.FillRect(box);
  renderer.SetDrawColor(SDL2pp::Color(145, 145, 145, 255));
  renderer.DrawRect(box);
  renderer.Copy(text_texture, SDL2pp::NullOpt,
                SDL2pp::Rect(x + padding, y + padding, text_texture.GetWidth(),
                             text_texture.GetHeight()));
}

void InterfaceView::render_text(const WormData &worm_data, const GameState &game_state) {
  SDL2pp::Font font(RESOURCES_PATH "/Vera.ttf", 12);

  const std::string direction = worm_data.direction == LEFT ? "left" : "right";
  const std::vector<std::string> lines = {
      "Pos x: " + std::to_string(worm_data.pos_x),
      "Pos y: " + std::to_string(worm_data.pos_y - WORM_HEIGHT),
      "State: " + print_state(worm_data.state),
      "Weapon: " + print_weapon_selected(worm_data.current_weapon),
      "Direction: " + direction,
      "Worm id: " + std::to_string(worm_data.id),
      "Player id: " + std::to_string(game_state.current_turn_player_id),
      "Time: " + std::to_string(game_state.turn_time_remaining) + "s",
      "Post-attack grace: " + std::to_string(game_state.post_attack_grace_remaining) +
          "s"};

  const int margin = 12;
  const int line_spacing = 8;
  int y = margin;

  int padding = 2;

  renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
  for (const auto &line : lines) {
    SDL2pp::Texture text_texture(
        renderer, font.RenderText_Blended(line, SDL_Color{255, 255, 255, 255}));
    const int x = renderer.GetOutputWidth() - text_texture.GetWidth() - margin;

    const int box_width = text_texture.GetWidth() + padding * 2;
    const int box_height = text_texture.GetHeight() + padding * 2;
    const SDL2pp::Rect box(x - padding, y - padding, box_width, box_height);
    renderer.SetDrawColor(SDL2pp::Color(25, 25, 25, 150));
    renderer.FillRect(box);

    renderer.Copy(text_texture, SDL2pp::NullOpt,
                  SDL2pp::Rect(x, y, text_texture.GetWidth(), text_texture.GetHeight()));
    y += text_texture.GetHeight() + line_spacing;
  }
}

void InterfaceView::render_final_text(PlayerFinalStatus status) {
  SDL2pp::Font font(RESOURCES_PATH "/Vera.ttf", 32);

  std::string text;
  if (status == PlayerFinalStatus::WINNER) {
    text = "YOU WIN!";
  } else if (status == PlayerFinalStatus::LOSER) {
    text = "YOU LOSE!";
  } else if (status == PlayerFinalStatus::EARLY_EXIT) {
    text = "EARLY GAME DISCONNECT";
  }

  const int OUTLINE = 1;
  const int PAD = 16;

  // Borde negro (la textura sale 2*OUTLINE más grande en cada dimensión)
  font.SetOutline(OUTLINE);
  SDL2pp::Texture outline_tex(renderer,
                              font.RenderText_Blended(text, SDL_Color{0, 0, 0, 255}));

  // Relleno blanco
  font.SetOutline(0);
  SDL2pp::Texture fill_tex(renderer,
                           font.RenderText_Blended(text, SDL_Color{237, 215, 19, 255}));

  int x = (renderer.GetOutputWidth() - outline_tex.GetWidth()) / 2;
  int y = (renderer.GetOutputHeight() - outline_tex.GetHeight()) / 2;

  // Panel oscuro semitransparente
  renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
  renderer.SetDrawColor(SDL2pp::Color(0, 0, 0, 150));
  renderer.FillRect(SDL2pp::Rect(x - PAD, y - PAD, outline_tex.GetWidth() + 2 * PAD,
                                 outline_tex.GetHeight() + 2 * PAD));
  renderer.SetDrawBlendMode(SDL_BLENDMODE_NONE);

  // Primero el borde, después el relleno centrado encima
  renderer.Copy(outline_tex, SDL2pp::NullOpt,
                SDL2pp::Rect(x, y, outline_tex.GetWidth(), outline_tex.GetHeight()));
  renderer.Copy(
      fill_tex, SDL2pp::NullOpt,
      SDL2pp::Rect(x + OUTLINE, y + OUTLINE, fill_tex.GetWidth(), fill_tex.GetHeight()));
}

std::string InterfaceView::print_state(WormState state) {
  switch (state) {
    case IDLE:
      return "idle";
    case MOVING:
      return "running";
    case JUMPING:
      return "jumping";
    case AIMING:
      return "aiming";
    case CHARGING_ATTACK:
      return "charging";
    case ATTACKING:
      return "attacking";
    default:
      return "unknown";
  }
}

std::string InterfaceView::print_weapon_selected(WeaponType weapon) {
  switch (weapon) {
    case BAZOOKA:
      return "bazooka";
    case BAT:
      return "baseball bat";
    case GRENADE:
      return "grenade";
    default:
      return "unknown";
  }
}
