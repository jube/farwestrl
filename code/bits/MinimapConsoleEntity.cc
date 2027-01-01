#include "MinimapConsoleEntity.h"

#include <gf2/core/ConsoleOperations.h>

#include "FarWest.h"
#include "MapRuntime.h"
#include "Settings.h"

namespace fw {

  MinimapConsoleEntity::MinimapConsoleEntity(FarWest* game)
  : m_game(game)
  , m_action_group(compute_settings())
  {
  }

  void MinimapConsoleEntity::process_event(const gf::Event& event)
  {
    m_action_group.process_event(event);
  }

  void MinimapConsoleEntity::handle_actions()
  {
    using namespace gf::literals;

    if (m_action_group.active("zoom_in"_id)) {
      zoom_in();
    }

    if (m_action_group.active("zoom_out"_id)) {
      zoom_out();
    }

    m_action_group.reset();
  }

  void MinimapConsoleEntity::render(gf::Console& console)
  {
    const Location location = m_game->state()->hero().location();
    const FloorMap& map = m_game->runtime()->map.from_floor(location.floor);
    const Minimap& minimap = map.minimaps[m_zoom_level];
    gf::Console minimap_console = minimap.console;

    const gf::Vec2I hero_position = location.position / minimap.factor;

    gf::console_write_picture(minimap_console, hero_position, u'@', gf::Black);

    for (const gf::Vec2I position : minimap.explored.position_range()) {
      gf::console_write_background(minimap_console, position, gf::gray(minimap.explored(position)), gf::ConsoleEffect::multiply());
    }

    const gf::Vec2I console_size = console.size();
    const int32_t min_extent = std::min(console_size.x, console_size.y);
    const gf::RectI hero_box = gf::RectI::from_center_size(hero_position, { min_extent, min_extent });

    gf::console_blit_to(minimap_console, console, hero_box, (console_size - min_extent) / 2);
  }

  gf::ActionGroupSettings MinimapConsoleEntity::compute_settings()
  {
    using namespace gf::literals;
    gf::ActionGroupSettings settings;

    settings.actions.emplace("zoom_in"_id, gf::instantaneous_action().add_scancode_control(gf::Scancode::NumpadPlus).add_scancode_control(gf::Scancode::F11));
    settings.actions.emplace("zoom_out"_id, gf::instantaneous_action().add_scancode_control(gf::Scancode::NumpadMinus).add_scancode_control(gf::Scancode::F12));

    return settings;
  }

  void MinimapConsoleEntity::zoom_in()
  {
    if (m_zoom_level > 0) {
      --m_zoom_level;
    }
  }

  void MinimapConsoleEntity::zoom_out()
  {
    if (m_zoom_level < MinimapCount - 1) {
      ++m_zoom_level;
    }
  }

}
