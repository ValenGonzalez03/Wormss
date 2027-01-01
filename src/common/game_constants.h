#ifndef GAME_CONSTANTS_H_
#define GAME_CONSTANTS_H_

#include <cstdint>
#include <vector>

#define WORLD_WIDTH 50.0f   // En metros (Equivale a 1250 pixeles)
#define WORLD_HEIGHT 30.0f  // En metros (Equivale a 750 pixeles)

#define WORM_WIDTH 0.8f   // En metros (Equivale a 20 pixeles)
#define WORM_HEIGHT 1.0f  // En metros (Equivale a 25 pixeles)

#define BEAM_HEIGHT 0.85f  // En metros (Equivale a 21,25 pixeles)

#define MISSILE_WIDTH 1.0f   // En metros (Equivale a 25 pixeles)
#define MISSILE_HEIGHT 0.8f  // En metros (Equivale a 20 pixeles)

#define GRENADE_WIDTH 0.6f   // En metros (Equivale a 15 pixeles)
#define GRENADE_HEIGHT 0.8f  // En metros (Equivale a 20 pixeles)

#define WATER_WIDTH (2 * WORLD_WIDTH)
#define WATER_HEIGHT (WORLD_HEIGHT * 0.1)
#define WATER_CENTER_X (WORLD_WIDTH / 2)
#define WATER_CENTER_Y (WORLD_HEIGHT * 0.1 / 2)

#define LEFT 0
#define RIGHT 1
#define UP 2
#define DOWN 3

#define JUMP_FORWARD 0
#define JUMP_BACKWARD 1


// Estado al finalizar la partida que dictamina la situación para cada jugador.
// Enviado desde el servidor al cliente.
enum PlayerFinalStatus : uint8_t { WINNER = 0, LOSER = 1, EARLY_EXIT = 2 };

enum WormState : uint8_t { IDLE, MOVING, JUMPING, AIMING, CHARGING_ATTACK, ATTACKING };

enum class JumpPhase : uint8_t { NONE, TAKEOFF, RISING, FALLING, LANDING };

enum WeaponType : uint8_t { NONE, BAZOOKA, BAT, GRENADE };

enum class TeamColor : uint8_t { BLUE, RED, GREEN, YELLOW, PURPLE, ORANGE, CYAN, PINK };

enum BODY_TYPES : uint8_t {
  WORM = 0,
  WATER = 1,
  BEAM = 2,
  MISSILE_BODY = 3,
  GRENADE_BODY = 4
};

// Atributos de un gusano generados por el servidor y enviados, por medio del GameState,
// al cliente para que este pueda renderizarlo.
struct WormAttr {
  uint8_t id;
  uint8_t player_id;
  int32_t health;
  float pos_x;  // En metros
  float pos_y;  // En metros
  uint8_t direction;
  WormState state;
  JumpPhase jump_phase;
  uint8_t jump_type;
  WeaponType current_weapon;
  float aim_angle;  // En radianes
};

// Atributos de una viga generados por el servidor y enviados, por medio del GameState,
// al cliente para que este pueda renderizarla.
struct BeamAttr {
  float pos_x;  // En metros
  float pos_y;  // En metros
  float angle;  // En radianes
  float width;  // En metros
};

// Atributos de un Explodable (misil o granada) generados por el servidor y enviados,
// por medio del GameState, al cliente para que este pueda renderizarlo.
struct ExplodableAttr {
  uint8_t id;
  BODY_TYPES type;
  float pos_x;  // En metros
  float pos_y;  // En metros
  float angle;  // En radianes
  uint8_t direction;
};

// Atributos de una explosión generados por el servidor y enviados, por medio del GameState,
// al cliente para que este pueda renderizarla.
struct ExplosionAttr {
  float pos_x;
  float pos_y;
  float radius;
  std::vector<float> ray_fractions;
};

#define NUM_RAYS 16


#endif
