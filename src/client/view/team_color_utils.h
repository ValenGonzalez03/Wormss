#ifndef TEAM_COLOR_UTILS_H_
#define TEAM_COLOR_UTILS_H_

#include <SDL2pp/SDL2pp.hh>

#include "../../common/game_constants.h"

#include <stdexcept>

inline SDL2pp::Color team_color_to_sdl(TeamColor color) {
  switch (color) {
    case TeamColor::BLUE:
      return SDL2pp::Color(70, 150, 255, 255);
    case TeamColor::RED:
      return SDL2pp::Color(255, 80, 80, 255);
    case TeamColor::GREEN:
      return SDL2pp::Color(100, 220, 100, 255);
    case TeamColor::YELLOW:
      return SDL2pp::Color(255, 220, 70, 255);
    case TeamColor::PURPLE:
      return SDL2pp::Color(190, 120, 255, 255);
    case TeamColor::ORANGE:
      return SDL2pp::Color(255, 150, 50, 255);
    case TeamColor::CYAN:
      return SDL2pp::Color(70, 220, 220, 255);
    case TeamColor::PINK:
      return SDL2pp::Color(255, 120, 200, 255);
  }
  throw std::runtime_error("Unsupported team color");
}

#endif
