#include "levels/level_0/level_0.h"

namespace rage {
    void Level0::RegisterEvents()
    {
        Events().RegisterEvent({
            .id = "feet-on-the-floor",
            .condition = [this] { return phase == Phase::Briefing; },
            .execute = [this] {
                phase = Phase::Unsteady;
                phaseStart = ElapsedSeconds();
            },
            .matchesNotification = [this](const EventNotification &n) {
                return n.topic == dialogueEvents::revealCompleted && n.sourceId == briefing;
            }
        });
        Events().RegisterEvent({
            .id = "bait-hall-light",
            .condition = [this] { return phase == Phase::Exploring; },
            .execute = [this] { hallLightDropsAt = ElapsedSeconds() + 0.18f; },
            .matchesNotification = [](const EventNotification &n) {
                return n.topic == objectEvents::triggerEntered && n.objectId == "bait-hall-light";
            }
        });
        Events().RegisterEvent({
            .id = "loose-hall-light",
            .condition = [this] { return ElapsedSeconds() >= hallLightDropsAt; },
            .execute = [this] { DropFromAbove("hall-light", 710); },
            .dependencies = {"bait-hall-light"}
        });
        Events().RegisterEvent({
            .id = "bait-kitchen-light",
            .condition = [this] { return phase == Phase::Exploring; },
            .execute = [this] { kitchenLightDropsAt = ElapsedSeconds() + 0.18f; },
            .matchesNotification = [](const EventNotification &n) {
                return n.topic == objectEvents::triggerEntered && n.objectId == "bait-kitchen-light";
            }
        });
        Events().RegisterEvent({
            .id = "loose-kitchen-light",
            .condition = [this] { return ElapsedSeconds() >= kitchenLightDropsAt; },
            .execute = [this] { DropFromAbove("kitchen-light", 2636); },
            .dependencies = {"bait-kitchen-light"}
        });
        for (const std::string id : {"hall-light", "kitchen-light", "key-light"}) Events().RegisterEvent({
            .id = id + "-shatters",
            .execute = [this, id] {
                const auto b = Objects().Get(id)->Bounds();
                ShatterObject(id, {203, 194, 150, 255}, b.y + b.height);
                if (id == "key-light") ActivateObject("key-pocket");
            },
            .matchesNotification = [id](const EventNotification &n) {
                return n.topic == objectEvents::actionCompleted && n.objectId == id;
            },
            .runDuringDeath = true
        });
        Events().RegisterEvent({
            .id = "key-light-drop",
            .condition = [this] {
                return phase == Phase::Exploring && checkpoint == TutorialCheckpoint::Garage &&
                       GetPlayer().Position().x < 292;
            },
            .execute = [this] { DropFromAbove("key-light", 170); }
        });
    }
}
