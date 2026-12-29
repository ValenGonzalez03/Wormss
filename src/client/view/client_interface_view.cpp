#include "client_interface_view.h"

#include "../client_resource_pool.h"
#include "../weapons/client_bat.h"
#include "../weapons/client_bazooka.h"
#include "../weapons/client_grenade.h"
#include "team_color_utils.h"

#include <algorithm>
#include <iomanip>
#include <memory>
#include <sstream>
#include <vector>

namespace {

void draw_text_panel(SDL2pp::Renderer &renderer,  // NOLINT(runtime/references)
                     SDL2pp::Texture &text,       // NOLINT(runtime/references)
                     int text_x, int text_y, int padding, SDL2pp::Color background,
                     bool draw_border = true) {
  const SDL2pp::Rect panel(text_x - padding, text_y - padding,
                           text.GetWidth() + padding * 2, text.GetHeight() + padding * 2);
  renderer.SetDrawColor(background);
  renderer.FillRect(panel);

  if (draw_border) {
    renderer.SetDrawColor(SDL2pp::Color(145, 145, 145, 255));
    renderer.DrawRect(panel);
  }

  renderer.Copy(text, SDL2pp::NullOpt,
                SDL2pp::Rect(text_x, text_y, text.GetWidth(), text.GetHeight()));
}

}  // namespace

InterfaceView::InterfaceView(ResourcePool &resource_pool, SDL2pp::Renderer &renderer) :
    resource_pool(resource_pool), renderer(renderer) {
  weapons_list.emplace_back(std::make_unique<Bazooka>(WeaponType::BAZOOKA));
  weapons_list.emplace_back(std::make_unique<Bat>(WeaponType::BAT));
  weapons_list.emplace_back(std::make_unique<Grenade>(WeaponType::GRENADE));
}

SDL2pp::Font &InterfaceView::font_for_size(int size) {
  auto &font = font_cache[size];
  if (!font) {
    font = std::make_unique<SDL2pp::Font>(RESOURCES_PATH "/Vera.ttf", size);
  }
  return *font;
}

void InterfaceView::clear_font_cache() { font_cache.clear(); }

void InterfaceView::render(const InterfaceState &state) {
  if (state.debug) {
    render_debug(*state.debug, state);
  }
  render_weapon_grid(state.current_weapon, state.is_players_turn);
  if (state.charge_bar) {
    render_charge_bar(*state.charge_bar);
  }
  render_post_attack_grace_timer(state.post_attack_grace_remaining);
  render_turn_timer(state.turn_time_remaining);
  render_team_health_bars(state.team_health_bars);
}

void InterfaceView::render_charge_bar(const ChargeBarState &charge_bar) {
  const int bar_width = 40;
  const int bar_height = 6;
  const int y_margin = 10;
  const int bar_x = charge_bar.center_x - bar_width / 2;
  const int bar_y = charge_bar.worm_top_y - bar_height - y_margin;
  const float ratio = std::clamp(charge_bar.ratio, 0.0f, 1.0f);

  renderer.SetDrawColor(SDL2pp::Color(60, 60, 60, 200));
  renderer.FillRect(SDL2pp::Rect(bar_x, bar_y, bar_width, bar_height));

  const int fill_width = static_cast<int>(bar_width * ratio);
  if (fill_width > 0) {
    const Uint8 red = static_cast<Uint8>(255 * ratio);
    const Uint8 green = static_cast<Uint8>(255 * (1.0f - ratio));
    renderer.SetDrawColor(SDL2pp::Color(red, green, 0, 255));
    renderer.FillRect(SDL2pp::Rect(bar_x, bar_y, fill_width, bar_height));
  }

  renderer.SetDrawColor(SDL2pp::Color(255, 255, 255, 255));
  renderer.DrawRect(SDL2pp::Rect(bar_x, bar_y, bar_width, bar_height));
}

void InterfaceView::render_weapon_grid(WeaponType current_weapon, bool is_players_turn) {
  const int box_size = 48;
  const int box_gap = 8;
  const int left_margin = 12;
  const int top_margin = 12;

  renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
  int i = 0;
  for (const auto &weapon : weapons_list) {
    const int x = left_margin + i * (box_size + box_gap);
    const SDL2pp::Rect box(x, top_margin, box_size, box_size);
    renderer.SetDrawColor(SDL2pp::Color(0, 0, 0, 255));
    renderer.FillRect(box);

    auto *icon_texture = weapon->get_icon_texture(resource_pool);
    icon_texture->SetAlphaMod(255);
    const int icon_width = icon_texture->GetWidth() + 4;
    const int icon_height = icon_texture->GetHeight() + 4;
    renderer.Copy(
        *icon_texture, SDL2pp::NullOpt,
        SDL2pp::Rect(x + (box_size - icon_width) / 2,
                     top_margin + (box_size - icon_height) / 2, icon_width, icon_height),
        0.0, SDL2pp::NullOpt, SDL_FLIP_NONE);

    const bool is_selected = is_players_turn && weapon->is_same_weapon(current_weapon);
    renderer.SetDrawColor(is_selected ? SDL2pp::Color(250, 245, 15, 255)
                                      : SDL2pp::Color(185, 185, 185, 255));
    const int border_thickness = is_selected ? 2 : 1;
    for (int inset = 0; inset < border_thickness; ++inset) {
      renderer.DrawRect(SDL2pp::Rect(x + inset, top_margin + inset, box_size - 2 * inset,
                                     box_size - 2 * inset));
    }
    ++i;
  }
  renderer.SetDrawBlendMode(SDL_BLENDMODE_NONE);
}

void InterfaceView::render_turn_timer(float time_remaining) {
  SDL2pp::Font &font = font_for_size(16);
  std::ostringstream timer_text;
  timer_text << std::fixed << std::setprecision(2) << time_remaining << " s";

  SDL2pp::Texture text_texture(
      renderer, font.RenderText_Blended(timer_text.str(), SDL_Color{255, 255, 255, 255}));

  const int padding = 8;
  const int margin = 12;
  const int x = margin;
  const int y =
      renderer.GetOutputHeight() - text_texture.GetHeight() - padding * 2 - margin;
  draw_text_panel(renderer, text_texture, x + padding, y + padding, padding,
                  SDL2pp::Color(25, 25, 25, 230));
}

void InterfaceView::render_post_attack_grace_timer(float time_remaining) {
  SDL2pp::Font &font = font_for_size(12);
  SDL2pp::Font &turn_timer_font = font_for_size(16);
  std::ostringstream timer_text;
  timer_text << std::fixed << std::setprecision(2)
             << (time_remaining > 0.0f ? time_remaining : 0.0f) << " s";

  SDL2pp::Texture text_texture(
      renderer, font.RenderText_Blended(timer_text.str(), SDL_Color{190, 190, 190, 255}));

  const int padding = 8;
  const int margin = 12;
  const int gap = 4;
  const int turn_timer_box_height = turn_timer_font.GetHeight() + padding * 2;
  const int turn_timer_y = renderer.GetOutputHeight() - turn_timer_box_height - margin;
  const int y = turn_timer_y - text_texture.GetHeight() - padding * 2 - gap;
  draw_text_panel(renderer, text_texture, margin + padding, y + padding, padding,
                  SDL2pp::Color(25, 25, 25, 230));
}

void InterfaceView::render_team_health_bars(
    const std::vector<TeamHealthBarState> &team_health_bars) {
  if (team_health_bars.empty()) {
    return;
  }

  const int margin = 12;
  const int preferred_width = 150;
  const int preferred_height = 13;
  const int preferred_gap = 4;
  const int team_count = static_cast<int>(team_health_bars.size());
  const int available_height = std::max(1, renderer.GetOutputHeight() - margin * 2);
  const int gap =
      team_count > 1
          ? std::min(preferred_gap,
                     std::max(0, (available_height - team_count) / (team_count - 1)))
          : 0;
  const int bar_height =
      std::max(1, std::min(preferred_height,
                           (available_height - gap * (team_count - 1)) / team_count));
  const int stack_height = team_count * bar_height + (team_count - 1) * gap;
  const int start_y =
      std::max(margin, renderer.GetOutputHeight() - margin - stack_height);
  const int bar_width =
      std::max(1, std::min(preferred_width, renderer.GetOutputWidth() - margin * 2));
  const int x = (renderer.GetOutputWidth() - bar_width) / 2;

  renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
  for (size_t i = 0; i < team_health_bars.size(); ++i) {
    const TeamHealthBarState &team_bar = team_health_bars[i];
    const int y = start_y + static_cast<int>(i) * (bar_height + gap);
    const SDL2pp::Rect bar(x, y, bar_width, bar_height);
    const double ratio = std::clamp(team_bar.health_ratio, 0.0, 1.0);
    const int fill_width = static_cast<int>(bar_width * ratio);

    renderer.SetDrawColor(SDL2pp::Color(35, 35, 35, 220));
    renderer.FillRect(bar);
    if (fill_width > 0) {
      renderer.SetDrawColor(team_color_to_sdl(team_bar.color));
      renderer.FillRect(SDL2pp::Rect(x, y, fill_width, bar_height));
    }
    renderer.SetDrawColor(SDL2pp::Color(190, 190, 190, 255));
    renderer.DrawRect(bar);
  }
  renderer.SetDrawBlendMode(SDL_BLENDMODE_NONE);
}

void InterfaceView::render_debug(const InterfaceDebugState &debug,
                                 const InterfaceState &state) {
  SDL2pp::Font &font = font_for_size(12);
  const std::string direction = debug.direction == LEFT ? "left" : "right";
  const std::vector<std::string> lines = {
      "Pos x: " + std::to_string(debug.pos_x),
      "Pos y: " + std::to_string(debug.pos_y - WORM_HEIGHT),
      "State: " + print_state(debug.worm_state),
      "Weapon: " + print_weapon_selected(debug.weapon),
      "Direction: " + direction,
      "Worm id: " + std::to_string(debug.worm_id),
      "Player id: " + std::to_string(debug.current_player_id),
      "Time: " + std::to_string(state.turn_time_remaining) + "s",
      "Post-attack grace: " + std::to_string(state.post_attack_grace_remaining) + "s"};

  const int margin = 12;
  const int line_spacing = 8;
  int y = margin;

  renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
  for (const auto &line : lines) {
    SDL2pp::Texture text_texture(
        renderer, font.RenderText_Blended(line, SDL_Color{255, 255, 255, 255}));
    const int x = renderer.GetOutputWidth() - text_texture.GetWidth() - margin;
    draw_text_panel(renderer, text_texture, x, y, 2, SDL2pp::Color(25, 25, 25, 150),
                    false);
    y += text_texture.GetHeight() + line_spacing;
  }
  renderer.SetDrawBlendMode(SDL_BLENDMODE_NONE);
}

void InterfaceView::render_final_text(PlayerFinalStatus status) {
  SDL2pp::Font &font = font_for_size(32);

  std::string text;
  if (status == PlayerFinalStatus::WINNER) {
    text = "YOU WIN!";
  } else if (status == PlayerFinalStatus::LOSER) {
    text = "YOU LOSE!";
  } else if (status == PlayerFinalStatus::EARLY_EXIT) {
    text = "EARLY GAME DISCONNECT";
  }

  const int outline = 1;
  const int padding = 16;

  font.SetOutline(outline);
  SDL2pp::Texture outline_texture(renderer,
                                  font.RenderText_Blended(text, SDL_Color{0, 0, 0, 255}));

  font.SetOutline(0);
  SDL2pp::Texture fill_texture(
      renderer, font.RenderText_Blended(text, SDL_Color{237, 215, 19, 255}));

  const int x = (renderer.GetOutputWidth() - outline_texture.GetWidth()) / 2;
  const int y = (renderer.GetOutputHeight() - outline_texture.GetHeight()) / 2;

  renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
  renderer.SetDrawColor(SDL2pp::Color(0, 0, 0, 150));
  renderer.FillRect(SDL2pp::Rect(x - padding, y - padding,
                                 outline_texture.GetWidth() + 2 * padding,
                                 outline_texture.GetHeight() + 2 * padding));
  renderer.SetDrawBlendMode(SDL_BLENDMODE_NONE);

  renderer.Copy(
      outline_texture, SDL2pp::NullOpt,
      SDL2pp::Rect(x, y, outline_texture.GetWidth(), outline_texture.GetHeight()));
  renderer.Copy(fill_texture, SDL2pp::NullOpt,
                SDL2pp::Rect(x + outline, y + outline, fill_texture.GetWidth(),
                             fill_texture.GetHeight()));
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
