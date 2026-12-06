#include "levels/level_0/level_0.h"

namespace rage {
    void Level0::RegisterEvents()
    {
        for (const std::string room : {"hall", "kitchen"}) {
            Events().RegisterEvent({
                .id = "bait-" + room + "-light",
                .condition = [this] { return phase == Phase::Exploring; },
                .execute = [this, room] {
                    (room == "hall" ? hallLightDropsAt : kitchenLightDropsAt) = ElapsedSeconds() + 0.65f;
                    Objects().Get(room + "-fixture")->SetState("rattle");
                },
                .matchesNotification = [room](const EventNotification &n) {
                    return n.topic == objectEvents::triggerEntered && n.objectId == "bait-" + room + "-light";
                }
            });
            Events().RegisterEvent({
                .id = "loose-" + room + "-light",
                .condition = [this, room] {
                    return ElapsedSeconds() >= (room == "hall" ? hallLightDropsAt : kitchenLightDropsAt);
                },
                .execute = [this, room] {
                    DeactivateObject(room + "-fixture");
                    ActivateObject(room + "-light");
                    StartObjectFall(room + "-light");
                },
                .dependencies = {"bait-" + room + "-light"}
            });
        }
        for (const std::string id : {"hall-light", "kitchen-light", "key-light", "vent-anvil", "falling-shelf"}) Events().RegisterEvent({
            .id = id + "-shatters",
            .execute = [this, id] {
                const auto b = Objects().Get(id)->Bounds();
                if (id == "hall-light" || id == "kitchen-light" || id == "key-light") RequestSound("light_break");
                ShatterObject(id, id == "falling-shelf" ? Color{112, 69, 59, 255} : Color{203, 194, 150, 255}, b.y + b.height);
                if (id == "key-light") {
                    roofBroken = true;
                    DeactivateObject("car-roof-middle");
                    ActivateObject("car-hole");
                    ActivateObject("key-pocket");
                }
            },
            .matchesNotification = [id](const EventNotification &n) {
                return n.topic == objectEvents::actionCompleted && n.objectId == id;
            },
            .runDuringDeath = true
        });
    }
}
