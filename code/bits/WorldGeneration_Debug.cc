#include "WorldGeneration_Debug.h"

#include <cassert>

#include <optional>

#include <gf2/core/Color.h>
#include <gf2/core/Image.h>

#include "Colors.h"
#include "LandscapeState.h"
#include "Settings.h"
#include "WorldState.h"

namespace fw {

  namespace {

    gf::Color biome_color(MapCellBiome biome)
    {
      switch (biome) {
      case MapCellBiome::None:
        return gf::Transparent;
      case MapCellBiome::Prairie:
        return PrairieColor;
      case MapCellBiome::Desert:
        return DesertColor;
      case MapCellBiome::Forest:
        return ForestColor;
      case MapCellBiome::Mountain:
        return MountainColor;
      case MapCellBiome::Underground:
        return DirtColor;
      case MapCellBiome::Building:
        return BuildingColor;
      }

      assert(false);
      return gf::Black;
    }

    std::optional<gf::Color> decoration_color(MapCellDecoration decoration)
    {
      switch (decoration) {
      case MapCellDecoration::None:
        return std::nullopt;
      case MapCellDecoration::FloorDown:
        return gf::Yellow;
      case MapCellDecoration::FloorUp:
        return gf::Orange;
      case MapCellDecoration::Herb:
      case MapCellDecoration::Cross:
      case MapCellDecoration::Dollar:
      case MapCellDecoration::SuitHeart:
      case MapCellDecoration::SuitClub:
      case MapCellDecoration::SuitDiamond:
      case MapCellDecoration::SuitSpade:
        return std::nullopt;
      case MapCellDecoration::Cactus:
        return gf::darker(gf::Green, 0.3f);
      case MapCellDecoration::RoundTable:
      case MapCellDecoration::Table:
        return gf::gray(0.2f);
      case MapCellDecoration::Tree:
        return gf::darker(gf::Green, 0.7f);
      case MapCellDecoration::Water:
        return gf::Azure;
      case MapCellDecoration::Window:
      case MapCellDecoration::OpaqueWindow:
        return gf::gray(0.75f);
      case MapCellDecoration::Cliff:
        return gf::darker(MountainColor, 0.5f);
      case MapCellDecoration::Wall:
        return gf::Black;
      case MapCellDecoration::Rock:
        return RockColor;
      case MapCellDecoration::HorizontalDoor:
      case MapCellDecoration::VerticalDoor:
        return gf::Gray;
      }

      assert(false);
      return std::nullopt;
    }

    gf::Color locality_color(LocalityType type)
    {
      switch (type) {
        case LocalityType::Farm:
          return gf::Chartreuse;
        case LocalityType::Camp:
          return gf::Cerulean;
        case LocalityType::Village:
          return gf::Vermilion;
      }

      assert(false);
      return gf::Black;
    }

  }

  void export_world_state(const std::filesystem::path& name, const WorldState& state, Floor floor)
  {
    const BackgroundMap& map = state.map.from_floor(floor);

    // basic image

    gf::Image image(WorldSize);

    for (const gf::Vec2I position : image.position_range()) {
      const MapCell& cell = map(position);
      const gf::Color color = decoration_color(cell.decoration).value_or(biome_color(cell.region));
      image.put_pixel(position, color);
    }

    // landscape

    auto put_landscape = [&](const auto& point, int diameter, gf::Color base_color)
    {
      if (point.position == gf::vec(-1, -1)) {
        return;
      }

      const gf::RectI space = gf::RectI::from_center_size(point.position, { diameter, diameter });

      for (const gf::Vec2I position : gf::rectangle_range(space)) {
        if (!map.valid(position)) {
          continue; // !!!
        }

        const MapCell& cell = map(position);
        const gf::Color color = decoration_color(cell.decoration).value_or(base_color);
        image.put_pixel(position, color);
      }
    };

    if (floor == Floor::Ground) {
      for (const TownState& town : state.map.landscape.towns) {
        put_landscape(town, TownDiameter, gf::Purple);
      }

      for (const LocalityState& locality : state.map.landscape.localities) {
        put_landscape(locality, LocalityDiameter, locality_color(locality.type));
      }

      for (const SectionState& section : state.map.landscape.prairie_sections) {
        put_landscape(section, SectionDiameter, gf::Aquamarine);
      }

      for (const SectionState& section : state.map.landscape.forest_sections) {
        put_landscape(section, SectionDiameter, gf::Aquamarine);
      }
    } else if (floor == Floor::Underground) {
      for (const SectionState& section : state.map.landscape.underground_sections) {
        put_landscape(section, SectionDiameter, gf::Aquamarine);
      }
    }

    // network

    if (floor == Floor::Ground) {
      for (const gf::Vec2I position : state.network.railway) {
        image.put_pixel(position, gf::Black);
      }

      for (const gf::Vec2I position : state.network.roads) {
        image.put_pixel(position, gf::Gray);
      }
    }

    // actors

    for (const ActorState& actor : state.actors) {
      const ActorType type = actor.type();

      auto draw_actor = [&](const Location& location, gf::Color color)
      {
        if (location.floor == floor) {
          image.put_pixel(location.position, color);
        }
      };

      switch (type) {
      case ActorType::None:
        break;
      case ActorType::Human:
        draw_actor(actor.component.from<ActorType::Human>().location, gf::Red);
        break;
      case ActorType::Animal:
        draw_actor(actor.component.from<ActorType::Animal>().location, gf::Orange);
        break;
      case ActorType::Group:
        break;
      case ActorType::Train:
        break;
      }
    }

    // items

    // TODO

    // things

    for (const ThingState& thing : state.things) {
      if (thing.location.floor == floor) {
        image.put_pixel(thing.location.position, gf::Violet);
      }
    }

    // export

    image.save_to_file(name);
  }

}


