#ifndef FW_SETTINGS_H
#define FW_SETTINGS_H

#include <cstdint>

#include <gf2/core/Rect.h>
#include <gf2/core/Vec2.h>

namespace fw {

  constexpr int32_t WorldBasicSize = 4096;
  constexpr gf::Vec2I WorldSize = { WorldBasicSize, WorldBasicSize };
  constexpr gf::Vec2I WorldCenter = WorldSize / 2;

  /*
   * Layout:
   *
   * 0                  45
   * +------------------+-------------+ 0
   * |                  |CharacterBox |
   * |                  |   35x15     |
   * |                  +-------------+ 15
   * |     GameBox      |ContextualBox|
   * |      45x45       |   35x20     |
   * |                  +-------------+ 35
   * |                  | MessageBox  |
   * |                  |   35x10     |
   * +------------------+-------------+
   *
   * - GameBox is square so that no direction is privilegied
   * - MessageBox is split between the log and the keys
   */

  // constexpr gf::Vec2I ConsoleSize = { 96, 54 };
  constexpr gf::Vec2I ConsoleSize = { 80, 45 };

  constexpr gf::Vec2I GameBoxPosition = { 0, 0 };
  constexpr gf::Vec2I GameBoxSize = { 45, 45 };
  constexpr gf::RectI GameBox = gf::RectI::from_position_size(GameBoxPosition, GameBoxSize);

  constexpr gf::Vec2I MessageBoxPosition = { 45, 35 };
  constexpr gf::Vec2I MessageBoxSize = { 35, 10 };
  constexpr gf::RectI MessageBox = gf::RectI::from_position_size(MessageBoxPosition, MessageBoxSize);

  constexpr gf::Vec2I CharacterBoxPosition = { 45, 0 };
  constexpr gf::Vec2I CharacterBoxSize = { 35, 15 };
  constexpr gf::RectI CharacterBox = gf::RectI::from_position_size(CharacterBoxPosition, CharacterBoxSize);

  constexpr gf::Vec2I ContextualBoxPosition = { 45, 15 };
  constexpr gf::Vec2I ContextualBoxSize = { 35, 20 };
  constexpr gf::RectI ContextualBox = gf::RectI::from_position_size(ContextualBoxPosition, ContextualBoxSize);

  constexpr int32_t HeroVisionRange = 30;
  constexpr int32_t HeroVisionFadeDistance = 5;

  constexpr int8_t MaxHealth = 20;

  constexpr int32_t ItemImageSize = 20;

  /*
   * Map
   */

  // map runtime

  constexpr double RoadColorProbability = 0.7;
  constexpr double StreetColorProbability = 0.8;

  constexpr int MinimapMiNWaterTile = 6;

}

#endif // FW_SETTINGS_H
