#include "levels/level_3/level_3.h"

namespace rage {
    std::vector<Event> Level3::CreateEvents() {
        return {
            // Phase 1
            {
                .id = "first-anvil",
                .condition = [this] { return AnvilWarningShowing() && InParkour() && quietSeconds >= 1.0f && CanSay(); },
                .execute = [this] {
                    Say({.text = "Anvils in the hallway? Must be a new safety policy.\n"
                                 "Maybe we should just go home.",
                         .effects = {.holdSeconds = 2.5f}});
                }
            },
            {
                .id = "chair-tip",
                .condition = [this] { return StandingOnChair() && InParkour() && CanSay(); },
                .execute = [this] {
                    Say({.text = "Those chairs look perfectly safe.\n"
                                 "They probably passed a safety inspection. Probably.",
                         .effects = {.holdSeconds = 2.0f}});
                }
            },
            {
                .id = "book-tip",
                .condition = [this] { return bookTimers[0] > 0.0f && InParkour() && CanSay(); },
                .execute = [this] {
                    Say({.text = "Library books? Oh, those have been overdue for years.\n"
                                 "I'd hurry if I were you.",
                         .effects = {.holdSeconds = 3.0f}}, DialoguePolicy::Interrupt);
                }
            },
            {
                .id = "book-falls",
                .condition = [this] { return secondsSinceBookFell < 8.0f && InParkour() && quietSeconds >= 1.0f && CanSay(); },
                .execute = [this] {
                    Say({.text = "See? That's what happens when you put your trust in textbooks.\n"
                                 "Maybe take the hint and go home.",
                         .effects = {.holdSeconds = 3.0f}});
                }
            },
            // Phase 2
            {
                .id = "phase-2-start",
                .condition = [this] { return PlayerBetween(0.0f, 3100.0f) && GetPlayer().Position().x >= 1500.0f; },
                .execute = [this] {
                    Say({.text = "Wait. You actually made it past all that?\n"
                                 "Okay. I might have underestimated you.",
                         .effects = {.holdSeconds = 2.5f}}, DialoguePolicy::Interrupt);
                }
            },
            {
                .id = "taunt-start",
                .condition = [this] { return PlayerBetween(0.0f, 3100.0f) && quietSeconds >= 0.5f && CanSay(); },
                .execute = [this] {
                    Say({.text = "Fine. You want to go to class that badly?\n"
                                 "Let's see how badly you want it.",
                         .effects = {.holdSeconds = 2.5f}});
                },
                .dependencies = {"phase-2-start"}
            },
            {
                // The Entity flies to the door.
                .id = "entity-flees",
                .condition = [this] { return !InLectureRoom() && quietSeconds >= 0.3f && CanSay(); },
                .execute = [this] { SendEntityToDoor(); },
                .dependencies = {"taunt-start"}
            },
            {
                .id = "anvil-swerve",
                .condition = [this] { return PlayerBetween(0.0f, 3100.0f) && anvilHasSwerved && quietSeconds >= 0.3f && CanSay(); },
                .execute = [this] {
                    Say({.text = "Oh, did that one just change direction?\n"
                                 "Keep moving. Or stand still for three seconds. Your choice.",
                         .effects = {.holdSeconds = 2.5f}});
                }
            },
            {
                .id = "bird-1-arrives",
                .condition = [this] { return PlayerBetween(0.0f, 3100.0f) && BirdOnScreen(0) && CanSay(); },
                .execute = [this] {
                    Say({.text = "Oh look, a bird! How did he get inside?\n"
                                 "Anyway, he's on my side.",
                         .effects = {.holdSeconds = 2.0f}}, DialoguePolicy::Interrupt);
                }
            },
            {
                .id = "birds-2-3-arrive",
                .condition = [this] { return PlayerBetween(0.0f, 3100.0f) && BirdOnScreen(1) && quietSeconds >= 0.3f && CanSay(); },
                .execute = [this] {
                    Say({.text = "I called for backup. Do you know how cheap birds are to hire?\n"
                                 "A handful of crumbs. No tuition required.",
                         .effects = {.holdSeconds = 2.5f}});
                },
                .dependencies = {"bird-1-arrives"}
            },
            {
                .id = "bird-push",
                .condition = [this] { return PlayerBetween(0.0f, 3100.0f) && birdHasPushed && quietSeconds >= 0.3f && CanSay(); },
                .execute = [this] {
                    Say({.text = "My birds seem to like you.\n"
                                 "They really want you to drop out. Literally.",
                         .effects = {.holdSeconds = 2.5f}});
                }
            },
            // The Entity gets more nervous the closer you get.
            {
                .id = "nervous-1",
                .condition = [this] { return PlayerBetween(2150.0f, 3100.0f) && quietSeconds >= 0.3f && CanSay(); },
                .execute = [this] {
                    Say({.text = "Okay. You can jump. Congratulations. Can we go home now?",
                         .speedMultiplier = 1.65f,
                         .effects = {.holdSeconds = 0.8f}});
                }
            },
            {
                .id = "nervous-2",
                .condition = [this] { return PlayerBetween(2550.0f, 3100.0f) && quietSeconds >= 0.3f && CanSay(); },
                .execute = [this] {
                    Say({.text = "Hey, you're looking a little tired.\nFive minutes wouldn't hurt, right?",
                         .speedMultiplier = 1.65f,
                         .effects = {.holdSeconds = 0.8f}});
                }
            },
            {
                .id = "nervous-3",
                .condition = [this] { return PlayerBetween(2720.0f, 3100.0f) && quietSeconds >= 0.3f && CanSay(); },
                .execute = [this] {
                    Say({.text = "You're not seriously going to make it to your 8:30am, are you?\nCome on. Nobody likes an 8:30am.",
                         .speedMultiplier = 1.65f,
                         .effects = {.holdSeconds = 0.8f}});
                }
            },
            {
                // You climb into the vent and the Entity flies into the lecture hall.
                .id = "vent",
                .condition = [this] { return InVent(); },
                .execute = [this] {
                    SendEntityToRoom();
                    Say({.text = "THE VENT?! Just how badly do you want to go to class?\nWait! No, no, no!",
                         .effects = {.holdSeconds = 2.0f}}, DialoguePolicy::Interrupt);
                }
            },
            {
                .id = "entity-confront",
                .condition = [this] { return !ending && InLectureRoom() && CanSay(); },
                .execute = [this] {
                    Say({.text = "Wait. Just hear me out.\n"
                                 "I'm the part of you that says 'five more minutes.' If you sit down and focus... I'm gone.",
                         .effects = {.holdSeconds = 3.5f}}, DialoguePolicy::Interrupt);
                }
            },
            {
                // Once the confrontation finishes, the Entity fades wherever you are in the room.
                .id = "entity-vanishes",
                .condition = [this] {
                    return !ending && InLectureRoom() && quietSeconds >= 0.5f && CanSay();
                },
                .execute = [this] {
                    entityFading = true;
                    Say({.text = "N-no... wait. Just five more minu--",
                         .effects = {.shakePixels = 3.0f, .shakeHz = 15.0f,
                                     .holdSeconds = 1.0f, .fadeSeconds = 1.0f}},
                        DialoguePolicy::Interrupt);
                },
                .dependencies = {"entity-confront"}
            },
        };
    }
}
