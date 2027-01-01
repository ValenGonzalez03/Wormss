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
    beam_texture = resource_pool.get_texture(LONG_BEAM);
  } else {
    beam_texture = resource_pool.get_texture(SHORT_BEAM);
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

void WorldView::add_worm(const WormData &data, TeamColor team_color) {
  float width = WORM_WIDTH;
  float heigth = WORM_HEIGHT;

  int pos_x_px = convert_meters_to_pixels_x(data.pos_x - width / 2);
  int pos_y_px = convert_meters_to_pixels_y(data.pos_y + heigth / 2);
  int width_px = convert_meters_to_pixels_x(width);
  int heigth_px = convert_meters_to_pixels_x(heigth);

  Worm worm(data.id, data.player_id, data.health, pos_x_px, pos_y_px, width_px, heigth_px,
            data.aim_angle, data.direction, team_color, data.state, data.jump_phase,
            data.jump_type, renderer, resource_pool);
  worms.insert({worm.get_id(), worm});
}

Explodable WorldView::add_explodable(ExplodableData data) {
  SDL2pp::Texture *explodable_texture;
  switch (data.type) {
    case MISSILE_BODY:
      explodable_texture = resource_pool.get_texture(MISSILE)[8];
      break;
    case GRENADE_BODY:
      explodable_texture = resource_pool.get_texture(GRENADE_TX)[0];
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
    case MISSILE_BODY:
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
        const TeamColor team_color =
            game_state.player_colors.at(it_worm_data->second.player_id);
        pair_worm.second.update(it_worm_data->second, team_color);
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

Worm &WorldView::get_worm(uint8_t worm_id) {
  auto it = worms.find(worm_id);
  if (it == worms.end()) {
    throw std::runtime_error("Worm with ID " + std::to_string(worm_id) + " not found.");
  }
  return it->second;
}
