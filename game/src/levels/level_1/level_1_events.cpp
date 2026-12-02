#include "levels/level_1/level_1.h"

#include <cmath>

namespace rage {
    std::vector<Event> Level1::CreateEvents() {
        return {
            {
                .id = "sidewalk-tip",
                .condition = [this] { return GetPlayer().Position().x >= 165.0f && GetPlayer().Position().x < 590.0f && CanSay(); },
                .execute = [this] {
                    Say({.text = "Just walk through the bin. It's fine.",
                         .effects = {.holdSeconds = 2.0f, .fadeSeconds = 1.0f}});
                }
            },
            {
                .id = "road-tip",
                .condition = [this] { return GetPlayer().Position().x >= 585.0f && GetPlayer().Position().x < 2700.0f && CanSay(); },
                .execute = [this] {
                    Say({.text = "They'll stop for you. Keep walking.",
                         .effects = {.holdSeconds = 2.5f, .fadeSeconds = 1.0f}});
                }
            },
            {
                .id = "chicken-pileup",
                .condition = [this] { return pileupStarted && GetPlayer().Position().x < 3200.0f && CanSay(); },
                .execute = [this] {
                    Say({.text = "Even the chicken's ahead of you.",
                         .effects = {.holdSeconds = 2.0f, .fadeSeconds = 1.0f}});
                }
            },
            {
                .id = "road-checkpoint",
                .condition = [this] { return pileupSettled && GetPlayer().Position().x >= 2700.0f && !roadCheckpointReached; },
                .execute = [this] {
                    roadCheckpointReached = true;
                    checkpoint = {2700.0f, 1436.0f};
                    Say({.text = "Free stairs. Climb the cars.",
                         .effects = {.holdSeconds = 3.0f, .fadeSeconds = 1.0f}}, DialoguePolicy::Interrupt);
                }
            },
            {
                .id = "sky-checkpoint",
                .condition = [this] {
                    return GetPlayer().Position().x >= 3740.0f && GetPlayer().Position().y <= 850.0f
                        && !skyCheckpointReached;
                },
                .execute = [this] {
                    skyCheckpointReached = true;
                    checkpoint = {3720.0f, 784.0f};
                    Say({.text = "Yellow wires? Get on a cloud.",
                         .effects = {.holdSeconds = 3.0f, .fadeSeconds = 1.0f}}, DialoguePolicy::Interrupt);
                }
            },
            {
                .id = "cloud-checkpoint",
                .condition = [this] {
                    const auto body = GetPlayer().Bounds();
                    const auto cloud = Objects().Get("cloud-1")->Bounds();
                    return GetPlayer().Grounded() && std::abs(body.y + body.height - cloud.y) < 0.1f
                        && body.x < cloud.x + cloud.width && body.x + body.width > cloud.x;
                },
                .execute = [this] {
                    const auto cloud = Objects().Get("cloud-1")->Position();
                    // Respawns stand up, even when this checkpoint was reached crouching.
                    checkpoint = {cloud.x, cloud.y - GetPlayer().StandingBounds().height};
                    Say({.text = "Cloud checkpoint. Try keeping it.",
                         .effects = {.holdSeconds = 2.0f, .fadeSeconds = 1.0f}}, DialoguePolicy::Interrupt);
                }
            },
            {
                .id = "pig-warning",
                .condition = [this] { return GetPlayer().Position().x >= 4710.0f && GetPlayer().Position().x < 6610.0f && CanSay(); },
                .execute = [this] {
                    Say({.text = "S to duck. Don't breathe the green stuff.",
                         .effects = {.holdSeconds = 3.0f, .fadeSeconds = 1.0f}});
                }
            },
            {
                .id = "slide-announcement",
                .execute = [this] {
                    Say({.text = "Slide down. School's right there.",
                         .effects = {.holdSeconds = 2.0f, .fadeSeconds = 1.0f}}, DialoguePolicy::Interrupt);
                },
                .matchesNotification = [](const EventNotification& n) {
                    return n.topic == "level1.slide_started";
                }
            },
            {
                .id = "campus-arrival",
                .condition = [this] {
                    return slideFinished && !campusReached;
                },
                .execute = [this] {
                    campusReached = true;
                    Say({.text = "Door on the right. Go on.",
                         .effects = {.holdSeconds = 5.0f, .fadeSeconds = 1.5f}}, DialoguePolicy::Interrupt);
                }
            },
            {
                .id = "anvil-hit",
                .execute = [this] {
                    Say({.text = "bonk.",
                         .effects = {.holdSeconds = 2.0f, .fadeSeconds = 1.0f}}, DialoguePolicy::Interrupt);
                },
                .matchesNotification = [](const EventNotification& n) {
                    return n.topic == "level1.anvil_hit";
                }
            },
            {
                .id = "obstacle-hit",
                .execute = [this] {
                    Say({.text = "Lost to a bin.",
                         .effects = {.holdSeconds = 1.4f, .fadeSeconds = 0.9f}}, DialoguePolicy::Interrupt);
                },
                .matchesNotification = [](const EventNotification& n) {
                    return n.topic == "level1.obstacle_hit";
                },
                .repeatable = true
            },
            {
                .id = "traffic-hit",
                .execute = [this] {
                    Say({.text = "They didn't stop. My bad.",
                         .effects = {.holdSeconds = 1.4f, .fadeSeconds = 0.9f}}, DialoguePolicy::Interrupt);
                },
                .matchesNotification = [](const EventNotification& n) {
                    return n.topic == "level1.traffic_hit";
                },
                .repeatable = true
            },
            {
                .id = "sky-hit",
                .execute = [this] {
                    Say({.text = "Yeah. Sky's got issues.",
                         .effects = {.holdSeconds = 1.4f, .fadeSeconds = 0.9f}}, DialoguePolicy::Interrupt);
                },
                .matchesNotification = [](const EventNotification& n) {
                    return n.topic == "level1.star_hit"
                        || n.topic == "level1.pig_hit" || n.topic == "level1.pig_gas_hit" || n.topic == "level1.fall_hit";
                },
                .repeatable = true
            },
            {
                .id = "wire-hit",
                .execute = [this] {
                    Say({.text = "Told you. Yellow means jump.",
                         .effects = {.holdSeconds = 1.4f, .fadeSeconds = 0.9f}}, DialoguePolicy::Interrupt);
                },
                .matchesNotification = [](const EventNotification& n) {
                    return n.topic == "level1.wire_hit";
                },
                .repeatable = true
            }
        };
    }
}
