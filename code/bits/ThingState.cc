#include "ThingState.h"

#include "Action.h"

namespace fw {

  std::array<Action, 2> actions_from_thing(const ThingState& thing)
  {
    assert(thing.data);

    switch (thing.data->type) {
      case ThingType::None:
        return { };
      case ThingType::BankDesk:
        // TODO: get money
        return { make_action<DebugAction>("bank"), {} };
      case ThingType::Bed:
        // TODO: rest and sleep
        return { make_action<DebugAction>("rest"), make_action<DebugAction>("sleep") };
      case ThingType::BlackjackTable:
        // TODO: play blackjack
        return { make_action<DebugAction>("play blackjack"), {} };
      case ThingType::HotelDesk:
        // TODO:
        return { make_action<DebugAction>("hotel"), {} };
      case ThingType::MarshalDesk:
        // TODO:
        return { make_action<DebugAction>("marshal"), {} };
      case ThingType::PrayerChair:
        // TODO: pray
        return { make_action<DebugAction>("pray"), {} };
      case ThingType::SaloonChair:
        // TODO: drink
        return { make_action<DebugAction>("drink"), {} };
      case ThingType::SaloonDesk:
        // TODO: drink and talk
        return { make_action<DebugAction>("drink"), make_action<DebugAction>("talk") };
      case ThingType::ShopDesk:
        // TODO: buy things
        return { make_action<DebugAction>("shop"), {} };
      case ThingType::SlotMachine:
        // TODO: play slot machine
        return { make_action<DebugAction>("play slot machine"), {} };
    }

    return { };
  }

}
