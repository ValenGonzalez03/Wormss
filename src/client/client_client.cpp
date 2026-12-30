#include "client_client.h"

#include <list>
#include <algorithm>
#include <cstdlib>
#include <stdexcept>
#include <utility>

#include "../common/commands/create_game.h"
#include "../common/commands/join_game.h"
#include "../common/commands/jump.h"
#include "../common/commands/start_aiming.h"
#include "../common/commands/start_game.h"
#include "../common/commands/start_moving.h"
#include "../common/commands/stop_aiming.h"
#include "../common/commands/stop_moving.h"
#include "../common/commands/charging_attack.h"
#include "../common/commands/attacking.h"
#include "../common/commands/stop_game.h"
#include "../common/commands/change_weapon.h"
#include "../common/game_constants.h"
#include <SDL2/SDL_mixer.h>

using SDL2pp::Renderer;
using SDL2pp::SDL;
using SDL2pp::SDLMixer;
using SDL2pp::SDLTTF;
using SDL2pp::Texture;

#define FPS 60.0

Client::Client(ClientProtocol &&prot, uint8_t player_id) :
    prot(std::move(prot)), receiver_queue(), sender_queue(),
    receiver(this->prot, receiver_queue, keep_playing),
    sender(this->prot, sender_queue, keep_playing), player_id(player_id),
    view(this->player_id), last_game_state() {}

void Client::start_threads() {
  sender.start();
  receiver.start();
}

void Client::join_threads() {
  sender.join();
  receiver.join();
}

int Client::run() {
  try {
    // Initialize SDL library
    SDL2pp::SDL sdl(SDL_INIT_AUDIO | SDL_INIT_VIDEO);

    // Initialize SDL_ttf library
    SDLTTF ttf;
    struct FontCacheCleanup {
      InterfaceView &interface_view;
      ~FontCacheCleanup() { interface_view.clear_font_cache(); }
    } font_cache_cleanup{view.interface_view};

    // Initialize SDLMIXER library
    SDLMixer mixer;
    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) < 0) {
      throw std::runtime_error("SDL_mixer could not initialize!");
    }

    // INICIALIZO LA RESOURCE POOL (LAS TEXTURAS, MUSICA, ETC)
    view.resource_pool.initialize();
    view.resource_pool.play_music();

    // INICIALIZACION DEL MUNDO
    // ---------------------------------------------------------------------------
    // ---------------------------------------------------------------------------
    recv_world();

    start_threads();

    // Esto claramente es una mala solucion pero por ahora sirve
    last_game_state = receiver_queue.pop();
    cache_initial_team_health(last_game_state);
    std::cout << "Cantidad worms: "
              << static_cast<int>(last_game_state.get_worms().size()) << std::endl;
    for (auto worm_data : last_game_state.get_worms()) {
      view.world_view.add_worm(
          worm_data.second, last_game_state.player_colors.at(worm_data.second.player_id));
    }
    prot.send_client_ready();

    // ---------------------------------------------------------------------------
    // ---------------------------------------------------------------------------
    // INICIALIZACION DEL MUNDO

    ConstantRateLoop rate_loop(std::chrono::duration<float>(static_cast<float>(1 / FPS)),
                               [this] { return execute_frame(); });
    rate_loop.loop();  // Ejecuta execute_frame en cada iteracion
  } catch (const std::exception &e) {
    std::cerr << "Ha ocurrido un error: " << e.what() << '\n';
  }

  return 0;
}

void Client::recv_world() {
  bool was_closed = false;

  std::string world_name =
      prot.recv_string(&was_closed);  // Por ahora no se hace nada con el nombre
  std::string background_name = prot.recv_string(&was_closed);
  view.world_view.set_background(background_name);

  uint8_t beams_number = prot.recv_byte(&was_closed);
  // int beams_number = prot.recv_beams_number(&was_closed);

  std::cout << "Nombre mundo: " << world_name
            << ", Cantidad vigas: " << static_cast<int>(beams_number) << std::endl;
  for (int i = 0; i < beams_number; i++) {
    BeamAttr beam_attr = prot.recv_beam(&was_closed);

    if (beam_attr.width == 6.0f || beam_attr.width == 3.0f) {
      view.world_view.add_beam(beam_attr.pos_x, beam_attr.pos_y, beam_attr.width,
                               BEAM_HEIGHT, beam_attr.angle);
    } else {
      std::cout << "Error tamanio viga" << std::endl;
    }
  }
}

void Client::manage_end_of_game() {
  GameState game_state = GameState();
  receiver_queue.pop_last_one(
      game_state);  // Para vaciar la queue y que no quede un game_state mas

  bool was_closed = false;
  auto finish_byte = prot.recv_byte(&was_closed);

  PlayerFinalStatus status = static_cast<PlayerFinalStatus>(finish_byte);
  view.interface_view.render_final_text(status);
  view.renderer.Present();
  SDL_Delay(5000);  // Muestra el mensaje final por 5 segundos
}

bool Client::execute_frame() {
  // Timing: calculate difference between this and previous frame
  // in milliseconds
  unsigned int frame_ticks = SDL_GetTicks();
  // unsigned int frame_delta = frame_ticks - state.prev_ticks;
  // state.prev_ticks = frame_ticks;


  // EVENT LOOP
  // ---------------------------------------------------------------------------
  // ---------------------------------------------------------------------------
  SDL_Event event;

  if (execute_event(event))  // Si execute_event devuelve true, se
    return true;             // quiere cerrar el juego
  // ---------------------------------------------------------------------------
  // ---------------------------------------------------------------------------
  // EVENT LOOP


  // TRY-POP DE LA RECEIVER QUEUE
  // ---------------------------------------------------------------------------
  // ---------------------------------------------------------------------------
  GameState game_state = GameState();

  try {
    bool was_received = receiver_queue.pop_last_one(game_state);

    // Si no pudo recibir el game_state se queda con el ultimo game_state
    // popeado, en caso contrario utiliza el nuevo.
    if (!was_received) {
      game_state = last_game_state;
    } else {
      last_game_state = game_state;
    }
  } catch (const std::exception &e) {
    std::cerr << e.what();
  }

  if (game_state.game_finished) {
    std::cout << "El juego ha terminado" << std::endl;

    manage_end_of_game();

    handle_quit_game();
    // prot.close_socket();
    // sender_queue.close();
    return true;  // Se cierra el juego
  }
  // ---------------------------------------------------------------------------
  // ---------------------------------------------------------------------------
  // TRY-POP DE LA RECEIVER QUEUE


  // UPDATE ESTADO DEL JUEGO
  // ---------------------------------------------------------------------------
  // ---------------------------------------------------------------------------
  if (is_charging_attack) {
    charge_power = std::min(charge_power + CHARGE_RATE, MAX_CHARGE);
  }
  view.world_view.update(game_state, frame_ticks);
  // ---------------------------------------------------------------------------
  // ---------------------------------------------------------------------------
  // UPDATE ESTADO DEL JUEGO


  // RENDER DE TEXTURAS
  // ---------------------------------------------------------------------------
  // ---------------------------------------------------------------------------
  view.renderer.Clear();
  view.world_view.render(frame_ticks);
  const InterfaceState interface_state = make_interface_state(game_state);
  view.interface_view.render(interface_state);

  // Show rendered frame
  view.renderer.Present();
  // ---------------------------------------------------------------------------
  // ---------------------------------------------------------------------------
  // RENDER DE TEXTURAS


  return false;
}

InterfaceState Client::make_interface_state(const GameState &game_state) {
  InterfaceState state;
  state.turn_time_remaining = game_state.turn_time_remaining;
  state.post_attack_grace_remaining = game_state.post_attack_grace_remaining;
  state.is_players_turn = game_state.current_turn_player_id == player_id;

  std::map<uint8_t, uint64_t> current_team_health;
  for (const auto &[_, worm_data] : game_state.worms_list) {
    if (team_health_baselines.find(worm_data.player_id) == team_health_baselines.end()) {
      throw std::runtime_error("Worm belongs to an unknown team");
    }
    current_team_health[worm_data.player_id] +=
        static_cast<uint64_t>(std::max(worm_data.health, int32_t{0}));
  }

  for (const auto &[team_id, baseline] : team_health_baselines) {
    const auto current_health = current_team_health.find(team_id);
    if (current_health == current_team_health.end()) {
      continue;
    }
    const float ratio =
        baseline.initial_health == 0
            ? 0.0f
            : static_cast<float>(static_cast<double>(current_health->second) /
                                 static_cast<double>(baseline.initial_health));
    state.team_health_bars.push_back(
        TeamHealthBarState{team_id, baseline.color, std::clamp(ratio, 0.0f, 1.0f)});
  }
  std::stable_sort(state.team_health_bars.begin(), state.team_health_bars.end(),
                   [](const TeamHealthBarState &left, const TeamHealthBarState &right) {
                     if (left.health_ratio != right.health_ratio) {
                       return left.health_ratio > right.health_ratio;
                     }
                     return left.player_id < right.player_id;
                   });

  const auto worm_it = game_state.worms_list.find(game_state.current_turn_worm_id);
  if (worm_it == game_state.worms_list.end()) {
    return state;
  }

  const WormData &worm_data = worm_it->second;
  state.current_weapon = worm_data.current_weapon;

  if (std::getenv("DEBUG") != nullptr) {
    state.debug = InterfaceDebugState{worm_data.pos_x,
                                      worm_data.pos_y,
                                      worm_data.state,
                                      worm_data.current_weapon,
                                      worm_data.direction,
                                      worm_data.id,
                                      game_state.current_turn_player_id};
  }

  if (is_charging_attack && state.is_players_turn) {
    const Worm &worm = view.world_view.get_worm(game_state.current_turn_worm_id);
    state.charge_bar =
        ChargeBarState{worm.get_pos_x() + worm.get_width() / 2 - view.camera.get_x(),
                       worm.get_pos_y() - view.camera.get_y(), charge_power / MAX_CHARGE};
  }

  return state;
}

void Client::cache_initial_team_health(const GameState &game_state) {
  team_health_baselines.clear();
  for (const auto &[team_id, color] : game_state.player_colors) {
    team_health_baselines.emplace(team_id, TeamHealthBaseline{color, 0});
  }

  for (const auto &[_, worm_data] : game_state.worms_list) {
    const auto baseline = team_health_baselines.find(worm_data.player_id);
    if (baseline == team_health_baselines.end()) {
      throw std::runtime_error("Initial worm belongs to an unknown team");
    }
    if (worm_data.health > 0) {
      baseline->second.initial_health += static_cast<uint64_t>(worm_data.health);
    }
  }

  for (const auto &[team_id, baseline] : team_health_baselines) {
    if (baseline.initial_health == 0) {
      throw std::runtime_error("Team has no initial health: " + std::to_string(team_id));
    }
  }
}

bool Client::execute_event(SDL_Event &event) {
  auto worm_client = last_game_state.get_worms()[last_game_state.current_turn_worm_id];
  while (SDL_PollEvent(&event)) {
    WeaponType w_type;
    if (event.type == SDL_QUIT) {  // Cierra el juego
      handle_quit_game();
      return true;
    } else if (event.type == SDL_MOUSEMOTION) {  // Mouse en movimiento
      int mouse_x;
      int mouse_y;
      SDL_GetMouseState(&mouse_x, &mouse_y);
      view.camera.check_mouse_position(mouse_x, mouse_y);
    } else if (event.type == SDL_KEYDOWN) {  // Aprieta una tecla
      int key_mov_dir;
      int key_aim_dir;
      switch (event.key.keysym.sym) {
        case SDLK_ESCAPE:
          handle_stop_game();
          break;
        case SDLK_q:
          handle_quit_game();
          return true;
          break;
        case SDLK_RIGHT:
        case SDLK_LEFT:
          mov_keys_pressed.insert(event.key.keysym.sym);

          key_mov_dir = (event.key.keysym.sym == SDLK_RIGHT ? RIGHT : LEFT);
          handle_start_moving(key_mov_dir);
          break;
        case SDLK_RETURN:
          if (worm_client.state != JUMPING)
            handle_jump_forward(worm_client.direction, JUMP_FORWARD);
          break;
        case SDLK_BACKSPACE:
          if (worm_client.state != JUMPING)
            handle_jump_backward(worm_client.direction, JUMP_BACKWARD);
          break;
        case SDLK_UP:
        case SDLK_DOWN:
          aim_keys_pressed.insert(event.key.keysym.sym);

          key_aim_dir = (event.key.keysym.sym == SDLK_UP ? UP : DOWN);
          handle_start_aiming(key_aim_dir);
          break;
        case SDLK_SPACE:
          if (event.key.repeat)
            break;
          w_type = worm_client.current_weapon;
          if (w_type == BAZOOKA || w_type == GRENADE) {
            is_charging_attack = true;
            charge_power = 0.0f;
            handle_charging_attack();
          } else {
            handle_attacking(0.0f);
          }
          break;
        case SDLK_1:
          handle_change_weapon(BAZOOKA);
          break;
        case SDLK_2:
          handle_change_weapon(BAT);
          break;
        case SDLK_3:
          handle_change_weapon(GRENADE);
          break;
        case SDLK_y:
          view.resource_pool.turn_music_volume_down();
          break;
        case SDLK_u:
          view.resource_pool.turn_music_volume_up();
          break;
        case SDLK_c:
          view.camera.alternate_camera_type();
          break;
      }
    } else if (event.type == SDL_KEYUP) {  // Suelta una tecla
      switch (event.key.keysym.sym) {
        case SDLK_RIGHT:
        case SDLK_LEFT:
          mov_keys_pressed.erase(event.key.keysym.sym);
          if (mov_keys_pressed.empty()) {
            handle_stop_moving();
          }
          break;
        case SDLK_RETURN:
        case SDLK_BACKSPACE:
          // state.is_jumping = false;
          break;
        case SDLK_UP:
        case SDLK_DOWN:
          aim_keys_pressed.erase(event.key.keysym.sym);
          if (aim_keys_pressed.empty()) {
            handle_stop_aiming();
          }
          break;
        case SDLK_SPACE:
          if (is_charging_attack) {
            handle_attacking(charge_power / MAX_CHARGE);
            is_charging_attack = false;
            charge_power = 0.0f;
          }
          break;
      }
    }
  }
  return false;
}

void Client::handle_start_moving(int direction) {
  std::shared_ptr<StartMoving> cmd = std::make_shared<StartMoving>(player_id, direction);
  sender_queue.try_push(cmd);
}

void Client::handle_stop_moving() {
  std::shared_ptr<StopMoving> cmd = std::make_shared<StopMoving>(player_id);
  sender_queue.try_push(cmd);
}

void Client::handle_jump_forward(uint8_t worm_dir, uint8_t jump_type) {
  std::shared_ptr<Jump> cmd = std::make_shared<Jump>(player_id, worm_dir, jump_type);
  sender_queue.try_push(cmd);
}

void Client::handle_jump_backward(uint8_t worm_dir, uint8_t jump_type) {
  int jump_direction = (worm_dir == LEFT ? RIGHT : LEFT);  // Calculo la direccion opuesta
  std::shared_ptr<Jump> cmd =
      std::make_shared<Jump>(player_id, jump_direction, jump_type);
  sender_queue.try_push(cmd);
}

void Client::handle_start_aiming(int direction) {
  std::shared_ptr<StartAiming> cmd = std::make_shared<StartAiming>(player_id, direction);
  sender_queue.try_push(cmd);
}

void Client::handle_stop_aiming() {
  std::shared_ptr<StopAiming> cmd = std::make_shared<StopAiming>(player_id);
  sender_queue.try_push(cmd);
}

void Client::handle_charging_attack() {
  std::shared_ptr<ChargingAttack> cmd = std::make_shared<ChargingAttack>(player_id);
  sender_queue.try_push(cmd);
}

void Client::handle_attacking(float charge_intensity) {
  std::shared_ptr<Attacking> cmd =
      std::make_shared<Attacking>(player_id, charge_intensity);
  sender_queue.try_push(cmd);
}

void Client::handle_change_weapon(uint8_t weapon_type) {
  std::shared_ptr<ChangeWeapon> cmd =
      std::make_shared<ChangeWeapon>(player_id, weapon_type);
  sender_queue.try_push(cmd);
}

void Client::handle_stop_game() {
  std::shared_ptr<StopGame> cmd = std::make_shared<StopGame>(player_id);
  sender_queue.try_push(cmd);
}

void Client::handle_quit_game() {
  keep_playing = false;
  sender_queue.close();
  receiver_queue.close();
  prot.close_socket();
}
