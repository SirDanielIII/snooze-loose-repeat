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
            .execute = [this] { DropFromAbove("kitchen-light", 1836); },
            .dependencies = {"bait-kitchen-light"}
        });
        for (const std::string id : {"hall-light", "kitchen-light"}) Events().RegisterEvent({
            .id = id + "-shatters",
            .execute = [this, id] { DeactivateObject(id); },
            .matchesNotification = [id](const EventNotification &n) {
                return n.topic == objectEvents::actionCompleted && n.objectId == id;
            }
        });
        Events().RegisterEvent({
            .id = "loose-garage-pipe",
            .condition = [this] {
                return phase == Phase::Exploring && checkpoint == TutorialCheckpoint::Garage &&
                       GetPlayer().Position().x < 285;
            },
            .execute = [this] { StartObjectFall("garage-pipe"); }
        });
        Events().RegisterEvent({
            .id = "open-car-roof",
            .condition = [this] { return phase == Phase::Exploring; },
            .execute = [this] {
                DeactivateObject("garage-pipe");
                DeactivateObject("roof-panel");
                ActivateObject("key-pocket");
                Tell("Ignore the hole. Nothing in there.");
            },
            .dependencies = {"loose-garage-pipe"},
            .matchesNotification = [](const EventNotification &n) {
                return n.topic == objectEvents::actionCompleted && n.objectId == "garage-pipe";
            }
        });
    }
}
