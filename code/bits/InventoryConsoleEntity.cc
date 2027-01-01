#include "InventoryConsoleEntity.h"

#include <gf2/core/ConsoleOperations.h>

#include "Settings.h"
#include "FarWest.h"
#include "Styles.h"
#include "WorldHelpers.h"

namespace fw {

  namespace {

    static_assert(ItemListConsoleSize.x == ItemPreviewConsoleSize.x);

    constexpr gf::Vec2I InventoryConsoleSize = { ItemListConsoleSize.x, ItemListConsoleSize.y + ItemPreviewConsoleSize.y + 1 };
    static_assert(InventoryConsoleSize == ContextualContentSize);

    constexpr int32_t InventorySeparatorSize = ContextualContentSize.x;
    constexpr gf::Vec2I InventorySeparatorPosition = { 0, ItemListConsoleSize.y };

    constexpr gf::Vec2I InventoryListPosition = { 0, 0 };
    constexpr gf::Vec2I InventoryPreviewPosition = { 0, ItemListConsoleSize.y + 1 };

  }

  BasicInventoryConsoleEntity::BasicInventoryConsoleEntity(FarWest* game)
  : m_list_entity(game)
  , m_list_console(ItemListConsoleSize)
  , m_preview_entity(game)
  , m_preview_console(ItemPreviewConsoleSize)
  {
  }

  void BasicInventoryConsoleEntity::set_inventory(const InventoryState* state)
  {
    m_list_entity.set_inventory(state);
  }

  std::optional<int32_t> BasicInventoryConsoleEntity::current_index() const
  {
    return m_list_entity.current_index();
  }

  void BasicInventoryConsoleEntity::update(gf::Time time)
  {
    m_preview_entity.set_item(m_list_entity.current_item());

    m_list_entity.update(time);
    m_preview_entity.update(time);
  }

  void BasicInventoryConsoleEntity::render(gf::Console& console)
  {
    m_preview_entity.set_item(m_list_entity.current_item());

    const gf::ConsoleStyle& style = ui_default_style();

    gf::console_clear(console, style);

    m_list_entity.render(m_list_console);
    gf::console_blit_to(m_list_console, console, InventoryListPosition);

    gf::console_draw_horizontal_line(console, InventorySeparatorPosition, InventorySeparatorSize, gf::gray(0.25f));

    m_preview_entity.render(m_preview_console);
    gf::console_blit_to(m_preview_console, console, InventoryPreviewPosition);
  }

  /*
   * InventoryConsoleEntity
   */

  InventoryConsoleEntity::InventoryConsoleEntity(FarWest* game)
  : BasicInventoryConsoleEntity(game)
  , m_game(game)
  , m_action_group(compute_settings())
  {
  }

  void InventoryConsoleEntity::process_event(const gf::Event& event)
  {
    m_action_group.process_event(event);
  }

  void InventoryConsoleEntity::handle_actions()
  {
    using namespace gf::literals;

    if (m_action_group.active("prev_item"_id)) {
      prev_item();
    }

    if (m_action_group.active("next_item"_id)) {
      next_item();
    }

    if (m_action_group.active("prev_page"_id)) {
      prev_page();
    }

    if (m_action_group.active("next_page"_id)) {
      next_page();
    }

    if (m_action_group.active("equip"_id)) {
      std::optional<int32_t> maybe_index = current_index();

      if (maybe_index.has_value()) {
        equip_hero(*m_game->model(), maybe_index.value());
      }
    }

    m_action_group.reset();
  }

  void InventoryConsoleEntity::update(gf::Time time)
  {
    update_inventory();
    BasicInventoryConsoleEntity::update(time);
  }

  void InventoryConsoleEntity::render(gf::Console& console)
  {
    update_inventory();
    BasicInventoryConsoleEntity::render(console);
  }

  gf::ActionGroupSettings InventoryConsoleEntity::compute_settings()
  {
    using namespace gf::literals;
    gf::ActionGroupSettings settings;

    settings.actions.emplace("prev_item"_id, gf::instantaneous_action().add_scancode_control(gf::Scancode::PageUp));
    settings.actions.emplace("next_item"_id, gf::instantaneous_action().add_scancode_control(gf::Scancode::PageDown));
    settings.actions.emplace("prev_page"_id, gf::instantaneous_action().add_scancode_control(gf::Scancode::F11));
    settings.actions.emplace("next_page"_id, gf::instantaneous_action().add_scancode_control(gf::Scancode::F12));

    settings.actions.emplace("equip"_id, gf::instantaneous_action().add_keycode_control(gf::Keycode::E));

    return settings;
  }

  void InventoryConsoleEntity::update_inventory()
  {
    set_inventory(&m_game->state()->hero().component.from<ActorType::Human>().inventory);
  }


}
