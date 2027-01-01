#ifndef FW_ADVENTURE_PRIMARY_SCENE_H
#define FW_ADVENTURE_PRIMARY_SCENE_H

#include <gf2/core/ConsoleScene.h>

#include "ContextualConsoleEntity.h"
#include "HeroConsoleEntity.h"
#include "MapConsoleEntity.h"

namespace fw {
  class FarWest;

  class AdventurePrimaryScene : public gf::ConsoleScene {
  public:
    AdventurePrimaryScene(FarWest* game);

    void process_event(const gf::Event& event) override;
    void handle_actions() override;

  private:
    FarWest* m_game = nullptr;

    MapConsoleEntity m_map_element;
    HeroConsoleEntity m_hero_element;
    ContextualConsoleEntity m_contextual_element;
  };


}

#endif // FW_ADVENTURE_PRIMARY_SCENE_H
