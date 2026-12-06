#ifndef FW_WORLD_GENERATION_DEBUG_H
#define FW_WORLD_GENERATION_DEBUG_H

#include <filesystem>

#include "MapFloor.h"

namespace fw {

  struct WorldState;

  void export_world_state(const std::filesystem::path& name, const WorldState& state, Floor floor);

}

#endif // FW_WORLD_GENERATION_DEBUG_H
