#include "levels/level_1/level_1.h"

#include <cmath>

namespace rage {
    std::vector<Event> Level1::CreateEvents() {
        return {
            {
                .id = "road-tip",
                .condition = [this] { return GetPlayer().Position().x >= 585 && GetPlayer().Position().x < 2700 && CanSay(); },
                .execute = [this] { Say({.text = "They'll stop for you. Keep walking."}); }
            },
            {
                .id = "road-checkpoint",
                .condition = [this] { return pileupSettled && GetPlayer().Position().x >= 2700 && !roadCheckpointReached; },
                .execute = [this] {
                    roadCheckpointReached = true;
                    checkpoint = {2700, 1436};
                    Say({.text = "Free stairs. Climb the cars."}, DialoguePolicy::Interrupt);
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
                    Say({.text = "Yellow wires? Get on a cloud."}, DialoguePolicy::Interrupt);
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
                }
            },
            {
                .id = "pig-warning",
                .condition = [this] { return GetPlayer().Position().x >= 4710 && GetPlayer().Position().x < 6610 && CanSay(); },
                .execute = [this] { Say({.text = "S to duck. Don't breathe the green stuff."}); }
            },
            {
                .id = "slide-announcement",
                .execute = [this] { Say({.text = "Slide down. Door on the right."}, DialoguePolicy::Interrupt); },
                .matchesNotification = [](const EventNotification &n) { return n.topic == "level1.slide_started"; }
            }
        };
    }
}
