#ifndef FW_WORLD_GENERATION_PLACES_H
#define FW_WORLD_GENERATION_PLACES_H

#include <gf2/core/Array2D.h>
#include <gf2/core/Random.h>

#include "DoorState.h"
#include "LandscapeState.h"
#include "MapCell.h"
#include "ThingState.h"

namespace fw {
  struct WorldData;

  struct Place {
    Place(int32_t size, MapCellBiome biome = MapCellBiome::Prairie);

    gf::Array2D<MapCell> map;
    std::vector<ThingState> things;
    std::vector<DoorState> doors;
  };

  Place generate_town(const WorldData& data, gf::Random* random);
  Place generate_locality(LocalityType type, const WorldData& data, gf::Random* random);
  Place generate_section(SectionType type, MapCellBiome biome, const WorldData& data, gf::Random* random);

}

#endif // FW_WORLD_GENERATION_PLACES_H
