#ifndef FW_MAP_STATE_H
#define FW_MAP_STATE_H

#include <gf2/core/Array2D.h>
#include <gf2/core/Direction.h>
#include <gf2/core/TypeTraits.h>

#include "MapCell.h"
#include "MapFloor.h"
#include "LandscapeState.h"

namespace fw {

  using BackgroundMap = gf::Array2D<MapCell>;

  void clear_visible(BackgroundMap& map);
  std::vector<gf::Vec2I>  compute_hero_fov(gf::Vec2I position, BackgroundMap& state_map);

  struct MapState {
    BackgroundMap ground;
    BackgroundMap underground;

    LandscapeState landscape;

    BackgroundMap& from_floor(Floor floor);
    const BackgroundMap& from_floor(Floor floor) const;
  };

  template<typename Archive>
  Archive& operator|(Archive& ar, gf::MaybeConst<MapState, Archive>& state)
  {
    return ar | state.ground | state.underground | state.landscape;
  }

}

#endif // FW_MAP_STATE_H
