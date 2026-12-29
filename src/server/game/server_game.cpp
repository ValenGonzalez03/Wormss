#include "server_game.h"
#include "game_config.h"
#include "../../common/game_state.h"
#include "../bodies/worm_body.h"
#include "../world/trajectory_missile_callback.h"
#include "../world/baseball_bat_callback.h"
#include "box2d/box2d.h"

#include <array>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

constexpr std::array<TeamColor, 8> TEAM_COLOR_PALETTE = {
    TeamColor::BLUE,   TeamColor::RED,    TeamColor::GREEN, TeamColor::YELLOW,
    TeamColor::PURPLE, TeamColor::ORANGE, TeamColor::CYAN,  TeamColor::PINK};

}  // namespace

Game::Game(const World& world, const GameConfig& config) :
    world(world, config), turn_manager(&players, config.turns),
    simulation_config(config.simulation) {}

void Game::charge_world() {
  int i = 0;
  if (simulation_config.worms_per_team == 0) {
    throw std::runtime_error("worms_per_team must be greater than zero");
  }
  std::vector<std::vector<float>> spawn_points = world.get_spawn_points();
  if (!players.empty() && spawn_points.empty()) {
    throw std::runtime_error("Cannot spawn worms: world has no spawn points");
  }
  const size_t total_worms =
      players.size() * static_cast<size_t>(simulation_config.worms_per_team);
  if (total_worms > 256) {
    throw std::runtime_error("Total worm count exceeds the supported id range");
  }
  int worm_id_counter = 0;
  for (auto& [_, player] : players) {
    for (uint32_t worm_index = 0; worm_index < simulation_config.worms_per_team;
         ++worm_index) {
      const auto& spawn = spawn_points[i % spawn_points.size()];
      auto worm = world.create_worm(static_cast<uint8_t>(worm_id_counter++),
                                    player.get_player_id(), spawn[0], spawn[1]);
      player.add_worm(worm);
      std::cout << "[CLIENT-MAN-THREAD]: Worm of id: " << static_cast<int>(worm->get_id())
                << " created.\n";
      ++i;
    }
  }
  world.create_water();

  turn_manager.assign_first_player();
}

void Game::add_player(const uint8_t& player_id) {
  const TeamColor color =
      TEAM_COLOR_PALETTE[next_team_color_index % TEAM_COLOR_PALETTE.size()];
  const bool inserted = players.emplace(player_id, Player(player_id, color)).second;
  if (inserted) {
    ++next_team_color_index;
  }
  // players[player_id] = player;
}

void Game::delete_player(const uint8_t& player_id) { players.erase(player_id); }

World* Game::get_world() { return &world; }

void Game::update() {
  auto now = std::chrono::steady_clock::now();
  float dt = std::chrono::duration<float>(now - last_tick).count();
  last_tick = now;

  update_players(dt);

  world.update_explodables();
  world.update_explosions();

  update_turn(dt);

  world.step(1.0f / simulation_config.fps, VEL_ITERATIONS, POS_ITERATIONS);

  check_game_finished();
}

void Game::update_players(float dt) {
  for (auto it = players.begin(); it != players.end();) {
    Player& player = it->second;
    if (player.has_lost()) {
      if (turn_manager.get_current_player().get_player_id() == player.get_player_id()) {
        turn_manager.advance_full_turn();
      }
      std::cout << "[GAME-THREAD]: Jugador " << static_cast<int>(player.get_player_id())
                << " eliminado del juego." << std::endl;
      it = players.erase(it);
    } else {
      player.update_worms(dt);
      ++it;
    }
  }
  // for (auto& [_, player] : players) {
  //   if (player.has_lost()) {
  //     if (turn_manager.get_current_player().get_player_id() == player.get_player_id()) {
  //       turn_manager.advance_full_turn();
  //     }
  //     delete_player(player.get_player_id());
  //     std::cout << "[GAME-THREAD]: Jugador " << static_cast<int>(player.get_player_id())
  //           << " eliminado del juego." << std::endl;
  //   } else {
  //     player.update_worms(dt);
  //   }
  // }
}

void Game::update_turn(float dt) {
  turn_manager.update(dt);

  if (turn_manager.ended_his_turn() && world.are_all_bodies_at_rest()) {
    world.apply_pending_damage_to_worms();
    turn_manager.advance_full_turn();
  }
}

void Game::check_game_finished() {
  if (players.size() == 1) {
    game_finished = true;
    winner = &(players.begin()->second);
  }
}

void Game::move(const uint8_t& player_id, const uint8_t& direction) {
  if (!turn_manager.can_play_in_turn(player_id)) {
    return;
  }
  auto player = turn_manager.get_current_player();
  WormBody* worm = player.get_current_worm();

  worm->start_moving(direction);
}

void Game::stop_moving(const uint8_t& player_id) {
  if (!turn_manager.can_play_in_turn(player_id)) {
    return;
  }
  auto player = turn_manager.get_current_player();
  WormBody* worm = player.get_current_worm();

  worm->stop_moving();
}

void Game::jump(const uint8_t& player_id, const uint8_t& direction,
                const uint8_t& jump_type) {
  if (!turn_manager.can_play_in_turn(player_id)) {
    return;
  }
  auto player = turn_manager.get_current_player();
  WormBody* worm = player.get_current_worm();

  worm->jump(direction, jump_type);
}

void Game::aim(const uint8_t& player_id, const uint8_t& direction) {
  if (!turn_manager.can_play_in_turn(player_id)) {
    return;
  }
  auto player = turn_manager.get_current_player();
  WormBody* worm = player.get_current_worm();

  worm->start_aiming(direction);
}

void Game::stop_aiming(const uint8_t& player_id) {
  if (!turn_manager.can_play_in_turn(player_id)) {
    return;
  }
  auto player = turn_manager.get_current_player();
  WormBody* worm = player.get_current_worm();

  worm->stop_aiming();
}

void Game::change_weapon(const uint8_t& player_id, const uint8_t& weapon_type) {
  if (!turn_manager.can_play_in_turn(player_id)) {
    return;
  }
  auto player = turn_manager.get_current_player();
  WormBody* worm = player.get_current_worm();

  worm->change_weapon(static_cast<WeaponType>(weapon_type));
}

void Game::set_worm_to_charge(const uint8_t& player_id) {
  if (!turn_manager.can_play_in_turn(player_id)) {
    return;
  }
  auto player = turn_manager.get_current_player();
  WormBody* worm = player.get_current_worm();

  worm->set_to_charge();
}

void Game::attack(const uint8_t& player_id, float charge_intensity) {
  if (!turn_manager.can_play_in_turn(player_id)) {
    return;
  }
  auto player = turn_manager.get_current_player();
  WormBody* worm = player.get_current_worm();

  if (worm->has_attacked_this_turn())
    return;

  ServerWeapon* weapon = worm->get_weapon_selected();
  weapon->attack(world, charge_intensity, projectiles_id_counter);

  worm->set_to_attack();

  turn_manager.on_attack();
}

GameState Game::create_state() {
  GameState game_state;
  if (game_finished) {
    game_state.game_finished = true;
    // game_state.set_game_finished();
  }

  if (turn_manager.are_players_remaining()) {
    Player current_player = turn_manager.get_current_player();
    game_state.current_turn_player_id = current_player.get_player_id();
    game_state.current_turn_worm_id = current_player.get_current_worm()->get_id();
    game_state.turn_time_remaining = turn_manager.get_time_remaining();
    game_state.post_attack_grace_remaining =
        turn_manager.get_post_attack_grace_remaining();
  }

  for (const auto& [player_id, player] : players) {
    game_state.player_colors.emplace(player_id, player.get_team_color());
  }

  auto worms_attr = world.get_worms_attr();
  for (const auto& attr : worms_attr) {
    game_state.add_worm(attr);
  }

  auto explodables_attr = world.get_explodables_attr();
  for (const auto& attr : explodables_attr) {
    game_state.add_explodable(attr);
  }

  auto explosions_attr = world.get_explosions_attr();
  for (const auto& attr : explosions_attr) {
    game_state.add_explosion(attr);
  }

  return game_state;
}

void Game::set_game_finished(const bool is_finished) { game_finished = is_finished; }

bool Game::is_game_finished() const { return game_finished; }

Player* Game::get_winner() { return winner; }
