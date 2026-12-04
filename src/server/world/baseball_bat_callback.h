#ifndef BASEBALL_BAT_CALLBACK_H
#define BASEBALL_BAT_CALLBACK_H

#include "../bodies/body.h"
#include <list>

struct BaseballHitInfo {
  Body* body_affected;
  b2Vec2 hit_point;
  b2Vec2 hit_direction;
};

class BaseballBatCallback : public b2RayCastCallback {
 private:
  UserData* attacker;
  b2Vec2 attacker_pos;
  std::list<BaseballHitInfo> hit_bodies = std::list<BaseballHitInfo>();

 public:
  explicit BaseballBatCallback(b2Vec2 batter_pos, UserData* attacker);

  float ReportFixture(b2Fixture* fixture, const b2Vec2& point, const b2Vec2& normal,
                      float fraction) override;

  std::list<BaseballHitInfo> get_hit_bodies() { return hit_bodies; }
};

#endif
