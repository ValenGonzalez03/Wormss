#ifndef EXPLODABLE_H
#define EXPLODABLE_H

#include "../../common/game_constants.h"
#include "body.h"
#include "../world/server_explosion.h"
#include "box2d/box2d.h"

class Explodable : public Body {
 private:
  uint8_t direction;
  float charge_intensity = 0.0f;
  bool m_contacting = false;
  bool exploded = false;

 public:
  explicit Explodable(const BodyBasicData& basic_data, uint8_t direction,
                      const BodyAdvData& adv_data, BODY_TYPES type, b2World* world);

  void apply_initial_impulse(float intial_force, float shooting_angle);

  float explosion_intersect_value(float fraction) override;

  void update_explosion_ray_contact(const b2Vec2& point, const b2Vec2& normal,
                                    float fraction) override;

  Explosion create_explosion(World* world, float pos_x, float pos_y,
                             float charge_intensity);

  virtual Explosion intialize_explosion(float pos_x, float pos_y,
                                        float charge_intensity) = 0;

  BodyExplosionInfo get_explosion_info() override;

  uint8_t get_direction();

  float get_charge_intensity() const;

  virtual void update() = 0;

  void explode();

  bool has_exploded();

  BODY_TYPES get_type() override = 0;

  ~Explodable();

  Explodable(const Explodable&) = delete;
  Explodable& operator=(const Explodable&) = delete;
};

#endif
