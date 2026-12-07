#include "levels/level_3/level_3.h"

#include <algorithm>
#include <cmath>
#include "engine/graphics/layout.h"
#include "ui/theme.h"
#include "ui/text/text.h"

// The ending: you sit down, the camera shows the empty room and the board, you fall asleep,
// the screen goes black, the Entity says goodbye, then the credits roll.
// Art: "player_sleepy" (eyes shut, Faces right) replaces the player once he falls asleep.
namespace rage {
    namespace {
        constexpr float roomX = 3800.0f;
        constexpr float seatCentre = 4475.0f; // middle of "YOUR SEAT"
        constexpr float viewWidth = worldViewport.width / 2;   // zoom 2
        constexpr float viewHeight = worldViewport.height / 2;
        constexpr float boardViewY = 306.0f;  // view top once panned: the board's message is on screen

        // Timeline, in seconds after sitting down.
        constexpr float panSeconds = 2.5f;
        constexpr float heavyAt = 3.0f;
        constexpr float asleepAt = 5.5f;
        constexpr float fadeAt = 6.5f;
        constexpr float fadeSeconds = 2.0f;
        constexpr float farewellAt = fadeAt + fadeSeconds + 0.6f;

        constexpr float creditsSpeed = 70.0f; // canvas px per second

        struct CreditLine {
            const char *text;
            float size;
            Color color = theme::paper;
            FontRole font = FontRole::Regular;
        };
        // Edit names here. An empty line is a gap.
        constexpr CreditLine credits[] = {
            {"SNOOZE. LOSE. REPEAT.", 56},
            {"", 40},
            {"A game by CISC 320 Group 7", 28},
            {"", 60},
            {"Project Lead", 22, theme::gold},
            {"Daniel Zhuo", 28},
            {"", 40},
            {"Level Architects", 22, theme::gold},
            {"Boaz Park", 28},
            {"Ethan See-To", 28},
            {"Noah Segal", 28},
            {"", 40},
            {"Assistant Programmers", 22, theme::gold},
            {"Kavin Arasu", 28},
            {"Keya Patel", 28},
            {"", 40},
            {"Art Designers", 22, theme::gold},
            {"Kenny Devine", 28},
            {"Hunter Anwar", 28},
            {"", 40},
            {"Music", 30, theme::gold, FontRole::Heading},
            {"", 18},
            {"LEVEL 0", 20, theme::mint},
            {"2AM", 28},
            {"Lud & Schlatts Musical Emporium", 22, theme::muted},
            {"", 24},
            {"LEVEL 1", 20, theme::mint},
            {"At The Fair", 28},
            {"The Green Orbs", 22, theme::muted},
            {"", 24},
            {"LEVEL 2", 20, theme::mint},
            {"Sunset Pier", 28},
            {"Lud & Schlatts Musical Emporium", 22, theme::muted},
            {"", 24},
            {"LEVEL 3", 20, theme::mint},
            {"Wagner - Ride of the Valkyries", 28},
            {"Lud & Schlatts Musical Emporium", 22, theme::muted},
            {"", 24},
            {"MAIN MENU", 20, theme::mint},
            {"TipToes", 28},
            {"Myuu", 22, theme::muted},
            {"", 24},
            {"PAUSE MENU", 20, theme::mint},
            {"10AM", 28},
            {"Lud & Schlatts Musical Emporium", 22, theme::muted},
            {"", 60},
            {"Sound Effects & Additional Assets", 26, theme::gold, FontRole::Heading},
            {"Lovingly stolen from", 22, theme::muted},
            {"Minecraft  /  Lethal Company", 26},
            {"Trap Adventure 2  /  Untitled Goose Game", 26},
            {"Online memes & the wider internet", 24},
            {"", 24},
            {"Original creations belong to their respective creators.", 20, theme::muted},
            {"", 80},
            {"Thanks for playing.", 30},
            {"Now go to class.", 22},
        };

        float CreditsHeight() {
            float height = 0;
            for (const auto &line : credits) height += line.size + 12;
            return height;
        }

        // Seconds until the last credit leaves the top of the screen.
        float RollSeconds() { return (canvasHeight + CreditsHeight()) / creditsSpeed; }

        float Ease(float t) {
            t = std::clamp(t, 0.0f, 1.0f);
            return t * t * (3 - 2 * t);
        }
    }

    void Level3::OnTrigger(GameObject &object) {
        if (object.Id() == "exit-lecture-hall") StartEnding();
        else Level::OnTrigger(object);
    }

    std::string Level3::MusicTrack() const {
        return creditsTime >= RollSeconds() ? "you_win" : Level::MusicTrack();
    }

    void Level3::StartEnding() {
        if (ending) return;
        ending = true;
        endingTime = 0.0f;
        panFrom = {Camera().target.x - viewWidth / 2, Camera().target.y - viewHeight / 2};
        walkingToSeat = true;
        Objects().Remove("punishment-anvil");
    }

    void Level3::UpdateEnding(float dt, const InputFrame &input) {
        if (!ending) {
            // The confrontation has finished; the player need not reach a particular seat.
            if (seatOpen && InLectureRoom()) StartEnding();
            return;
        }
        if (walkingToSeat) {
            const float targetX = seatCentre - GetPlayer().VisualStandingBounds().width / 2;
            if (!AtWalkMark(targetX)) return;
            MutablePlayer().StopHorizontal();
            FacePlayer(Facing::Left);
            walkingToSeat = false;
            panFrom = {Camera().target.x - viewWidth / 2, Camera().target.y - viewHeight / 2};
            return;
        }
        const float before = endingTime;
        endingTime += dt;
        const auto passed = [&](float at) { return before < at && endingTime >= at; };

        if (passed(heavyAt))
            // Typed out a letter at a time like the Entity's lines, a bit slower since he's sleepy.
            Say({.text = "My eyes feel heavy.", .speaker = "You", .speedMultiplier = 0.6f,
                 .effects = {.holdSeconds = 1.5f}}, DialoguePolicy::Interrupt);
        if (endingTime >= farewellAt && !farewellSaid && CanSay()) {
            farewellSaid = true;
            Say({.text = "Heh... see you tomorrow.", .speedMultiplier = 0.6f,
                 .effects = {.shakePixels = 1.5f, .shakeHz = 9.0f,
                             .holdSeconds = 5.0f, .fadeSeconds = 1.0f}}, DialoguePolicy::Interrupt);
            return;
        }
        if (farewellSaid && creditsTime < 0 && CanSay()) creditsTime = 0.0f;
        if (creditsTime < 0) return;

        creditsTime += dt;
        if (!input.confirm) return;
        if (creditsTime < RollSeconds()) creditsTime = RollSeconds(); // Enter skips the roll
        else if (creditsTime >= RollSeconds() + 1.0f) // once the prompt is up: back to the menu
            CompleteLevel();
    }

    InputFrame Level3::PlayerControls(const InputFrame &input) const {
        if (!ending && !roofEntry) return input;
        InputFrame locked{};
        locked.pause = input.pause;
        locked.toggleFullscreen = input.toggleFullscreen;
        if (walkingToSeat)
            locked.move = WalkToward(seatCentre - GetPlayer().VisualStandingBounds().width / 2);
        return locked;
    }

    // Slides from wherever the camera was to the whole classroom, tilted up to the board.
    Rectangle Level3::CameraRegion() const {
        if (!ending || walkingToSeat) return Definition().world;
        const float t = Ease(endingTime / panSeconds);
        return {panFrom.x + (roomX - panFrom.x) * t, panFrom.y + (boardViewY - panFrom.y) * t, viewWidth, viewHeight};
    }

    bool Level3::ShowPlayer() const {
        return !(ending && endingTime >= asleepAt && sleepySpriteFound);
    }

    // Once he's asleep: the eyes-shut player sprite, and z's floating over his head.
    void Level3::DrawSleepingZs(const Resources &resources) const {
        const auto *sleepy = resources.Assets().Find("player_sleepy", "");
        sleepySpriteFound = sleepy != nullptr;
        if (!ending || endingTime < asleepAt) return;
        if (sleepy) {
            const Rectangle body = GetPlayer().VisualBounds();
            resources.Assets().Draw(*sleepy, 0, SnapToPixels({body.x + body.width / 2, body.y + body.height}),
                                    PlayerFacing(), {}, Definition().playerSpriteScale);
        }
        const float t = endingTime - asleepAt;
        for (int i = 0; i < 3; ++i) {
            const float age = std::fmod(t + i * 0.6f, 1.8f);
            resources.DrawText("z", {seatCentre + 10 + age * 10, 570 - age * 22}, 10 + i * 2.0f, 1,
                               Fade(RAYWHITE, 1 - age / 1.8f));
        }
    }

    void Level3::DrawOverlay(const Resources &resources) const {
        if (!ending || endingTime < fadeAt) return;
        const float fade = std::min(1.0f, (endingTime - fadeAt) / fadeSeconds);
        if (fade < 1.0f) {
            DrawRectangleRec(worldViewport, Fade(BLACK, fade));
            return;
        }
        // Black everywhere except the dialogue panel, including speaker transitions.
        if (creditsTime < 0 && DialoguePanelVisible()) {
            DrawRectangle(0, 0, canvasWidth, static_cast<int>(dialogueBounds.y), BLACK);
            DrawRectangle(0, static_cast<int>(dialogueBounds.y + dialogueBounds.height), canvasWidth, canvasHeight, BLACK);
            DrawRectangle(0, 0, static_cast<int>(dialogueBounds.x), canvasHeight, BLACK);
            DrawRectangle(static_cast<int>(dialogueBounds.x + dialogueBounds.width), 0, canvasWidth, canvasHeight, BLACK);
            return;
        }
        DrawRectangle(0, 0, canvasWidth, canvasHeight, BLACK);
        if (creditsTime < 0) return;

        // Credits roll up from the bottom, then "THE END" stays.
        float y = canvasHeight - creditsTime * creditsSpeed;
        for (const auto &line : credits) {
            if (*line.text && y > -line.size && y < canvasHeight) {
                if (std::string_view(line.text) == "SNOOZE. LOSE. REPEAT.")
                    DrawGameTitle(resources, {0, y, canvasWidth, line.size}, line.size);
                else resources.DrawCenteredText(line.text, {80, y, canvasWidth - 160, line.size}, line.size, 1, line.color, line.font);
            }
            y += line.size + 12;
        }
        if (creditsTime < RollSeconds()) return;
        const float alpha = std::min(1.0f, creditsTime - RollSeconds());
        resources.DrawCenteredText("THE END", {0, 360, canvasWidth, 64}, 64, 2, Fade(RAYWHITE, alpha));
        resources.DrawCenteredText("Press Enter to return to the main menu", {0, 470, canvasWidth, 22}, 22, 1,
                                   Fade(GRAY, alpha));
    }
}
