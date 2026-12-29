#ifndef PLAYER_H
#define PLAYER_H

#include <map>
#include <list>
#include <cstdint>

#include "../../common/game_constants.h"

class WormBody;

class Player {
 private:
  uint8_t player_id;
  TeamColor team_color;
  std::map<uint8_t, WormBody *> worms = {};
  std::list<uint8_t> worm_ids = {};
  std::map<uint8_t, WormBody *>::iterator current_worm_it;

 public:
  explicit Player(uint8_t player_id, TeamColor team_color);

  // Añade worm a la lista de gusanos del jugador y si es el primer gusano,
  // lo establece como el gusano actual.
  void add_worm(WormBody *worm);

  // Actualiza todos los gusanos del jugador, si un gusano murio lo elimina de su lista.
  void update_worms(float dt);

  // Avanza al siguiente gusano vivo en la rotación de gusanos.
  void advance_worm();

  // Devuelve true si el jugador no tiene gusanos vivos, false en caso contrario.
  bool has_lost() const;

  uint8_t get_player_id() const;
  TeamColor get_team_color() const;
  WormBody *get_current_worm() const;
};

#endif
