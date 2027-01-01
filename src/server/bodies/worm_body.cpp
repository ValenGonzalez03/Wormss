#include "worm_body.h"
#include "../../common/game_constants.h"
#include "../game/weapons/server_bazooka.h"
#include "../game/weapons/server_bat.h"
#include "../game/weapons/server_grenade.h"

#include <iostream>
#include <algorithm>

#define FALL_DAMAGE_THRESHOLD 3.0f    // Metros mínimos de caída para recibir daño
#define FALL_DAMAGE_MULTIPLIER 10.0f  // Daño por cada metro adicional al threshold

#define JUMP_TAKEOFF_DURATION 0.4f
#define JUMP_LANDING_DURATION 0.24f

#define TIME_ATTACKING 0.5f

const float delta_angle = static_cast<float>(1) * b2_pi / 180.0f;

WormBody::WormBody(const BodyBasicData& basic_data, const BodyAdvData& adv_data,
                   uint8_t player_id, const GameConfig& game_config, b2World* world) :
    Body(basic_data, adv_data, WORM, b2_dynamicBody, world), player_id(player_id),
    health(game_config.worms.health), worm_config(game_config.worms),
    bat_config(game_config.bat) {
  affected_by_explosions = true;
  body->SetFixedRotation(true);
  current_weapon = std::make_unique<ServerBazooka>(this);

  // // Sensor para detectar si el gusano esta tocando el suelo
  b2PolygonShape polygonShape;
  b2FixtureDef fixtureDef;
  polygonShape.SetAsBox((WORM_WIDTH * 1.1) / 2, 0.2 / 2, b2Vec2(0, -WORM_HEIGHT / 2), 0);
  fixtureDef.filter.categoryBits = adv_data.category_bits;
  fixtureDef.filter.maskBits = adv_data.mask_bits;
  fixtureDef.shape = &polygonShape;
  fixtureDef.isSensor = true;
  body->CreateFixture(&fixtureDef);
}

void WormBody::update(float dt) {
  // Si el gusano sale del mapa, se lo trata igual que el agua: daño letal diferido.
  // La guardia evita acumular el daño en cada frame.
  if (!submerged && check_boundaries()) {
    submerged = true;
    take_damage(100000);
  }

  if (num_foot_contacts == 0) {
    track_max_height();
  }
  // La muerte ya NO se marca aquí: ocurre al final del turno en apply_pending_damage().
  if (jump_timeout > 0) {
    jump_timeout--;
  }
  if (jump_phase == JumpPhase::TAKEOFF) {
    jump_takeoff_remaining -= dt;
    if (jump_takeoff_remaining <= 0.0f) {
      if (pending_jump_type == JUMP_BACKWARD) {
        jump_backward();
      } else {
        jump_forward();
      }
      jump_phase = JumpPhase::RISING;
    }
  } else if (jump_phase == JumpPhase::RISING && body->GetLinearVelocity().y <= 0.0f) {
    jump_phase = JumpPhase::FALLING;
  } else if (jump_phase == JumpPhase::LANDING) {
    jump_landing_remaining -= dt;
    if (jump_landing_remaining <= 0.0f) {
      jump_phase = JumpPhase::NONE;
      pending_jump_type = JUMP_FORWARD;
    }
  }

  if (state == MOVING) {
    if (direction == LEFT) {
      move_left();
    } else {
      move_right();
    }
  } else if (state == AIMING) {
    // std::cout << aiming_angle << std::endl;
    if (aim_direction == UP) {
      aim_up();
    } else {
      aim_down();
    }
  } else if (state == ATTACKING) {
    attacking_remaining -= dt;
    if (attacking_remaining <= 0) {
      state = IDLE;
    }
  }
}

void WormBody::apply_horizontal_impulse(float desired_vel) {
  b2Vec2 body_vel = body->GetLinearVelocity();
  float vel_change = desired_vel - body_vel.x;
  float mass = body->GetMass();
  float impulse = mass * vel_change;

  body->ApplyLinearImpulse(b2Vec2(impulse, 0), body->GetWorldCenter(), true);
}

void WormBody::apply_vertical_impulse(float jump_speed) {
  float impulse = body->GetMass() * jump_speed;
  body->ApplyLinearImpulse(b2Vec2(0, impulse), body->GetWorldCenter(), true);
}

void WormBody::track_max_height() {
  float current_y = body->GetPosition().y;
  if (!tracking_fall) {
    tracking_fall = true;
    max_y_while_in_air = current_y;
  } else {
    max_y_while_in_air = std::max(max_y_while_in_air, current_y);
  }
}



//////////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////// METODOS DE CONTROL DEL GUSANO /////////////////////////////////

void WormBody::start_moving(const uint8_t& dir) {
  if (state == IDLE || state == AIMING || state == MOVING) {
    state = MOVING;
    direction = dir;
  }
}

void WormBody::move_left() { apply_horizontal_impulse(-worm_config.speed); }

void WormBody::move_right() { apply_horizontal_impulse(worm_config.speed); }

void WormBody::stop_moving() {
  if (state == MOVING) {
    state = IDLE;
  }
}


void WormBody::jump(const uint8_t& dir, const uint8_t& jump_type) {
  if (num_foot_contacts <= 0 || jump_timeout > 0 || jump_phase != JumpPhase::NONE) {
    return;
  }
  state = JUMPING;
  pending_jump_type = jump_type == JUMP_BACKWARD ? JUMP_BACKWARD : JUMP_FORWARD;
  jump_takeoff_remaining = JUMP_TAKEOFF_DURATION;
  jump_phase = JumpPhase::TAKEOFF;
}

void WormBody::jump_forward() {
  apply_vertical_impulse(jump_vel_forward);
  if (direction == LEFT) {
    apply_horizontal_impulse(-(worm_config.speed + 0.1));
  } else {
    apply_horizontal_impulse(worm_config.speed + 0.1);
  }
}

void WormBody::jump_backward() {
  apply_vertical_impulse(jump_vel_backward);
  if (direction == LEFT) {
    apply_horizontal_impulse(worm_config.speed);
  } else {
    apply_horizontal_impulse(-worm_config.speed);
  }
}


void WormBody::start_aiming(const uint8_t& dir) {
  if (state == IDLE || state == MOVING || state == AIMING) {
    state = AIMING;
    aim_direction = dir;
  }
}

void WormBody::aim_up() {
  if (aiming_angle + delta_angle <= (b2_pi / 2.0)) {
    aiming_angle += delta_angle;
  } else {
    aiming_angle = (b2_pi / 2.0);
  }
}

void WormBody::aim_down() {
  if (aiming_angle - delta_angle >= -(b2_pi / 2.0)) {
    aiming_angle -= delta_angle;
  } else {
    aiming_angle = -(b2_pi / 2.0);
  }
}

void WormBody::stop_aiming() {
  if (state == AIMING) {
    state = IDLE;
  }
}

void WormBody::change_weapon(WeaponType weapon) {
  switch (weapon) {
    case BAZOOKA:
      current_weapon = std::make_unique<ServerBazooka>(this);
      break;
    case BAT:
      current_weapon = std::make_unique<ServerBat>(this, bat_config);
      break;
    case GRENADE:
      current_weapon = std::make_unique<ServerGrenade>(this);
      break;
    default:
      break;
  }
}
///////////////////////////////// METODOS DE CONTROL DEL GUSANO /////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////////



///////////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////// METODOS DE ARMAS Y EXPLOSIONES /////////////////////////////////

b2Vec2 WormBody::calculate_projectile_launch_position(float proj_width, float proj_height,
                                                      float offset_x, float offset_y) {
  b2Vec2 pos = body->GetPosition();
  uint8_t worm_dir = get_direction();
  float missile_dist_x =
      (worm_dir == RIGHT ? 1 : -1) * ((WORM_WIDTH / 2) + (proj_width / 2) + offset_x);
  float adjusted_pos_x = pos.x + missile_dist_x * cos(aiming_angle);

  float missile_dist_y = ((WORM_HEIGHT / 2) + (proj_height / 2) + offset_y);
  float adjusted_pos_y = pos.y + missile_dist_y * sin(aiming_angle);

  return b2Vec2(adjusted_pos_x, adjusted_pos_y);
}

ExplodableAttr WormBody::attack_projectile(b2Vec2 proj_pos, uint8_t proj_id) {
  uint8_t worm_dir = get_direction();
  float final_angle = (worm_dir == RIGHT ? aiming_angle : -aiming_angle);
  float pos_x = proj_pos.x;
  float pos_y = proj_pos.y;
  return ExplodableAttr{proj_id, WORM, pos_x, pos_y, final_angle, worm_dir};
}

void WormBody::set_to_charge() { state = CHARGING_ATTACK; }

void WormBody::set_to_attack() {
  state = ATTACKING;
  attacked_this_turn = true;
  attacking_remaining = TIME_ATTACKING;
}

float WormBody::explosion_intersect_value(float fraction) { return 1; }

void WormBody::update_explosion_ray_contact(const b2Vec2& point,
                                            const b2Vec2& center_expl, float fraction) {
  num_ray_contacts++;
  b2Vec2 ray_direction = point - center_expl;
  ray_direction.Normalize();
  impulse_dir += ray_direction;
  apply_point += point;
  if (fraction < fraction_force) {
    fraction_force = fraction;
  }
  // std::cout << "ray_direction added: (" << ray_direction.x << ", " << ray_direction.y << ")" << std::endl;
  // std::cout << "fraction of ray: " << fraction << std::endl;
  // std::cout << "fraction_force updated to: " << fraction_force << std::endl;
  // std::cout << "new impulse_dir: (" << impulse_dir.x << ", " << impulse_dir.y << ")" << std::endl;
  // std::cout << std::endl;
}

BodyExplosionInfo WormBody::get_explosion_info() {
  auto final_impulse_dir = (1 / static_cast<float>(num_ray_contacts)) * impulse_dir;
  auto final_apply_point = (1 / static_cast<float>(num_ray_contacts)) * apply_point;

  std::cout << "num_ray_contacts: " << num_ray_contacts << std::endl;
  std::cout << "final_impulse_dir: (" << final_impulse_dir.x << ", "
            << final_impulse_dir.y << ")" << std::endl;
  std::cout << std::endl;

  if (fraction_force <= 0.0f) {
    fraction_force = 0.01f;
  }

  auto body_explosion_info =
      BodyExplosionInfo{final_apply_point, final_impulse_dir, fraction_force};

  num_ray_contacts = 0;
  impulse_dir = b2Vec2(0, 0);
  apply_point = b2Vec2(0, 0);
  fraction_force = 2.0f;

  return body_explosion_info;
}

void WormBody::teleport(float pos_x, float pos_y) {
  body->SetTransform(b2Vec2(pos_x, pos_y), 0);
  body->SetAwake(true);
}

void WormBody::take_damage(int amount) {
  // Acumula el daño para aplicarlo al final del turno en la fase de resolución.
  pending_damage += amount;
  took_damage_this_frame = true;
}

void WormBody::check_for_fall_damage() {
  if (tracking_fall) {
    float fall_distance = max_y_while_in_air - body->GetPosition().y;
    if (fall_distance > FALL_DAMAGE_THRESHOLD) {
      int damage = static_cast<int>((fall_distance - FALL_DAMAGE_THRESHOLD) *
                                    FALL_DAMAGE_MULTIPLIER);
      take_damage(damage);
    }
    tracking_fall = false;
    max_y_while_in_air = 0.0f;
  }
}

///////////////////////////////// METODOS DE ARMAS Y EXPLOSIONES /////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////



///////////////////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////// GETTERS ///////////////////////////////////////////

uint8_t WormBody::get_player_id() const { return player_id; }

int32_t WormBody::get_health() const { return health; }

BODY_TYPES WormBody::get_type() { return WORM; }

WormState WormBody::get_state() { return state; }

JumpPhase WormBody::get_jump_phase() const { return jump_phase; }

uint8_t WormBody::get_jump_type() const { return pending_jump_type; }

ServerWeapon* WormBody::get_weapon_selected() { return current_weapon.get(); }

uint8_t WormBody::get_direction() { return direction; }

float WormBody::get_aiming_angle() { return aiming_angle; }

bool WormBody::is_dead() const { return dead; }

bool WormBody::is_awake() const { return body->IsAwake(); }

bool WormBody::has_taken_damage() const { return took_damage_this_frame; }

void WormBody::reset_damage_flag() { took_damage_this_frame = false; }

bool WormBody::has_attacked_this_turn() const { return attacked_this_turn; }

void WormBody::reset_attack_flag() { attacked_this_turn = false; }

void WormBody::reset_state() { state = IDLE; }

////////////////////////////////////////// GETTERS ///////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////



/////////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////// COLISIONES ///////////////////////////////////////////

void WormBody::start_contact_with_beam(b2Fixture self_fixt) {
  if (self_fixt.IsSensor()) {
    hit_a_surface();
  }
}

void WormBody::start_contact_with_water(b2Fixture self_fixt) {
  // La guardia evita que el daño se acumule en cada frame de contacto con el agua.
  if (!submerged) {
    std::cout << "Worm submerged in water!" << std::endl;
    submerged = true;
    take_damage(10000);
  }
}

void WormBody::end_contact_with_beam(b2Fixture self_fixt) {
  if (self_fixt.IsSensor()) {
    move_away_from_surface();
  }
}

void WormBody::hit_a_surface() {
  num_foot_contacts++;
  if (num_foot_contacts == 1) {
    state = IDLE;
    if (jump_phase == JumpPhase::RISING || jump_phase == JumpPhase::FALLING) {
      jump_phase = JumpPhase::LANDING;
      jump_landing_remaining = JUMP_LANDING_DURATION;
    } else if (jump_phase == JumpPhase::TAKEOFF) {
      jump_phase = JumpPhase::NONE;
      jump_takeoff_remaining = 0.0f;
      pending_jump_type = JUMP_FORWARD;
    }

    check_for_fall_damage();
  }
  jump_timeout = 30;
}

void WormBody::move_away_from_surface() {
  num_foot_contacts--;
  if (num_foot_contacts == 0) {
    state = JUMPING;
    if (jump_phase == JumpPhase::NONE) {
      jump_phase =
          body->GetLinearVelocity().y > 0.0f ? JumpPhase::RISING : JumpPhase::FALLING;
    }
  }
}

///////////////////////////////////////// COLISIONES ///////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////



bool WormBody::has_pending_damage() const { return pending_damage > 0; }

void WormBody::apply_pending_damage() {
  if (pending_damage <= 0)
    return;
  health -= pending_damage;
  if (health <= 0) {
    health = 0;
    dead = true;
  }
  pending_damage = 0;
}

bool WormBody::is_submerged() const { return submerged; }

WormBody::~WormBody() { free(reinterpret_cast<UserData*>(body->GetUserData().pointer)); }
