#include "ContextualConsoleEntity.h"

#include <gf2/core/ConsoleOperations.h>

#include "FarWest.h"
#include "Settings.h"

namespace fw {

  namespace {

    constexpr gf::Vec2I ContextualContentSize = ContextualBoxSize - 2;

    std::string_view context_title(Context context) {
      switch (context) {
      case Context::Journal:
        return "Journal";
      case Context::Surroundings:
        return "Surroundings";
      case Context::Minimap:
        return "Minimap";
      }

      return "";
    }

    const uint32_t ContextCount = 3;

  }

  ContextualConsoleEntity::ContextualConsoleEntity(FarWest* game)
  : m_game(game)
  , m_action_group(compute_settings())
  , m_journal(game)
  , m_surroundings(game)
  , m_minimap(game)
  {
  }

  void ContextualConsoleEntity::update(gf::Time time)
  {
    switch (m_context) {
    case Context::Journal:
      m_journal.update(time);
      break;
    case Context::Surroundings:
      m_surroundings.update(time);
      break;
    case Context::Minimap:
      m_minimap.update(time);
      break;
    }
  }

  void ContextualConsoleEntity::render(gf::Console& console)
  {
    gf::console_draw_frame(console, ContextualBox, { gf::Gray, gf::Black }, gf::ConsoleMode::Text, "{}", context_title(m_context));

    gf::Console content(ContextualContentSize);

    switch (m_context) {
    case Context::Journal:
      m_journal.render(content);
      break;
    case Context::Surroundings:
      m_surroundings.render(content);
      break;
    case Context::Minimap:
      m_minimap.render(content);
      break;
    }

    gf::console_blit_to(content, console, ContextualBoxPosition + 1);
  }

  void ContextualConsoleEntity::process_event(const gf::Event& event)
  {
    m_action_group.process_event(event);

    switch (m_context) {
    case Context::Journal:
      m_journal.process_event(event);
      break;
    case Context::Surroundings:
      m_surroundings.process_event(event);
      break;
    case Context::Minimap:
      m_minimap.process_event(event);
      break;
    }
  }

  void ContextualConsoleEntity::handle_actions()
  {
    using namespace gf::literals;
    if (m_action_group.active("prev")) {
      m_context = static_cast<Context>((static_cast<uint32_t>(m_context) + ContextCount - 1) % ContextCount);
    }

    if (m_action_group.active("next")) {
      m_context = static_cast<Context>((static_cast<uint32_t>(m_context) + 1) % ContextCount);
    }

    m_action_group.reset();

    switch (m_context) {
    case Context::Journal:
      m_journal.handle_actions();
      break;
    case Context::Surroundings:
      m_surroundings.handle_actions();
      break;
    case Context::Minimap:
      m_minimap.handle_actions();
      break;
    }
  }

  gf::ActionGroupSettings ContextualConsoleEntity::compute_settings()
  {
    using namespace gf::literals;
    gf::ActionGroupSettings settings;

    settings.actions.emplace("prev"_id, gf::instantaneous_action().add_scancode_control(gf::Scancode::LeftBracket));
    settings.actions.emplace("next"_id, gf::instantaneous_action().add_scancode_control(gf::Scancode::RightBracket));

    return settings;
  }

}
