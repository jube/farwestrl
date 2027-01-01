#include "ContextualConsoleEntity.h"

#include <cstdint>
#include <ranges>

#include <gf2/core/ConsoleOperations.h>

#include "FarWest.h"
#include "Settings.h"

namespace fw {

  namespace {

    std::string_view context_title(Context context) {
      switch (context) {
      case Context::Journal:
        return "Journal";
      case Context::Surroundings:
        return "Surroundings";
      case Context::Minimap:
        return "Minimap";
      case Context::Inventory:
        return "Inventory";
      }

      return "";
    }

    constexpr std::u16string_view ContextLetter = u"JSMI";
    constexpr int32_t ContextCount = static_cast<int32_t>(ContextLetter.size());

  }

  ContextualConsoleEntity::ContextualConsoleEntity(FarWest* game)
  : m_game(game)
  , m_action_group(compute_settings())
  , m_journal(game)
  , m_surroundings(game)
  , m_minimap(game)
  , m_inventory(game)
  {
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
    case Context::Inventory:
      m_inventory.process_event(event);
      break;
    }
  }

  void ContextualConsoleEntity::handle_actions()
  {
    using namespace gf::literals;
    if (m_action_group.active("prev")) {
      m_context = static_cast<Context>((static_cast<int32_t>(m_context) + ContextCount - 1) % ContextCount);
    }

    if (m_action_group.active("next")) {
      m_context = static_cast<Context>((static_cast<int32_t>(m_context) + 1) % ContextCount);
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
    case Context::Inventory:
      m_inventory.handle_actions();
      break;
    }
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
    case Context::Inventory:
      m_inventory.update(time);
      break;
    }
  }

  void ContextualConsoleEntity::render(gf::Console& console)
  {
    const gf::ConsoleStyle style = { gf::Gray, gf::Black };
    const gf::ConsoleStyle reverse_style = { gf::Black, gf::Gray };

    gf::console_draw_frame(console, ContextualBox, style, gf::ConsoleMode::Text, "{}", context_title(m_context));

    gf::Vec2I position = { ContextualBoxPosition.x + ContextualBoxSize.x - 1 - ContextCount / 2, ContextualBoxPosition.y };
    uint8_t part = static_cast<uint8_t>(ContextCount % 2);

    for (auto [ index, letter ] : std::views::enumerate(ContextLetter)) {
      if (static_cast<int32_t>(index) == static_cast<int32_t>(m_context)) {
        gf::console_write_text(console, position, part, letter, style);
      } else {
        gf::console_write_text(console, position, part, letter, reverse_style);
      }

      if (part == 1) {
        ++position.x;
      }

      part = 1 - part;
    }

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
    case Context::Inventory:
      m_inventory.render(content);
      break;
    }

    gf::console_blit_to(content, console, ContextualBoxPosition + 1);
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
