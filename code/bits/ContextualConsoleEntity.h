#ifndef FW_CONTEXTUAL_CONSOLE_ENTITY_H
#define FW_CONTEXTUAL_CONSOLE_ENTITY_H

#include <cstdint>

#include <gf2/core/ActionGroup.h>
#include <gf2/core/ActionSettings.h>
#include <gf2/core/ConsoleEntity.h>
#include <gf2/core/Event.h>

#include "JournalConsoleEntity.h"
#include "MinimapConsoleEntity.h"
#include "SurroundingsConsoleEntity.h"

namespace fw {
  class FarWest;

  enum class Context : uint32_t {
    Journal,
    Surroundings,
    Minimap,
  };

  class ContextualConsoleEntity : public gf::ConsoleEntity {
  public:
    ContextualConsoleEntity(FarWest* game);

    void update(gf::Time time) override;
    void render(gf::Console& console) override;

    void process_event(const gf::Event& event);
    void handle_actions();

  private:
    static gf::ActionGroupSettings compute_settings();

    FarWest* m_game = nullptr;
    gf::ActionGroup m_action_group;

    Context m_context = Context::Journal;

    JournalConsoleEntity m_journal;
    SurroundingsConsoleEntity m_surroundings;
    MinimapConsoleEntity m_minimap;
  };

}

#endif // FW_CONTEXTUAL_CONSOLE_ENTITY_H
