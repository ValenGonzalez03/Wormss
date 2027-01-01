#ifndef WORM_BODY_H
#define WORM_BODY_H

#include "body.h"
#include "../game/weapons/server_weapon.h"
#include "../game/game_config.h"
#include "../../common/game_constants.h"

#include <memory>

class WormBody : public Body {
 private:
  // Atributos fijos del gusano
  uint8_t player_id;
  int32_t health;
  WormConfig worm_config;
  BatConfig bat_config;
  float jump_vel_forward = 5;
  float jump_vel_backward = 5;

  std::unique_ptr<ServerWeapon> current_weapon;

  // Atributos de estado del gusano
  WormState state = IDLE;
  JumpPhase jump_phase = JumpPhase::NONE;
  uint8_t direction = RIGHT;
  uint8_t pending_jump_type = JUMP_FORWARD;
  float jump_takeoff_remaining = 0.0f;
  float jump_landing_remaining = 0.0f;

  uint8_t aim_direction = UP;
  float aiming_angle = 0;

  int num_foot_contacts = 0;
  int jump_timeout = 0;
  bool tracking_fall = false;
  float max_y_while_in_air = 0.0f;

  bool attacked_this_turn = false;
  float attacking_remaining = 0;

  bool took_damage_this_frame = false;

  bool dead = false;

  // --- Daño diferido ---
  // Daño acumulado durante el turno, se aplica al final en la fase de resolución.
  int pending_damage = 0;
  // Indica que el gusano cayó al agua o fuera del mapa y debe ser tratado como
  // fuera de juego, aunque su muerte aún no fue oficializada.
  bool submerged = false;

  // Atributos para manejar la explosion sobre un gusano
  bool hit_by_explosion = false;
  b2Vec2 impulse_dir = b2Vec2(0, 0);
  b2Vec2 apply_point = b2Vec2(0, 0);
  int num_ray_contacts = 0;
  float fraction_force = 2.0f;

  void apply_horizontal_impulse(float desired_vel);

  void apply_vertical_impulse(float jump_speed);

  void track_max_height();

 public:
  // explicit WormBody(b2World* world, float pos_x, float pos_y, uint8_t id);

  explicit WormBody(const BodyBasicData& basic_data, const BodyAdvData& adv_data,
                    uint8_t player_id, const GameConfig& game_config, b2World* world);

  void update(float dt);



  //////////////////////////////////////////////////////////////////////////////////////////////////
  ///////////////////////////////// METODOS DE CONTROL DEL GUSANO /////////////////////////////////

  void start_moving(const uint8_t& dir);
  void move_left();
  void move_right();
  void stop_moving();

  void jump(const uint8_t& dir, const uint8_t& jump_type);
  void jump_forward();
  void jump_backward();

  void start_aiming(const uint8_t& dir);
  void aim_up();
  void aim_down();
  void stop_aiming();

  void change_weapon(WeaponType weapon);

  void set_to_charge();
  void set_to_attack();

  ///////////////////////////////// METODOS DE CONTROL DE GUSANO /////////////////////////////////
  ///////////////////////////////////////////////////////////////////////////////////////////////



  ///////////////////////////////////////////////////////////////////////////////////////////////////
  ///////////////////////////////// METODOS DE ARMAS Y EXPLOSIONES /////////////////////////////////

  // Calcula la posicion de lanzamiento de un proyectil en base a la del gusano, aplicando corrimientos opcionales
  b2Vec2 calculate_projectile_launch_position(float proj_width, float proj_height,
                                              float offset_x = 0.0f,
                                              float offset_y = 0.0f);

  // Devuelve los atributos del proyectil a lanzar
  ExplodableAttr attack_projectile(b2Vec2 proj_pos, uint8_t proj_id);

  float explosion_intersect_value(float fraction) override;

  void update_explosion_ray_contact(const b2Vec2& point, const b2Vec2& center_expl,
                                    float fraction) override;

  BodyExplosionInfo get_explosion_info() override;

  void teleport(float pos_x, float pos_y);

  void take_damage(int amount) override;

  void check_for_fall_damage();

  ///////////////////////////////// METODOS DE ARMAS Y EXPLOSIONES /////////////////////////////////
  /////////////////////////////////////////////////////////////////////////////////////////////////



  /////////////////////////////////////////////////////////////////////////////////////////////
  ///////////////////////////////////////// GETTERS ///////////////////////////////////////////

  uint8_t get_player_id() const;

  int32_t get_health() const;

  BODY_TYPES get_type() override;

  WormState get_state();

  JumpPhase get_jump_phase() const;

  uint8_t get_jump_type() const;

  ServerWeapon* get_weapon_selected();

  uint8_t get_direction();

  float get_aiming_angle();

  bool is_dead() const;

  bool is_awake() const;

  bool has_taken_damage() const;

  void reset_damage_flag();

  bool has_attacked_this_turn() const;

  void reset_attack_flag();

  // --- Daño diferido ---
  // Devuelve true si el gusano tiene daño pendiente de aplicar.
  bool has_pending_damage() const;

  // Aplica el daño acumulado en pending_damage: reduce la vida y, si llega a 0,
  // marca al gusano como muerto. Resetea pending_damage.
  void apply_pending_damage();

  // Devuelve true si el gusano está sumergido (agua/fuera de mapa).
  bool is_submerged() const;

  void reset_state();

  ///////////////////////////////////////// GETTERS ///////////////////////////////////////////
  ////////////////////////////////////////////////////////////////////////////////////////////



  /////////////////////////////////////////////////////////////////////////////////////////////////
  ///////////////////////////////////////// COLISIONES ///////////////////////////////////////////

  void start_contact_with_beam(b2Fixture self_fixt) override;

  void start_contact_with_water(b2Fixture self_fixt) override;

  void end_contact_with_beam(b2Fixture self_fixt) override;

  void hit_a_surface();

  void move_away_from_surface();

  ///////////////////////////////////////// COLISIONES ///////////////////////////////////////////
  ///////////////////////////////////////////////////////////////////////////////////////////////


  ~WormBody();

  WormBody(const WormBody&) = delete;
  WormBody& operator=(const WormBody&) = delete;
};

#endif
