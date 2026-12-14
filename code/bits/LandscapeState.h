#ifndef FW_LANDSCAPE_STATE_H
#define FW_LANDSCAPE_STATE_H

#include <array>
#include <vector>

#include <gf2/core/TypeTraits.h>
#include <gf2/core/Vec2.h>

namespace fw {

  constexpr std::size_t TownsCount = 5;

  constexpr int32_t TownsBlockSize = 6;
  constexpr int32_t TownBuildingSize = 11;
  constexpr int32_t StreetSize = 3;

  constexpr int32_t TownRadius = (TownsBlockSize * TownBuildingSize + (TownsBlockSize - 1) * StreetSize - 1) / 2;
  constexpr int32_t TownDiameter = 2 * TownRadius + 1;

  struct TownState {
    gf::Vec2I position = { -1, -1 };
  };

  template<typename Archive>
  Archive& operator|(Archive& ar, gf::MaybeConst<TownState, Archive>& state)
  {
    return ar | state.position;
  }

  constexpr std::size_t LocalityPerTown = 5;
  constexpr std::size_t LocalityCount = TownsCount * LocalityPerTown;

  constexpr int32_t LocalityRadius = 13;
  constexpr int32_t LocalityDiameter = 2 * LocalityRadius + 1;

  enum class LocalityType : uint8_t {
    Farm,
    Camp, // cavalry camp
    Village, // native vilage
  };

  struct LocalityState {
    gf::Vec2I position = { -1, -1 };
    LocalityType type = LocalityType::Farm;
  };

  template<typename Archive>
  Archive& operator|(Archive& ar, gf::MaybeConst<LocalityState, Archive>& state)
  {
    return ar | state.position | state.type;
  }

  constexpr int32_t SectionRadius = 10;
  constexpr int32_t SectionDiameter = 2 * SectionRadius + 1;

  enum class SectionType : uint8_t {
    BanditCamp,
    Cemetery,
    Hut,
    MinerCamp,
    Lake,
    Rocks,
  };

  struct SectionState {
    gf::Vec2I position = { -1, -1 };
    SectionType type = SectionType::Rocks;
  };

  template<typename Archive>
  Archive& operator|(Archive& ar, gf::MaybeConst<SectionState, Archive>& state)
  {
    return ar | state.position | state.type;
  }

  struct LandscapeState {
    std::array<TownState, TownsCount> towns;
    std::array<LocalityState, LocalityCount> localities;
    std::vector<SectionState> prairie_sections;
    std::vector<SectionState> forest_sections;
    std::vector<SectionState> underground_sections;
  };

  template<typename Archive>
  Archive& operator|(Archive& ar, gf::MaybeConst<LandscapeState, Archive>& state)
  {
    return ar | state.towns | state.localities | state.prairie_sections | state.forest_sections | state.underground_sections;
  }

}

#endif // FW_LANDSCAPE_STATE_H
