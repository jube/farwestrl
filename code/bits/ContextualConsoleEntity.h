#ifndef FW_CONTEXTUAL_CONSOLE_ENTITY_H
#define FW_CONTEXTUAL_CONSOLE_ENTITY_H

#include <cstdint>

#include <gf2/core/ActionGroup.h>
#include <gf2/core/ActionSettings.h>
#include <gf2/core/ConsoleEntity.h>
#include <gf2/core/Event.h>

#include "InventoryConsoleEntity.h"
#include "JournalConsoleEntity.h"
#include "MinimapConsoleEntity.h"
#include "SurroundingsConsoleEntity.h"

namespace fw {
  class FarWest;

  enum class Context : int32_t {
    Journal,
    Surroundings,
    Minimap,
    Inventory,
  };

  class ContextualConsoleEntity : public gf::ConsoleEntity {
  public:
    ContextualConsoleEntity(FarWest* game);

    void process_event(const gf::Event& event);
    void handle_actions();

    void update(gf::Time time) override;
    void render(gf::Console& console) override;

  private:
    static gf::ActionGroupSettings compute_settings();

    FarWest* m_game = nullptr;
    gf::ActionGroup m_action_group;

    Context m_context = Context::Journal;

    JournalConsoleEntity m_journal;
    SurroundingsConsoleEntity m_surroundings;
    MinimapConsoleEntity m_minimap;
    InventoryConsoleEntity m_inventory;
  };

}

#endif // FW_CONTEXTUAL_CONSOLE_ENTITY_H
