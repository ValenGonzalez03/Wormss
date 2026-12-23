#ifndef SERVER_GAMES_HANDLER_H
#define SERVER_GAMES_HANDLER_H

#include <list>
#include <mutex>
#include <map>
#include <string>

#include "game_config.h"
#include "worlds_reader.h"

class GameManager;
class ServerReceiver;
class ServerSender;

class GamesHandler {
 private:
  std::mutex m;
  std::list<GameManager *> game_managers;
  int games_counter = 0;
  std::map<uint8_t, std::string> worlds_list;
  WorldsReader worlds_reader;
  // std::map<int, World> worlds;
  // std::vector<std::string> world_names;
  GameConfig games_config = GameConfig(std::string(RESOURCES_PATH) + "/game_config.yml");

 public:
  GamesHandler();

  GameManager *create_game(const uint8_t &player_id,
                           const uint8_t &world_id,    // NOLINT(runtime/references)
                           ServerSender &sender,       // NOLINT(runtime/references)
                           ServerReceiver &receiver);  // NOLINT(runtime/references)

  GameManager *join_game(const uint8_t &player_id,
                         const uint8_t &game_id,     // NOLINT(runtime/references)
                         ServerSender &sender,       // NOLINT(runtime/references)
                         ServerReceiver &receiver);  // NOLINT(runtime/references)

  GameManager *start_game(const uint8_t &player_id,
                          const uint8_t &game_id);  // NOLINT(runtime/references)

  void delete_game(const uint8_t &game_id);

  GameManager *get_game(const uint8_t &game_id) const;

  bool game_exist(uint8_t game_id);

  void reap_dead();

  std::map<uint8_t, std::string> get_worlds_list() const;

  ~GamesHandler();

  GamesHandler(const GamesHandler &) = delete;
  GamesHandler &operator=(const GamesHandler &) = delete;
};

#endif
