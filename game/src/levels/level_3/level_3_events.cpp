#include "levels/level_3/level_3.h"

namespace rage {
    std::vector<Event> Level3::CreateEvents() {
        return {
            // Phase 1
            {
                .id = "first-anvil",
                .condition = [this] { return AnvilWarningShowing() && InParkour() && quietSeconds >= 1.0f && CanSay(); },
                .execute = [this] {
                    Say({.text = "Is that... an anvil? In a school?\n"
                                 "Weird.",
                         .effects = {.holdSeconds = 2.5f, .fadeSeconds = 1.0f}});
                }
            },
            {
                .id = "chair-tip",
                .condition = [this] { return StandingOnChair() && InParkour() && CanSay(); },
                .execute = [this] {
                    Say({.text = "Classroom chairs. Famously stable.\n"
                                 "Nobody has ever fallen off one. Ever.",
                         .effects = {.holdSeconds = 2.0f, .fadeSeconds = 1.0f}});
                }
            },
            {
                .id = "book-tip",
                .condition = [this] { return bookTimers[0] > 0.0f && InParkour(); },
                .execute = [this] {
                    Say({.text = "Oh, those are library books. Very thin. Very overdue.\n"
                                 "I don't think they were built to hold a person.",
                         .effects = {.holdSeconds = 3.0f, .fadeSeconds = 1.0f}}, DialoguePolicy::Interrupt);
                }
            },
            {
                .id = "book-falls",
                .condition = [this] { return secondsSinceBookFell < 8.0f && InParkour() && quietSeconds >= 1.0f && CanSay(); },
                .execute = [this] {
                    Say({.text = "See? Books can't hold you up.\n"
                                 "Maybe that's a sign. The sign says \"go home.\"",
                         .effects = {.holdSeconds = 3.0f, .fadeSeconds = 1.0f}});
                }
            },
            {
                .id = "first-death",
                .condition = [this] { return secondsSinceDeath >= 0.5f && secondsSinceDeath < 5.0f && InParkour(); },
                .execute = [this] {
                    Say({.text = "Ouch. That looked like it hurt.\n"
                                 "Your bed doesn't hurt. Just saying.",
                         .effects = {.holdSeconds = 2.0f, .fadeSeconds = 1.0f}}, DialoguePolicy::Interrupt);
                }
            },
            // Phase 2
            {
                .id = "phase-2-start",
                .condition = [this] { return GetPlayer().Position().x >= 1500.0f; },
                .execute = [this] {
                    Say({.text = "WAIT. You actually got past the books?!\n"
                                 "That was supposed to be the hard part!",
                         .effects = {.shakePixels = 2.0f, .holdSeconds = 2.5f, .fadeSeconds = 0.5f}}, DialoguePolicy::Interrupt);
                }
            },
            {
                .id = "taunt-start",
                .condition = [this] { return quietSeconds >= 0.5f && CanSay(); },
                .execute = [this] {
                    Say({.text = "Fine. FINE. You think you've won?\n"
                                 "You haven't even seen my final form, student.",
                         .effects = {.holdSeconds = 2.5f, .fadeSeconds = 0.5f}});
                },
                .dependencies = {"phase-2-start"}
            },
            {
                // The Entity flies to the door.
                .id = "entity-flees",
                .condition = [this] { return quietSeconds >= 0.3f && CanSay(); },
                .execute = [this] { SendEntityToDoor(); },
                .dependencies = {"taunt-start"}
            },
            {
                .id = "anvil-swerve",
                .condition = [this] { return anvilHasSwerved && quietSeconds >= 0.3f && CanSay(); },
                .execute = [this] {
                    Say({.text = "Standing still? In MY hallway? Bad idea.\n"
                                 "Stop for three seconds and the anvils come looking for you.",
                         .effects = {.shakePixels = 1.0f, .holdSeconds = 2.5f, .fadeSeconds = 0.5f}});
                }
            },
            {
                .id = "anvil-laugh",
                .execute = [this] {
                    const char *laughs[] = {
                        "HAHAHAHA! Did you see your FACE?!",
                        "AHAHA! Oh, that one's going in my highlight reel.",
                        "Bonk! Hehehe... BONK!",
                    };
                    Say({.text = laughs[anvilDeaths % 3], .effects = {.shakePixels = 2.0f, .holdSeconds = 1.5f, .fadeSeconds = 0.5f}},
                        DialoguePolicy::Interrupt);
                    ++anvilDeaths;
                },
                // When a Phase 2 anvil hits you.
                .matchesNotification = [](const EventNotification &n) {
                    return n.topic == objectEvents::hazardHit && n.objectId.starts_with("drop-");
                },
                .repeatable = true,
                .runDuringDeath = true
            },
            {
                .id = "bird-1-arrives",
                .condition = [this] { return BirdOnScreen(0); },
                .execute = [this] {
                    Say({.text = "Oh look, a pigeon! Indoors! Isn't he cute?\n"
                                 "He's on my side, by the way.",
                         .effects = {.holdSeconds = 2.0f, .fadeSeconds = 0.5f}}, DialoguePolicy::Interrupt);
                }
            },
            {
                .id = "birds-2-3-arrive",
                .condition = [this] { return BirdOnScreen(1) && quietSeconds >= 0.3f && CanSay(); },
                .execute = [this] {
                    Say({.text = "I called for backup! Pigeons work for crumbs, you know.\n"
                                 "Unlike SOME people, who work for a degree.",
                         .effects = {.shakePixels = 1.0f, .holdSeconds = 2.5f, .fadeSeconds = 0.5f}});
                },
                .dependencies = {"bird-1-arrives"}
            },
            {
                .id = "bird-death",
                .condition = [this] { return birdKilledYou && secondsSinceDeath >= 0.5f; },
                .execute = [this] {
                    Say({.text = "HAHA! Pecked right off! Good bird. Very good bird.\n"
                                 "He gets an extra crumb tonight.",
                         .effects = {.shakePixels = 2.0f, .holdSeconds = 2.0f, .fadeSeconds = 0.5f}}, DialoguePolicy::Interrupt);
                }
            },
            {
                .id = "bird-push",
                .condition = [this] { return birdHasPushed && quietSeconds >= 0.3f && CanSay(); },
                .execute = [this] {
                    Say({.text = "Say hi to my pigeons! They skipped class too.\n"
                                 "They would LOVE for you to skip it with them.",
                         .effects = {.holdSeconds = 2.5f, .fadeSeconds = 0.5f}});
                }
            },
            // The Entity gets more nervous the closer you get.
            {
                .id = "nervous-1",
                .condition = [this] { return PlayerBetween(2150.0f, 3400.0f) && quietSeconds >= 0.3f && CanSay(); },
                .execute = [this] {
                    Say({.text = "Okay, okay. You can jump. Big deal.",
                         .effects = {.holdSeconds = 1.5f, .fadeSeconds = 0.5f}});
                }
            },
            {
                .id = "nervous-2",
                .condition = [this] { return PlayerBetween(2550.0f, 3400.0f) && quietSeconds >= 0.3f && CanSay(); },
                .execute = [this] {
                    Say({.text = "Hey, uh... why not take a little break?\nStanding still is REALLY nice.",
                         .effects = {.shakePixels = 1.0f, .holdSeconds = 1.5f, .fadeSeconds = 0.5f}});
                }
            },
            {
                .id = "nervous-3",
                .condition = [this] { return PlayerBetween(2850.0f, 3400.0f) && quietSeconds >= 0.3f && CanSay(); },
                .execute = [this] {
                    Say({.text = "Y-you'll NEVER make it to 8:30!\nI am the snooze button made flesh! ...I think.",
                         .effects = {.shakePixels = 2.0f, .holdSeconds = 1.5f, .fadeSeconds = 0.5f}});
                }
            },
            {
                .id = "nervous-4",
                .condition = [this] { return PlayerBetween(3150.0f, 3400.0f) && quietSeconds >= 0.3f && CanSay(); },
                .execute = [this] {
                    Say({.text = "Stop getting closer! I mean it!\nThe door's locked anyway! HA!",
                         .effects = {.shakePixels = 3.0f, .holdSeconds = 1.5f, .fadeSeconds = 0.5f}});
                }
            },
            {
                // You climb into the vent and the Entity flies into the lecture hall.
                .id = "vent",
                .condition = [this] { return InVent(); },
                .execute = [this] {
                    SendEntityToRoom();
                    Say({.text = "The VENT?! Who goes through the VENT?!\nStop! STOP! ...please?",
                         .effects = {.shakePixels = 3.0f, .holdSeconds = 2.0f, .fadeSeconds = 0.5f}}, DialoguePolicy::Interrupt);
                }
            },
            {
                .id = "entity-confront",
                .condition = [this] { return InLectureRoom(); },
                .execute = [this] {
                    Say({.text = "Wait. Please wait. I've been trying to stop you this whole time.\n"
                                 "If you go in there and actually focus... I disappear.",
                         .effects = {.holdSeconds = 3.5f, .fadeSeconds = 1.0f}}, DialoguePolicy::Interrupt);
                }
            },
            {
                // You walk past it and it fades away behind you; your seat opens.
                .id = "entity-vanishes",
                .condition = [this] {
                    return quietSeconds >= 0.5f && CanSay() && GetPlayer().Position().x > entityPosition.x + 40;
                },
                .execute = [this] {
                    entityFading = true;
                    seatOpen = true;
                    ActivateObject("exit-lecture-hall");
                    Say({.text = "No-- no-- just five more minu--",
                         .effects = {.holdSeconds = 1.5f, .fadeSeconds = 1.0f}});
                },
                .dependencies = {"entity-confront"}
            },
            {

                .id = "books-reset",
                .execute = [this] {
                    ResetBooks();
                    ResetFallingObjects();
                    ResetDroppingAnvils();
                    if (secondsSinceBirdPush < 2.0f) birdKilledYou = true;
                    ResetBirds();
                    ++deaths;
                    secondsSinceDeath = 0.0f;
                },
                .matchesNotification = [](const EventNotification &n) { return n.topic == objectEvents::hazardHit; },
                .repeatable = true,
                .runDuringDeath = true // the death animation is playing when you get hit
            },
        };
    }
}
