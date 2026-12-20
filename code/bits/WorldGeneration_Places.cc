#include "WorldGeneration_Places.h"

#include <algorithm>

#include <gf2/core/Direction.h>
#include <gf2/core/Orientation.h>
#include <gf2/core/Range.h>

#include "LandscapeState.h"
#include "MapCell.h"
#include "ThingData.h"
#include "ThingGeneration.h"
#include "WorldData.h"

namespace fw {

  Place::Place(int32_t size, MapCellBiome biome)
  : map({ size, size }, { .region = biome })
  {
  }

  namespace {

    char rotate_part(char part, gf::Direction direction)
    {
      assert(direction != gf::Direction::Center);
      const int8_t index = static_cast<int8_t>(direction);
      assert(0 <= index && index < 4);

      switch (part) {
        case '.':
          return ">.<^"[index];
        case '<':
          return ".<^>"[index];
        case '^':
          return "<^>."[index];
        case '>':
          return "^>.<"[index];
        default:
          break;
      }

      return part;
    }

    template<int32_t Size>
    using Plan = std::array<std::string_view, Size>;

    template<int32_t Size>
    constexpr bool check_plan(const Plan<Size>& plan)
    {
      return std::ranges::all_of(plan, [](std::string_view str) { return str.size() == static_cast<std::size_t>(Size); });
    }

    template<int32_t Size>
    char compute_generic_building_part(const Plan<Size>& plan, gf::Vec2I position, gf::Direction direction)
    {
      assert(0 <= position.x && position.x < Size);
      assert(0 <= position.y && position.y < Size);

      char picture = '#';

      switch (direction) {
        case gf::Direction::Down:
          picture = plan[position.y][position.x];
          break;
        case gf::Direction::Left:
          picture = plan[Size - position.x - 1][position.y];
          break;
        case gf::Direction::Up:
          picture = plan[Size - position.y - 1][Size - position.x - 1];
          break;
        case gf::Direction::Right:
          picture = plan[position.x][Size - position.y - 1];
          break;
        default:
          assert(false);
          break;
      }

      return rotate_part(picture, direction);
    }

    template<int32_t Size>
    gf::Direction compute_thing_direction(const Plan<Size>& plan, gf::Vec2I position, gf::Direction direction)
    {
      if (compute_generic_building_part<Size>(plan, position + gf::diry(-1), direction) == '.') {
        return gf::Direction::Up;
      }

      if (compute_generic_building_part<Size>(plan, position + gf::diry(+1), direction) == '^') {
        return gf::Direction::Down;
      }

      if (compute_generic_building_part<Size>(plan, position + gf::dirx(-1), direction) == '>') {
        return gf::Direction::Left;
      }

      if (compute_generic_building_part<Size>(plan, position + gf::dirx(+1), direction) == '<') {
        return gf::Direction::Right;
      }

      assert(false);
      return gf::Direction::Center;
    }

    template<int32_t Size>
    MapCellDecoration door_decoration(const Plan<Size>& plan, gf::Vec2I position, gf::Direction direction)
    {
      constexpr gf::RectI Area = gf::RectI::from_size({ Size, Size });

      assert(compute_generic_building_part<Size>(plan, position, direction) == 'D');
      assert(0 <= position.x && position.x < TownBuildingSize);
      assert(0 <= position.y && position.y < TownBuildingSize);

      auto check_wall = [&](gf::Vec2I offset) {
        return Area.contains(position + offset) && compute_generic_building_part<Size>(plan, position + offset, direction) == '#';
      };

      if (check_wall(gf::dirx(+1))) {
        assert(check_wall(gf::dirx(-1)));
        return MapCellDecoration::HorizontalDoor;
      }

      assert(check_wall(gf::diry(+1)));
      assert(check_wall(gf::diry(-1)));
      return MapCellDecoration::VerticalDoor;
    }

    DoorState make_door(gf::Vec2I position, MapCellDecoration decoration)
    {
      const Location location = { .position = position, .floor = Floor::Ground };
      const DoorDirection direction = decoration == MapCellDecoration::HorizontalDoor ? DoorDirection::Horizontal : DoorDirection::Vertical;
      return { .location = location, .status = DoorStatus::Closed, .direction = direction };
    }

    template<int32_t Size>
    void add_building_to_place(const Plan<Size>& plan, gf::Vec2I position, gf::Direction direction, Place& place, const WorldData& data, gf::Random* random)
    {
      assert(place.map.valid(position));
      assert(place.map.valid(position + Size - 1));

      for (const gf::Vec2I offset : gf::rectangle_range(gf::RectI::from_size({ Size, Size }))) {
        const gf::Vec2I cell_position = position + offset;
        const Location cell_location = { .position = cell_position, .floor = Floor::Ground };

        auto add_thing = [&](ThingType type, ThingQuality quality) {
          const gf::Direction thing_direction = compute_thing_direction<Size>(plan, offset, direction);
          ThingState thing = generate_thing(type, quality, cell_location, thing_direction, data, random);
          place.things.emplace_back(thing);
        };

        MapCell& cell = place.map(cell_position);
        cell.region = MapCellBiome::Building;

        const char part = compute_generic_building_part<Size>(plan, offset, direction);

        switch (part) {
          case '#': // wall
            cell.decoration = MapCellDecoration::Wall;
            break;
          case 'A': // saloon desk (alcohol)
            add_thing(ThingType::SaloonDesk, ThingQuality::Good);
            break;
          case 'B': // bank desk
            add_thing(ThingType::BankDesk, ThingQuality::Good);
            break;
          case 'C': // blackjack table (card)
            add_thing(ThingType::BlackjackTable, ThingQuality::Best);
            break;
          case 'D': // door
            cell.decoration = door_decoration<Size>(plan, offset, direction);
            place.doors.emplace_back(make_door(cell_position, cell.decoration));
            break;
          case 'H': // hotel desk
            add_thing(ThingType::HotelDesk, ThingQuality::Good);
            break;
          case 'L': // marshal desk (law)
            add_thing(ThingType::MarshalDesk, ThingQuality::Good);
            break;
          case 'M': // slot machines
            add_thing(ThingType::SlotMachine, ThingQuality::Best);
            break;
          case 'O': // opaque window
            cell.decoration = MapCellDecoration::OpaqueWindow;
            break;
          case 'P': // prayer chair
            add_thing(ThingType::PrayerChair, ThingQuality::Good);
            break;
          case 'R': // round table
            cell.decoration = MapCellDecoration::RoundTable;
            break;
          case 'S': // shop desk
            add_thing(ThingType::ShopDesk, ThingQuality::Good);
            break;
          case 'T': // table
            cell.decoration = MapCellDecoration::Table;
            break;
          case 'W': // window
            cell.decoration = MapCellDecoration::Window;
            break;
          case 'Z': // bed (zzzz)
            add_thing(ThingType::Bed, ThingQuality::Good);
            break;
          case '$': // dollar
            cell.decoration = MapCellDecoration::Dollar;
            break;
          case 'a': // saloon chair (alcohol)
            add_thing(ThingType::SaloonChair, ThingQuality::Good);
            break;
          case 'c': // club
            cell.decoration = MapCellDecoration::SuitClub;
            break;
          case 'd': // diamond
            cell.decoration = MapCellDecoration::SuitDiamond;
            break;
          case 'h': // heart
            cell.decoration = MapCellDecoration::SuitHeart;
            break;
          case 'j': // Jesus
            cell.decoration = MapCellDecoration::Cross;
            break;
          case 's': // spade
            cell.decoration = MapCellDecoration::SuitSpade;
            break;
          case ' ': // nothing
            break;
          case '^':
          case '.':
          case '>':
          case '<':
            // action positions, nothing to do
            break;
          default:
            assert(false);
            break;
        }
      }
    }

  }

  /*
   * TOWN
   */

  constexpr gf::RectI TownMapArea = gf::RectI::from_size({ TownsBlockSize, TownsBlockSize });
  constexpr gf::RectI TownArea = gf::RectI::from_size({ TownDiameter, TownDiameter });

  namespace {

    /*
     * TownMap
     */

    enum class BuildingType : uint8_t {
      Empty,
      None,
      // actual buildings
      Bank,
      Casino,
      Church,
      ClothShop,
      FoodShop,
      Hotel,
      House1,
      House2,
      House3,
      MarshalOffice,
      Restaurant,
      Saloon,
      School,
      WeaponShop,
    };

    struct Building {
      BuildingType type = BuildingType::Empty;
      gf::Direction direction = gf::Direction::Up;
      gf::Vec2I offset = { 0, 0 };
    };

    struct TownMap {
      int cross_west;
      int cross_east;
      int cross_north;
      int cross_south;
      std::array<std::array<Building, TownsBlockSize>, TownsBlockSize> blocks;

      template<typename Self>
      decltype(auto) operator()(this Self&& self, gf::Vec2I position) { return self.blocks[position.y][position.x]; }
    };

    bool is_along_streets(const TownMap& map, gf::Vec2I position)
    {
      return position.x == map.cross_west || position.x == map.cross_east || position.y == map.cross_north || position.y == map.cross_south;
    }

    void stack_building(TownMap& map, gf::Vec2I position, gf::Direction direction)
    {
      const gf::Vec2I step = gf::displacement(direction);
      gf::Vec2I current = position;

      while (TownMapArea.contains(current)) {
        assert(map(current).type != BuildingType::Empty);

        if (map(current).type != BuildingType::None) {
          std::swap(map(current), map(position));
          position += step;
        }

        current += step;
      }

    }

    gf::Direction compute_building_direction(const TownMap& map, gf::Vec2I position)
    {
      assert(is_along_streets(map, position));

      if (position.y == map.cross_north) {
        return gf::Direction::Down;
      }

      if (position.x == map.cross_west) {
        return gf::Direction::Right;
      }

      if (position.y == map.cross_south) {
        return gf::Direction::Up;
      }

      if (position.x == map.cross_east) {
        return gf::Direction::Left;
      }

      assert(false);
      return gf::Direction::Center;
    }

    gf::RectI compute_building_offset_range(const TownMap& map, gf::Vec2I position)
    {
      assert(is_along_streets(map, position));

      gf::RectI range = gf::RectI::from_position_size({ -1, -1 }, { 3, 3 });

      if (position.x == map.cross_west) {
        --range.extent.x;
      }

      if (position.x == map.cross_east) {
        --range.extent.x;
        ++range.offset.x;
      }

      if (position.y == map.cross_north) {
        --range.extent.y;
      }

      if (position.y == map.cross_south) {
        --range.extent.y;
        ++range.offset.y;
      }

      return range;
    }

    /*
     * An example of town map:
     *
     *     0   1   2   3   4   5
     *   +---+---+---+---+---+---+
     * 0 |   |   |   | # |   |   |
     *   +---+---+---+---+---+---+
     * 1 | # | # | # | # | # | # | N
     *   +---+---+---o---+---+---+
     * 2 |   | # | # | # | # |   | S
     *   +---+---+---+---+---+---+
     * 3 |   |   | # | # |   |   |
     *   +---+---+---+---+---+---+
     * 4 |   |   | # |   |   |   |
     *   +---+---+---+---+---+---+
     * 5 |   |   |   |   |   |   |
     *   +---+---+---+---+---+---+
     *             W   E
     */

    TownMap generate_town_map(gf::Random* random)
    {
      TownMap map;

      // determine the crossroad

      map.cross_west = random->compute_uniform_integer(1, 4);
      map.cross_east = map.cross_west + 1;
      map.cross_north = random->compute_uniform_integer(1, 4);
      map.cross_south = map.cross_north + 1;

      // put buildings randomly along the streets

      std::array<BuildingType, 20> buildings = {
        BuildingType::Bank,
        BuildingType::Casino,
        BuildingType::Church,
        BuildingType::ClothShop,
        BuildingType::FoodShop,
        BuildingType::Hotel,
        BuildingType::House1,
        BuildingType::House2,
        BuildingType::House3,
        BuildingType::MarshalOffice,
        BuildingType::Restaurant,
        BuildingType::Saloon,
        BuildingType::School,
        BuildingType::WeaponShop,

        BuildingType::None,
        BuildingType::None,
        BuildingType::None,
        BuildingType::None,
        BuildingType::None,
        BuildingType::None,
      };

      std::ranges::shuffle(buildings, random->engine());

      std::size_t building_index = 0;

      for (const gf::Vec2I position : gf::rectangle_range(TownMapArea)) {
        Building& building = map(position);

        if (is_along_streets(map, position) && building.type == BuildingType::Empty) {
          building.type = buildings[building_index++];
        }
      }

      // move buildings near the crossing

      stack_building(map, { map.cross_west, map.cross_north }, gf::Direction::Left);
      stack_building(map, { map.cross_west, map.cross_north }, gf::Direction::Up);
      stack_building(map, { map.cross_west, map.cross_south }, gf::Direction::Left);
      stack_building(map, { map.cross_west, map.cross_south }, gf::Direction::Down);
      stack_building(map, { map.cross_east, map.cross_north }, gf::Direction::Right);
      stack_building(map, { map.cross_east, map.cross_north }, gf::Direction::Up);
      stack_building(map, { map.cross_east, map.cross_south }, gf::Direction::Right);
      stack_building(map, { map.cross_east, map.cross_south }, gf::Direction::Down);

      // compute direction and offset

      for (const gf::Vec2I position : gf::rectangle_range(TownMapArea)) {
        Building& building = map(position);

        if (building.type == BuildingType::Empty || building.type == BuildingType::None) {
          continue;
        }

        building.direction = compute_building_direction(map, position);

        const gf::RectI range = compute_building_offset_range(map, position);
        building.offset = random->compute_position(range);
      }

      return map;
    }

    /*
     * Building
     */

    using TownBuildingPlan = Plan<TownBuildingSize>;

    constexpr TownBuildingPlan Bank = {{
      "###########",
      "#         #",
      "#         #",
      "#####D#####",
      "#         #",
      "# TTTBTTT #",
      "#   $^$   #",
      "O   $ $   O",
      "#   $ $   #",
      "#   $ $   #",
      "##W##D##W##",
    }};
    static_assert(check_plan<TownBuildingSize>(Bank));

    constexpr TownBuildingPlan Casino = {{
      "#####O#####",
      "#       >M#",
      "# C< h  >M#",
      "# C<    >M#",
      "# C< c  >M#",
      "O       >M#",
      "# C< d  >M#",
      "# C<    >M#",
      "# C< s  >M#",
      "#       >M#",
      "##W##D##W##",
    }};
    static_assert(check_plan<TownBuildingSize>(Casino));

    constexpr TownBuildingPlan Church = {{
      "###########",
      "#         #",
      "# j TTT j #",
      "#         #",
      "# ... ... #",
      "# PPP PPP #",
      "# ... ... #",
      "# PPP PPP #",
      "# ... ... #",
      "# PPP PPP #",
      "##W##D##W##",
    }};
    static_assert(check_plan<TownBuildingSize>(Church));

    constexpr TownBuildingPlan ClothShop = {{
      "###########",
      "#    #    #",
      "#    #    #",
      "#    #    #",
      "#         #",
      "#         #",
      "#  TTSTT  #",
      "W    ^    W",
      "#         #",
      "#         #",
      "##W##D##W##",
    }};
    static_assert(check_plan<TownBuildingSize>(ClothShop));

    constexpr TownBuildingPlan FoodShop = {{
      "###########",
      "#         #",
      "##        #",
      "#         #",
      "#         #",
      "W         W",
      "#         #",
      "#  .      #",
      "# TST     #",
      "#         #",
      "##W##D##W##",
    }};
    static_assert(check_plan<TownBuildingSize>(FoodShop));

    constexpr TownBuildingPlan Hotel = {{
      "###########",
      "# Z # # Z #",
      "# ^ # # ^ #",
      "O   # D   O",
      "#   D #   #",
      "##### #####",
      "#   #     #",
      "O   D   T #",
      "# . #  >H #",
      "# Z #   T #",
      "#####D#####",
    }};
    static_assert(check_plan<TownBuildingSize>(Hotel));

    constexpr TownBuildingPlan House1 = {{
      "###O#######",
      "# Z  # #  #",
      "# ^  D #  #",
      "###### D  O",
      "#    D #  #",
      "O    # #  #",
      "###### ####",
      "#         #",
      "#         #",
      "#         #",
      "###O#D#O###",
    }};
    static_assert(check_plan<TownBuildingSize>(House1));

    constexpr TownBuildingPlan House2 = {{
      "#######O###",
      "# Z #     #",
      "O ^ #     O",
      "#   #     #",
      "##D##D#####",
      "#     #   #",
      "#     D   #",
      "#     #   O",
      "#     #   #",
      "#   # #   #",
      "##O##D#####",
    }};
    static_assert(check_plan<TownBuildingSize>(House2));

    constexpr TownBuildingPlan House3 = {{
      "###########",
      "#     # Z #",
      "O     # ^ #",
      "#     #   O",
      "###D###   #",
      "#     #   #",
      "#     ##D##",
      "O         #",
      "#         #",
      "#         #",
      "#####D##O##",
    }};
    static_assert(check_plan<TownBuildingSize>(House3));

    constexpr TownBuildingPlan MarshalOffice = {{
      "###D#######",
      "#         #",
      "O         O",
      "#         #",
      "###D#######",
      "#      D  #",
      "W   TL #  #",
      "# T  ^ ####",
      "# L<   D  #",
      "#      #  #",
      "##W##D#####",
    }};
    static_assert(check_plan<TownBuildingSize>(MarshalOffice));

    constexpr TownBuildingPlan Saloon = {{
      "###########",
      "#       # #",
      "#TTATAT # #",
      "#  ^ ^    #",
      "#a< >a. >a#",
      "#T  aRa  T#",
      "Wa< ^a< >aW",
      "# >a. .a< #",
      "# aRa aRa #",
      "# ^a< >a^ #",
      "##W##D##W##",
    }};
    static_assert(check_plan<TownBuildingSize>(Saloon));

    constexpr TownBuildingPlan Template = {{
      "###########",
      "#         #",
      "#         #",
      "#         #",
      "#         #",
      "#         #",
      "#         #",
      "#         #",
      "#         #",
      "#         #",
      "#####D#####",
    }};
    static_assert(check_plan<TownBuildingSize>(Template));

    const TownBuildingPlan& compute_town_building_plan(BuildingType type)
    {
      switch (type) {
      case BuildingType::Empty:
      case BuildingType::None:
        assert(false);
        break;
      case BuildingType::Bank:
        return Bank;
      case BuildingType::Casino:
        return Casino;
      case BuildingType::Church:
        return Church;
      case BuildingType::ClothShop:
        return ClothShop;
      case BuildingType::FoodShop:
        return FoodShop;
      case BuildingType::Hotel:
        return Hotel;
      case BuildingType::House1:
        return House1;
      case BuildingType::House2:
        return House2;
      case BuildingType::House3:
        return House3;
      case BuildingType::MarshalOffice:
        return MarshalOffice;
      case BuildingType::Restaurant:
        return Template; // TODO
      case BuildingType::Saloon:
        return Saloon;
      case BuildingType::School:
      case BuildingType::WeaponShop:
        break;
      }

      return Template;
    }

    void add_building_to_town(const Building& building, gf::Vec2I position, Place& town, const WorldData& data, gf::Random* random)
    {
      if (TownArea.contains(position + building.offset) && TownArea.contains(position + building.offset + TownBuildingSize - 1)) {
        position += building.offset;
      }

      const TownBuildingPlan& plan = compute_town_building_plan(building.type);
      add_building_to_place<TownBuildingSize>(plan, position, building.direction, town, data, random);
    }

  }

  Place generate_town(const WorldData& data, gf::Random* random)
  {
    TownMap map = generate_town_map(random);

    Place town(TownDiameter);

    for (const gf::Vec2I building_position : gf::rectangle_range(TownMapArea)) {
      const Building& building = map(building_position);

      if (building.type == BuildingType::Empty || building.type == BuildingType::None) {
        continue;
      }

      const gf::Vec2I town_position = building_position * (TownBuildingSize  + StreetSize);
      add_building_to_town(building, town_position, town, data, random);
    }

    return town;
  }


  /*
   * LOCALITY
   */

  Place generate_locality(LocalityType type, const WorldData& data, gf::Random* random)
  {
    Place locality(LocalityDiameter);

    return locality;
  }

  /*
   * SECTION
   */

  namespace {

    constexpr gf::RectI SectionArea = gf::RectI::from_size({ SectionDiameter, SectionDiameter });

    template<std::size_t N>
    bool parts_close_enough(const std::array<gf::CircI, N>& parts)
    {
      for (std::size_t i = 0; i < parts.size(); ++i) {
        bool close_enough = false;

        for (std::size_t j = 0; j < parts.size(); ++j) {
          if (i == j) {
            continue;
          }

          if (gf::square_distance(parts[i].center, parts[j].center) <= gf::square(parts[i].radius + parts[j].radius)) {
            close_enough = true;
          }
        }

        if (!close_enough) {
          return false;
        }
      }

      return true;
    }

    void remove_single_cells_surrounded_by(gf::Array2D<MapCell>& map, MapCellDecoration reference)
    {
      for (const gf::Vec2I position : map.position_range()) {
        MapCellDecoration& decoration = map(position).decoration;

        if (decoration == reference) {
          continue;
        }

        int count = 0;

        for (const gf::Vec2I neighbor : map.compute_4_neighbors_range(position)) {
          if (map(neighbor).decoration == reference) {
            ++count;
          }
        }

        if (count == 4) {
          decoration = reference;
        }
      }
    }

    void remove_exteme_cells_of(gf::Array2D<MapCell>& map, MapCellDecoration reference)
    {
      for (const gf::Vec2I position : map.position_range()) {
        MapCellDecoration& decoration = map(position).decoration;

        if (decoration != reference) {
          continue;
        }

        int count = 0;

        for (const gf::Vec2I neighbor : map.compute_4_neighbors_range(position)) {
          if (map(neighbor).decoration != reference) {
            ++count;
          }
        }

        if (count >= 3) {
          decoration = MapCellDecoration::None;
        }
      }
    }


    Place generate_lake_section(MapCellBiome biome, [[maybe_unused]] const WorldData& data, gf::Random* random)
    {
      constexpr std::size_t LakePartCount = 5;
      constexpr int32_t LakePadding = 4;
      constexpr int32_t LakeMinRadius = 3;

      std::array<gf::CircI, LakePartCount> parts;

      do {
        for (gf::CircI& part : parts) {
          part.center = random->compute_position(SectionArea.shrink_by(LakePadding));

          const int32_t max_radius = std::min({ part.center.x, part.center.y, SectionDiameter - part.center.x - 1, SectionDiameter - part.center.y - 1 });
          assert(max_radius >= LakeMinRadius);
          part.radius = random->compute_uniform_integer(LakeMinRadius, max_radius);
        }
      } while (!parts_close_enough(parts));

      Place section(SectionDiameter, biome);

      for (const gf::Vec2I position : section.map.position_range()) {
        if (std::ranges::any_of(parts, [&](const gf::CircI& part) { return part.contains(position); })) {
          section.map(position).decoration = MapCellDecoration::Water;
        }
      }

      remove_single_cells_surrounded_by(section.map, MapCellDecoration::Water);
      remove_exteme_cells_of(section.map, MapCellDecoration::Water);

      return section;
    }

    Place generate_rocks_section(MapCellBiome biome, [[maybe_unused]] const WorldData& data, gf::Random* random)
    {
      constexpr std::size_t RocksPartCount = 4;
      constexpr int32_t RocksPadding = 4;
      constexpr int32_t RocksMinRadius = 3;

      std::array<gf::CircI, RocksPartCount> parts;

      do {
        for (gf::CircI& part : parts) {
          part.center = random->compute_position(SectionArea.shrink_by(RocksPadding));

          const int32_t max_radius = std::min({ part.center.x, part.center.y, SectionDiameter - part.center.x - 1, SectionDiameter - part.center.y - 1 });
          assert(max_radius >= RocksMinRadius);
          part.radius = random->compute_uniform_integer(RocksMinRadius, max_radius);
        }
      } while (!parts_close_enough(parts));

      Place section(SectionDiameter, biome);

      for (const gf::Vec2I position : section.map.position_range()) {
        if (std::ranges::any_of(parts, [&](const gf::CircI& part) { return gf::manhattan_distance(part.center, position) <= part.radius; })) {
          section.map(position).decoration = MapCellDecoration::Rock;
        }
      }

      remove_single_cells_surrounded_by(section.map, MapCellDecoration::Rock);
      remove_exteme_cells_of(section.map, MapCellDecoration::Rock);

      return section;
    }

    namespace {

      constexpr std::size_t BarrierCount = 5;
      constexpr int MaxGraveMiss = 20;

      std::array<int32_t, BarrierCount> compute_barriers(int32_t max_length, gf::Random* random)
      {
        std::array<int32_t, BarrierCount> barriers;

        do {
          for (int32_t& value : barriers) {
            value = random->compute_uniform_integer(2, 6);
          }
        } while (std::ranges::fold_left(barriers, static_cast<int32_t>(BarrierCount - 1), std::plus<int32_t>()) >= max_length);

        return barriers;
      }

    }

    Place generate_cemetery_section(MapCellBiome biome, [[maybe_unused]] const WorldData& data, [[maybe_unused]] gf::Random* random)
    {
      Place section(SectionDiameter, biome);

      // first step: put broken barriers around the cemetery

      constexpr gf::Vec2I NW = SectionArea.position_at(gf::Orientation::NorthWest);
      constexpr gf::Vec2I NE = SectionArea.position_at(gf::Orientation::NorthEast) - gf::dirx(2);
      constexpr gf::Vec2I SW = SectionArea.position_at(gf::Orientation::SouthWest) - gf::diry(2);
      constexpr gf::Vec2I SE = SectionArea.position_at(gf::Orientation::SouthEast) - gf::vec(2, 2);

      constexpr gf::RectI OffsetRectangle = gf::RectI::from_size({ 2, 2 });

      std::array<gf::Vec2I, 4> corners = {
        NW + random->compute_position(OffsetRectangle),
        NE + random->compute_position(OffsetRectangle),
        SW + random->compute_position(OffsetRectangle),
        SE + random->compute_position(OffsetRectangle),
      };

      auto put_barrier = [&](gf::Vec2I start, gf::Direction direction, int32_t length)
      {
        gf::Vec2I position = start;

        for (int32_t i = 0; i < length; ++i) {
          section.map(position).decoration = MapCellDecoration::Barrier;
          position += gf::displacement(direction);
        }
      };

      auto put_barriers_h = [&](gf::Vec2I corner0, gf::Vec2I corner1, int32_t min, int32_t max)
      {
        assert(corner0.x < corner1.x);
        const int32_t max_length = corner1.x - corner0.x;
        const std::array<int32_t, BarrierCount> barriers = compute_barriers(max_length, random);
        int32_t remaining = max_length - std::ranges::fold_left(barriers, 0, std::plus<int32_t>()) - 1;

        gf::Vec2I position = corner0;

        for (std::size_t i = 0; i < BarrierCount - 1; ++i) {
          put_barrier(position, gf::Direction::Right, barriers[i]);
          position.x += barriers[i] + 1;

          if (remaining > 0 && random->compute_bernoulli(0.6)) {
            --remaining;
            ++position.x;
          }

          position.y = random->compute_bernoulli(0.5) ? min : max;
        }

        put_barrier(corner1, gf::Direction::Left, barriers.back());
      };

      auto put_barriers_v = [&](gf::Vec2I corner0, gf::Vec2I corner1, int32_t min, int32_t max)
      {
        assert(corner0.y < corner1.y);
        const int32_t max_length = corner1.y - corner0.y;
        const std::array<int32_t, 5> barriers = compute_barriers(max_length, random);
        int32_t remaining = max_length - std::ranges::fold_left(barriers, 0, std::plus<int32_t>()) - 1;

        gf::Vec2I position = corner0;

        for (std::size_t i = 0; i < BarrierCount - 1; ++i) {
          put_barrier(position, gf::Direction::Down, barriers[i]);
          position.y += barriers[i] + 1;

          if (remaining > 0 && random->compute_bernoulli(0.6)) {
            --remaining;
            ++position.y;
          }

          position.x = random->compute_bernoulli(0.5) ? min : max;
        }

        put_barrier(corner1, gf::Direction::Up, barriers.back());
      };

      put_barriers_h(corners[0], corners[1], 0, 1);
      put_barriers_h(corners[2], corners[3], SectionDiameter - 2, SectionDiameter - 1);
      put_barriers_v(corners[0], corners[2], 0, 1);
      put_barriers_v(corners[1], corners[3], SectionDiameter - 2, SectionDiameter - 1);

      // second step: put tombstones and graves

      int missed = 0;
      const gf::Direction tombstone_direction = static_cast<gf::Direction>(random->compute_uniform_integer(4));

      while (missed < MaxGraveMiss) {
        const gf::Vec2I position = random->compute_position(SectionArea.shrink_by(3));

        bool free = true;

        for (const gf::Vec2I neighbor : section.map.compute_8_neighbors_range(position)) {
          if (section.map(neighbor).decoration != MapCellDecoration::None) {
            free = false;
            break;
          }
        }

        if (free) {
          section.map(position).decoration = MapCellDecoration::Grave;
          section.map(position + gf::displacement(tombstone_direction)).decoration = MapCellDecoration::Tombstone;
        } else {
          ++missed;
        }
      }

      return section;
    }

    constexpr int32_t HutSize = 7;

    using HutPlan = Plan<HutSize>;

    constexpr HutPlan Hut0 = {
      "###O###",
      "#   >Z#",
      "#     #",
      "###D###",
      "#    T#",
      "#     #",
      "##D#W##",
    };
    static_assert(check_plan<HutSize>(Hut0));

    constexpr HutPlan Hut1 = {
      "##O####",
      "#   # #",
      "#   D #",
      "#Z< # #",
      "##### #",
      "#T    W",
      "###D###",
    };
    static_assert(check_plan<HutSize>(Hut1));

    const HutPlan& compute_hut_plan(gf::Random* random)
    {
      const int32_t choice = random->compute_uniform_integer(2);

      switch (choice) {
        case 0:
          return Hut0;
        case 1:
          return Hut1;
        default:
          assert(false);
          break;
      }

      return Hut0;
    }

    Place generate_hut_section(MapCellBiome biome, const WorldData& data, gf::Random* random)
    {
      constexpr gf::RectI HutArea = gf::RectI::from_size({ SectionDiameter - HutSize, SectionDiameter - HutSize });

      const gf::Direction direction = static_cast<gf::Direction>(random->compute_uniform_integer(4));
      const gf::Vec2I position = random->compute_position(HutArea);
      const HutPlan& plan = compute_hut_plan(random);

      Place section(SectionDiameter, biome);
      add_building_to_place<HutSize>(plan, position, direction, section, data, random);
      return section;
    }


    Place generate_no_section(MapCellBiome biome, [[maybe_unused]] const WorldData& data, [[maybe_unused]] gf::Random* random)
    {
      Place section(SectionDiameter, biome);
      return section;
    }

  }


  Place generate_section(SectionType type, MapCellBiome biome, const WorldData& data, gf::Random* random)
  {
    switch (type) {
    case SectionType::BanditCamp:
      return generate_no_section(biome, data, random); // TODO
    case SectionType::Cemetery:
      return generate_cemetery_section(biome, data, random);
    case SectionType::Hut:
      return generate_hut_section(biome, data, random);
    case SectionType::MinerCamp:
      return generate_no_section(biome, data, random); // TODO
    case SectionType::Lake:
      return generate_lake_section(biome, data, random);
    case SectionType::Rocks:
      return generate_rocks_section(biome, data, random);
    }

    assert(false);
    return generate_no_section(biome, data, random);
  }

}
