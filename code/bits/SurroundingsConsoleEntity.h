#ifndef FW_SURROUNDINGS_CONSOLE_ENTITY_H
#define FW_SURROUNDINGS_CONSOLE_ENTITY_H

#include <gf2/core/ConsoleEntity.h>
#include <gf2/core/Event.h>

#include "Date.h"

namespace fw {
  class FarWest;

  class SurroundingsConsoleEntity : public gf::ConsoleEntity {
  public:
    SurroundingsConsoleEntity(FarWest* game);

    void process_event(const gf::Event& event);
    void handle_actions();

    void update(gf::Time time) override;
    void render(gf::Console& console) override;

  private:
    void update_scanning();
    void render_scanning(gf::Console& console);

    FarWest* m_game = nullptr;
    Date m_latest_update = {};

    struct Element {
      char16_t picture;
      std::string name;
      gf::Color foreground;
      gf::Color background;
      gf::Vec2I position;
      int32_t distance;
    };

    std::vector<Element> m_actors;

  };

}

#endif // FW_SURROUNDINGS_CONSOLE_ENTITY_H
