#include "client_worldview.h"
#include "../../common/game_state.h"
#include "../../common/game_constants.h"
#include "../../common/position.h"
#include <iomanip>
#include <memory>
#include <sstream>

WorldView::WorldView(ResourcePool &res_pool, SDL2pp::Renderer &rend, Camera &camera,
                     const uint8_t &id) :
    resource_pool(res_pool), renderer(rend), worms(), camera(camera), player_id(id) {}

void WorldView::add_beam(float pos_x, float pos_y, float width, float height,
                         float angle) {
  int pos_x_px = convert_meters_to_pixels_x(pos_x - width / 2);
  int pos_y_px = convert_meters_to_pixels_y(pos_y + height / 2);
  int width_px = convert_meters_to_pixels_x(width);
  int height_px = convert_meters_to_pixels_x(height);

  float angle_deg = angle * (180.0f / M_PI);

  std::vector<SDL2pp::Texture *> beam_texture;
  if (width == 6) {
    beam_texture = resource_pool.get_long_beam_texture();
  } else {
    beam_texture = resource_pool.get_short_beam_texture();
  }

  Beam beam(width_px, height_px, pos_x_px, pos_y_px, angle_deg, beam_texture, renderer);
  beams.push_back(beam);
}

// void WorldView::add_worms(std::vector<std::vector<float>> spawn_points) {
//   for (int i = 0; i < worms.size(); i++) {
//       WormData data(-1, spawn_points[i][0], spawn_points[i][1], RIGHT, 0, 0);
//       add_worm(data);
//   }
// }

void WorldView::add_worm(const WormData &data) {
  float width = WORM_WIDTH;
  float heigth = WORM_HEIGHT;

  int pos_x_px = convert_meters_to_pixels_x(data.pos_x - width / 2);
  int pos_y_px = convert_meters_to_pixels_y(data.pos_y + heigth / 2);
  int width_px = convert_meters_to_pixels_x(width);
  int heigth_px = convert_meters_to_pixels_x(heigth);

  Worm worm(data.id, data.player_id, data.health, pos_x_px, pos_y_px, width_px, heigth_px,
            data.aim_angle, data.direction, data.state, renderer, resource_pool);
  worms.insert({worm.get_id(), worm});
}

Explodable WorldView::add_explodable(ExplodableData data) {
  SDL2pp::Texture *explodable_texture;
  switch (data.type) {
    case MISSILE:
      explodable_texture = resource_pool.get_missile_texture()[8];
      break;
    case GRENADE_BODY:
      explodable_texture = resource_pool.get_grenade_texture()[0];
      break;
    default:
      break;
  }

  auto size = get_explodable_size(data.type);
  float width = size.first;
  float heigth = size.second;

  int pos_x_px = convert_meters_to_pixels_x(data.pos_x - width / 2);
  int pos_y_px = convert_meters_to_pixels_y(data.pos_y + heigth / 2);
  int width_px = convert_meters_to_pixels_x(width);
  int heigth_px = convert_meters_to_pixels_x(heigth);


  Explodable explodable(pos_x_px, pos_y_px, width_px, heigth_px, data.angle,
                        data.direction, data.id, std::move(explodable_texture), renderer);
  return explodable;
}

std::pair<float, float> WorldView::get_explodable_size(BODY_TYPES type) {
  float width;
  float height;

  switch (type) {
    case MISSILE:
      width = MISSILE_WIDTH;
      height = MISSILE_HEIGHT;
      break;
    case GRENADE_BODY:
      width = GRENADE_WIDTH;
      height = GRENADE_HEIGHT;
      break;
    default:
      std::cout << "No se encontro el body correspondiente" << std::endl;
      width = MISSILE_WIDTH;
      height = MISSILE_HEIGHT;
      break;
  }

  return {width, height};
}

void WorldView::add_explosion(const ExplosionData &data, int frame) {
  int pos_x_px = convert_meters_to_pixels_x(data.pos_x);
  int pos_y_px = convert_meters_to_pixels_y(data.pos_y);
  int radius_px = convert_meters_to_pixels_x(data.radius);

  Explosion explosion(pos_x_px, pos_y_px, radius_px, data.rays_fraction, frame, renderer);
  explosions.emplace_back(explosion);
}

void WorldView::render(int frame) {
  // Renderizar fondo
  render_background();

  // Renderizar vigas
  for (auto &beam : beams) {
    beam.render(frame, camera.get_x(), camera.get_y());
  }

  // Renderizar gusanos
  for (auto &worm : worms) {
    if (worm.second.is_dead()) {
      continue;
    }
    worm.second.render(frame, camera.get_x(), camera.get_y());
  }

  // Renderizar misiles
  for (auto &explodable : explodables) {
    explodable.second.render(frame, camera.get_x(), camera.get_y());
  }

  // Renderizar explosiones
  for (auto explosion : explosions) {
    explosion.render(frame, camera.get_x(), camera.get_y());
  }

  render_water();

  // render_text("Position: " + std::to_string((int)state.position)
  //       + ", running: " + (state.is_running ? "true" : "false")
  //       + ", direction: " + std::to_string(int(state.direction)), "Vera", 0,
  //       0);
}

void WorldView::update(const GameState &game_state, int frame) {
  // Actualizo el estado de los gusanos
  auto worms_data = game_state.get_worms();
  for (auto &pair_worm : worms) {
    if (!pair_worm.second.is_dead()) {
      auto it_worm_data = worms_data.find(pair_worm.second.get_id());
      if (it_worm_data == worms_data.end()) {
        pair_worm.second.set_dead();
      } else {
        pair_worm.second.update(it_worm_data->second);
      }
    }
  }

  // Actualizo el estado de la camara
  auto current_worm_result = worms.find(game_state.current_turn_worm_id);
  if (current_worm_result == worms.end()) {
    camera.update(0, 0, 0, 0);
    // throw std::runtime_error(
    //     "Id del actual gusano no encontrado para actualizar la camara");
  } else {
    auto current_worm = current_worm_result->second;
    camera.update(current_worm.get_pos_x(), current_worm.get_pos_y(),
                  current_worm.get_width(), current_worm.get_height());
  }

  // Actualizo el estado de los explotables
  auto explodables_data = game_state.get_explodables();
  auto explodables_data_aux = explodables_data;
  for (auto explodable : explodables) {
    if (explodables_data_aux.find(explodable.first) ==
        explodables_data_aux
            .end()) {  // No encontró el elemento en missiles_data, quiere decir que el misil explotó (o desaparecio (?))
      explodables.erase(explodable.first);
    } else {  // En otro caso lo encontró (Es un misil que sigue viajando y no chocó con nada), por lo que lo descarto de missiles_data
      explodables_data_aux.erase(explodable.first);
    }
  }
  for (
      auto data :
      explodables_data_aux) {  // Itero sobre los misiles que quedan de missiles_data, que son los que NO tiene missiles por lo que debo crearlos.
    auto missile = add_explodable(data.second);
    explodables.insert({data.first, missile});
  }

  for (auto &missile : explodables) {
    missile.second.update(explodables_data[missile.second.get_id()]);
  }

  // Actualizo el estado de las explosiones
  explosions.clear();
  auto explosions_data = game_state.get_explosions();
  for (const auto &data : explosions_data) {
    add_explosion(data, frame);
  }
}

void WorldView::set_background(const std::string &path) {
  resource_pool.add_background(path);
}

void WorldView::render_background() {
  std::shared_ptr<SDL2pp::Texture> background = resource_pool.get_background();
  if (background) {
    renderer.Copy(*background,
                  SDL2pp::Rect(0, 0, background->GetWidth(),
                               background->GetHeight()),  // Size
                  SDL2pp::Rect(0, 0, renderer.GetOutputWidth(),
                               renderer.GetOutputHeight()),  // Destination
                  0.0,                                       // don't rotate
                  SDL2pp::NullOpt,  // rotation center - not needed
                  SDL_FLIP_NONE);   // horizontal flip
  } else {
    throw std::runtime_error("No existe el background");
  }
}

void WorldView::render_water() {
  int water_w = convert_meters_to_pixels_x(WATER_WIDTH);
  int water_h = convert_meters_to_pixels_x(WATER_HEIGHT);
  int water_center_x = convert_meters_to_pixels_x(WATER_CENTER_X);
  int water_center_y = convert_meters_to_pixels_y(WATER_CENTER_Y);
  int water_x = water_center_x - water_w / 2 - camera.get_x();
  int water_y = water_center_y - water_h / 2 - camera.get_y();

  renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
  renderer.SetDrawColor(SDL2pp::Color(30, 100, 250, 160));
  renderer.FillRect(SDL2pp::Rect(water_x, water_y, water_w, water_h));

  // Línea de superficie más clara
  renderer.SetDrawColor(SDL2pp::Color(80, 160, 255, 200));
  renderer.DrawLine(water_x, water_y, water_x + water_w, water_y);

  renderer.SetDrawBlendMode(SDL_BLENDMODE_NONE);
}

// void WorldView::render_text(const WormData &worm_data, const GameState &game_state) {
//   SDL2pp::Font font(RESOURCES_PATH "/Vera.ttf", 12);

//   const std::string direction = worm_data.direction == LEFT ? "left" : "right";
//   const std::vector<std::string> lines = {
//       "Pos x: " + std::to_string(worm_data.pos_x),
//       "Pos y: " + std::to_string(worm_data.pos_y - WORM_HEIGHT),
//       "State: " + print_state(worm_data.state),
//       "Weapon: " + print_weapon_selected(worm_data.current_weapon),
//       "Direction: " + direction,
//       "Worm id: " + std::to_string(worm_data.id),
//       "Player id: " + std::to_string(game_state.current_turn_player_id),
//       "Time: " + std::to_string(game_state.turn_time_remaining) + "s",
//       "Post-attack grace: " + std::to_string(game_state.post_attack_grace_remaining) +
//           "s"};

//   const int margin = 12;
//   const int line_spacing = 8;
//   int y = margin;

//   int padding = 2;

//   renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
//   for (const auto &line : lines) {
//     SDL2pp::Texture text_texture(
//         renderer, font.RenderText_Blended(line, SDL_Color{255, 255, 255, 255}));
//     const int x = renderer.GetOutputWidth() - text_texture.GetWidth() - margin;

//     const int box_width = text_texture.GetWidth() + padding * 2;
//     const int box_height = text_texture.GetHeight() + padding * 2;
//     const SDL2pp::Rect box(x - padding, y - padding, box_width, box_height);
//     renderer.SetDrawColor(SDL2pp::Color(25, 25, 25, 150));
//     renderer.FillRect(box);

//     renderer.Copy(text_texture, SDL2pp::NullOpt,
//                   SDL2pp::Rect(x, y, text_texture.GetWidth(), text_texture.GetHeight()));
//     y += text_texture.GetHeight() + line_spacing;
//   }
// }

// void WorldView::render_final_text(PlayerFinalStatus status) {
//   SDL2pp::Font font(RESOURCES_PATH "/Vera.ttf", 32);

//   std::string text;
//   if (status == PlayerFinalStatus::WINNER) {
//     text = "YOU WIN!";
//   } else if (status == PlayerFinalStatus::LOSER) {
//     text = "YOU LOSE!";
//   } else if (status == PlayerFinalStatus::EARLY_EXIT) {
//     text = "EARLY GAME DISCONNECT";
//   }

//   const int OUTLINE = 1;
//   const int PAD = 16;

//   // Borde negro (la textura sale 2*OUTLINE más grande en cada dimensión)
//   font.SetOutline(OUTLINE);
//   SDL2pp::Texture outline_tex(renderer,
//                               font.RenderText_Blended(text, SDL_Color{0, 0, 0, 255}));

//   // Relleno blanco
//   font.SetOutline(0);
//   SDL2pp::Texture fill_tex(renderer,
//                            font.RenderText_Blended(text, SDL_Color{237, 215, 19, 255}));

//   int x = (renderer.GetOutputWidth() - outline_tex.GetWidth()) / 2;
//   int y = (renderer.GetOutputHeight() - outline_tex.GetHeight()) / 2;

//   // Panel oscuro semitransparente
//   renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
//   renderer.SetDrawColor(SDL2pp::Color(0, 0, 0, 150));
//   renderer.FillRect(SDL2pp::Rect(x - PAD, y - PAD, outline_tex.GetWidth() + 2 * PAD,
//                                  outline_tex.GetHeight() + 2 * PAD));
//   renderer.SetDrawBlendMode(SDL_BLENDMODE_NONE);

//   // Primero el borde, después el relleno centrado encima
//   renderer.Copy(outline_tex, SDL2pp::NullOpt,
//                 SDL2pp::Rect(x, y, outline_tex.GetWidth(), outline_tex.GetHeight()));
//   renderer.Copy(
//       fill_tex, SDL2pp::NullOpt,
//       SDL2pp::Rect(x + OUTLINE, y + OUTLINE, fill_tex.GetWidth(), fill_tex.GetHeight()));
// }

// void WorldView::render_charge_bar(uint8_t worm_id, float charge, float max_charge) {
//   auto it = worms.find(worm_id);
//   if (it == worms.end())
//     return;

//   Worm &worm = it->second;

//   const int BAR_WIDTH = 40;
//   const int BAR_HEIGHT = 6;
//   int bar_x =
//       worm.get_pos_x() - camera.get_x() + (worm.get_width() / 2) - (BAR_WIDTH / 2);
//   int bar_y = worm.get_pos_y() - camera.get_y() - 14;

//   float ratio = charge / max_charge;

//   // Fondo gris
//   renderer.SetDrawColor(SDL2pp::Color(60, 60, 60, 200));
//   renderer.FillRect(SDL2pp::Rect(bar_x, bar_y, BAR_WIDTH, BAR_HEIGHT));

//   // Relleno: verde -> amarillo -> rojo según carga
//   int fill_width = static_cast<int>(BAR_WIDTH * ratio);
//   if (fill_width > 0) {
//     Uint8 r = static_cast<Uint8>(255 * ratio);
//     Uint8 g = static_cast<Uint8>(255 * (1.0f - ratio));
//     renderer.SetDrawColor(SDL2pp::Color(r, g, 0, 255));
//     renderer.FillRect(SDL2pp::Rect(bar_x, bar_y, fill_width, BAR_HEIGHT));
//   }

//   // Borde blanco
//   renderer.SetDrawColor(SDL2pp::Color(255, 255, 255, 255));
//   renderer.DrawRect(SDL2pp::Rect(bar_x, bar_y, BAR_WIDTH, BAR_HEIGHT));
// }

// void WorldView::render_weapon_grid() {
//   const int box_size = 48;
//   const int box_gap = 8;
//   const int left_margin = 12;
//   const int top_margin = 12;

//   renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
//   for (int i = 0; i < 3; ++i) {
//     const int x = left_margin + i * (box_size + box_gap);
//     const SDL2pp::Rect box(x, top_margin, box_size, box_size);
//     renderer.SetDrawColor(SDL2pp::Color(30, 30, 30, 175));
//     renderer.FillRect(box);
//     renderer.SetDrawColor(SDL2pp::Color(185, 185, 185, 255));
//     renderer.DrawRect(box);
//   }
//   renderer.SetDrawBlendMode(SDL_BLENDMODE_NONE);
// }

// void WorldView::render_turn_timer(float time_remaining) {
//   SDL2pp::Font font(RESOURCES_PATH "/Vera.ttf", 16);
//   std::ostringstream timer_text;
//   timer_text << std::fixed << std::setprecision(2) << time_remaining << " s";

//   SDL2pp::Texture text_texture(
//       renderer, font.RenderText_Blended(timer_text.str(), SDL_Color{255, 255, 255, 255}));

//   const int padding = 8;
//   const int margin = 12;
//   const int box_width = text_texture.GetWidth() + padding * 2;
//   const int box_height = text_texture.GetHeight() + padding * 2;
//   const int x = margin;
//   const int y = renderer.GetOutputHeight() - box_height - margin;
//   const SDL2pp::Rect box(x, y, box_width, box_height);

//   renderer.SetDrawColor(SDL2pp::Color(25, 25, 25, 230));
//   renderer.FillRect(box);
//   renderer.SetDrawColor(SDL2pp::Color(145, 145, 145, 255));
//   renderer.DrawRect(box);
//   renderer.Copy(text_texture, SDL2pp::NullOpt,
//                 SDL2pp::Rect(x + padding, y + padding, text_texture.GetWidth(),
//                              text_texture.GetHeight()));
// }

// void WorldView::render_post_attack_grace_timer(float time_remaining) {
//   SDL2pp::Font font(RESOURCES_PATH "/Vera.ttf", 12);
//   SDL2pp::Font turn_timer_font(RESOURCES_PATH "/Vera.ttf", 16);
//   std::ostringstream timer_text;
//   timer_text << std::fixed << std::setprecision(2)
//              << (time_remaining > 0.0f ? time_remaining : 0.0f) << " s";

//   SDL2pp::Texture text_texture(
//       renderer, font.RenderText_Blended(timer_text.str(), SDL_Color{190, 190, 190, 255}));

//   const int padding = 8;
//   const int margin = 12;
//   const int gap = 4;
//   const int box_width = text_texture.GetWidth() + padding * 2;
//   const int box_height = text_texture.GetHeight() + padding * 2;
//   const int x = margin;
//   const int turn_timer_box_height = turn_timer_font.GetHeight() + padding * 2;
//   const int turn_timer_y = renderer.GetOutputHeight() - turn_timer_box_height - margin;
//   const int y = turn_timer_y - box_height - gap;
//   const SDL2pp::Rect box(x, y, box_width, box_height);

//   renderer.SetDrawColor(SDL2pp::Color(25, 25, 25, 230));
//   renderer.FillRect(box);
//   renderer.SetDrawColor(SDL2pp::Color(145, 145, 145, 255));
//   renderer.DrawRect(box);
//   renderer.Copy(text_texture, SDL2pp::NullOpt,
//                 SDL2pp::Rect(x + padding, y + padding, text_texture.GetWidth(),
//                              text_texture.GetHeight()));
// }

// std::string WorldView::print_state(WormState state) {
//   switch (state) {
//     case IDLE:
//       return "idle";
//     case MOVING:
//       return "running";
//     case JUMPING:
//       return "jumping";
//     case AIMING:
//       return "aiming";
//     case CHARGING_ATTACK:
//       return "charging";
//     case ATTACKING:
//       return "attacking";
//     default:
//       return "unknown";
//   }
// }

// std::string WorldView::print_weapon_selected(WeaponType weapon) {
//   switch (weapon) {
//     case BAZOOKA:
//       return "bazooka";
//     case BAT:
//       return "baseball bat";
//     case GRENADE:
//       return "grenade";
//     default:
//       return "unknown";
//   }
// }

Worm &WorldView::get_worm(uint8_t worm_id) {
  auto it = worms.find(worm_id);
  if (it == worms.end()) {
    throw std::runtime_error("Worm with ID " + std::to_string(worm_id) + " not found.");
  }
  return it->second;
}
