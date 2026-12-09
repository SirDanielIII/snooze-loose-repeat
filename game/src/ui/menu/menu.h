#pragma once

#include "engine/input/input.h"
#include "ui/slider/slider.h"
#include "ui/theme.h"
#include "raylib.h"
#include "engine/resources/resources.h"
#include <optional>
#include <string>
#include <vector>
#include <variant>

namespace rage {
    enum class ActionKind {
        StartLevel, OpenLevels, OpenSettings, Back, MainMenu, Quit, Resume, RestartCheckpoint, RestartLevel,
        ToggleFullscreen, ToggleFps, ToggleMute, ToggleUnlimitedFps, SetTargetFps, SetVolume, SetMusicVolume, SetSfxVolume,
        // Progression: Continue loads the last played level; New Game
        // and Reset Progress open the shared reset confirmation first.
        ContinueGame, NewGame, ResetProgress, ConfirmNewGame, ConfirmReset, CancelDialog, ConfirmMainMenu,
        ChooseMode, ConfirmRestartLevel, OpenDebugSettings, TogglePostgameDebug
    };

    enum class ConfirmKind { NewGame, ResetProgress, MainMenu, RestartLevel };

    struct Action {
        ActionKind kind;
        int value = 0;
        float scalar = 0.0f;
    };

    enum class ButtonStyle { Filled, Checkbox, BackArrow };

    struct Button {
        std::string label;
        Action action;
        Rectangle bounds;
        Color fill = {8, 137, 177, 255};
        ButtonStyle style = ButtonStyle::Filled;
        bool checked = false;
        float fontSize = 28.0f;
        Color highlight = theme::mint;
        // Disabled buttons (locked levels) stay selectable so their
        // description and preview remain visible, but they cannot be
        // activated by mouse or keyboard. They draw greyed out with a
        // lock icon next to the label.
        bool disabled = false;
    };

    struct SliderItem {
        std::string label;
        ActionKind action;
        Slider slider;
        std::string unit;
        float displayScale = 1.0f;
        std::string zeroText;
        Color highlight = theme::mint;
    };

    using MenuItem = std::variant<Button, SliderItem>;

    class Menu {
    public:
        void SetItems(std::vector<MenuItem> items, bool preserveFocus = false);

        std::optional<Action> Update(const InputFrame &input);

        void Draw(const Resources &resources) const;

        int Selected() const { return selected; }
        const std::vector<MenuItem> &Items() const { return items; }
        bool HoverEntered() const { return hoverEntered; }
        bool Clicked() const { return clicked; }
        bool SliderReleased() const { return sliderReleased; }

    private:
        std::vector<MenuItem> items;
        int selected = 0;
        int hovered = -1;
        bool hoverEntered = false;
        bool clicked = false;
        bool sliderReleased = false;
    };
}
