#ifndef FW_MINIMAP_CONSOLE_ENTITY_H
#define FW_MINIMAP_CONSOLE_ENTITY_H

#include <gf2/core/ActionGroup.h>
#include <gf2/core/ActionSettings.h>
#include <gf2/core/ConsoleEntity.h>

namespace fw {
  class FarWest;

  class MinimapConsoleEntity : public gf::ConsoleEntity {
  public:
    MinimapConsoleEntity(FarWest* game);

    void process_event(const gf::Event& event);
    void handle_actions();

    void render(gf::Console& console) override;

  private:
    static gf::ActionGroupSettings compute_settings();

    void zoom_in();
    void zoom_out();

    FarWest* m_game = nullptr;
    gf::ActionGroup m_action_group;
    std::size_t m_zoom_level = 0;
  };

}

#endif // FW_MINIMAP_CONSOLE_ENTITY_H
