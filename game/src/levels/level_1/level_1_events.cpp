#include "levels/level_1/level_1.h"

#include <cmath>

namespace rage {
    std::vector<Event> Level1::CreateEvents() {
        return {
            {
                .id = "road-tip",
                .condition = [this] { return GetPlayer().Position().x >= 585 && GetPlayer().Position().x < 2700 && CanSay(); },
                .execute = [this] { Say({.text = "Don't worry, you have the right of way."}); }
            },
            {
                .id = "road-checkpoint",
                .condition = [this] {
                    const auto position = GetPlayer().Position();
                    return position.x >= 2700 && position.x < 3040 && position.y > 1300 && !roadCheckpointReached;
                },
                .execute = [this] {
                    roadCheckpointReached = true;
                    checkpoint = {2700, 1436};
                    SetRespawnPoint(checkpoint);
                    pileupStarted = true;
                    pileupSeconds = -1;
                    StartCrashView();
                    Say({.text = "Awww, look at the little chicken."}, DialoguePolicy::Interrupt);
                }
            },
            {
                .id = "sky-checkpoint",
                .condition = [this] {
                    return GetPlayer().Position().x >= 3740 && GetPlayer().Position().y <= 850 && !skyCheckpointReached;
                },
                .execute = [this] {
                    skyCheckpointReached = true;
                    checkpoint = {3720, 784};
                    SetRespawnPoint(checkpoint);
                    SayCheckpointHint();
                }
            },
            {
                .id = "cloud-checkpoint",
                .condition = [this] {
                    const auto body = GetPlayer().Bounds();
                    const auto cloud = Objects().Get("cloud-1")->Bounds();
                    return GetPlayer().Grounded() && std::abs(body.y + body.height - cloud.y) < 0.1f &&
                           body.x < cloud.x + cloud.width && body.x + body.width > cloud.x;
                },
                .execute = [this] {
                    const auto cloud = Objects().Get("cloud-1")->Position();
                    checkpoint = {cloud.x, cloud.y - GetPlayer().StandingBounds().height};
                    SetRespawnPoint(checkpoint);
                    SayCheckpointHint();
                }
            },
            {
                .id = "pig-warning",
                .condition = [this] { return GetPlayer().Position().x >= 4710 && GetPlayer().Position().x < 6610 && CanSay(); },
                .execute = [this] { Say({.text = "Since when did pigs fly?"}); }
            },
            {
                .id = "slide-announcement",
                .execute = [this] { Say({.text = "Weeeeeeeeee!"}, DialoguePolicy::Interrupt); },
                .matchesNotification = [](const EventNotification &n) { return n.topic == "level1.slide_started"; }
            }
        };
    }
}
