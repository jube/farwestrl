#ifndef FW_MAP_CELL_H
#define FW_MAP_CELL_H

#include <cstdint>

#include <gf2/core/Color.h>
#include <gf2/core/Flags.h>
#include <gf2/core/TypeTraits.h>

#include "MapCellBiome.h"

namespace fw {

  enum class MapCellProperty : uint8_t {
    None      = 0x00,
    Visible   = 0x01,
    Explored  = 0x02,
  };

  using MapCellProperties = gf::Flags<MapCellProperty>;

  enum class MapCellDecoration : uint16_t {
    None,

    // walkable

    FloorDown,
    FloorUp,
    Herb,

    Cross,
    Dollar,
    SuitHeart,
    SuitClub,
    SuitDiamond,
    SuitSpade,

    // not walkable and transparent

    Barrier = 0x4000,
    Cactus,
    Grave,
    RoundTable,
    Table,
    Tombstone,
    Tree,
    Water,
    Window,

    // not walkable and not transparent

    Cliff = 0xA000,
    Wall,
    Rock,
    HorizontalDoor,
    VerticalDoor,
    OpaqueWindow,

    // TODO: ores: gold, silver, coal, copper, iron (blocking and non-blocking version)
  };

  constexpr bool is_walkable(MapCellDecoration decoration)
  {
    return decoration < MapCellDecoration::Barrier;
  }

  constexpr bool is_transparent(MapCellDecoration decoration)
  {
    return decoration < MapCellDecoration::Cliff;
  }

  struct MapCell {
    MapCellBiome region = MapCellBiome::None;
    MapCellProperties properties = gf::None;
    MapCellDecoration decoration = MapCellDecoration::None;

    bool transparent() const
    {
      return is_transparent(decoration);
    }

    bool visible() const
    {
      return properties.test(MapCellProperty::Visible);
    }

    bool explored() const
    {
      return properties.test(MapCellProperty::Explored);
    }
  };

  template<typename Archive>
  Archive& operator|(Archive& ar, gf::MaybeConst<MapCell, Archive>& cell)
  {
    return ar | cell.region | cell.properties | cell.decoration;
  }

}

template<>
struct gf::EnableBitmaskOperators<fw::MapCellProperty> : std::true_type {
};

#endif // FW_MAP_CELL_H
