#include "ui/menu/menu.h"
#include "ui/theme.h"
#include "ui/text/text.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace rage {
    namespace {
        Rectangle ItemBounds(const MenuItem &item) {
            if (const auto *button = std::get_if<Button>(&item)) return button->bounds;
            return std::get<SliderItem>(item).slider.Bounds();
        }

        bool Contains(Rectangle bounds, Vector2 point) {
            return point.x >= bounds.x && point.x <= bounds.x + bounds.width
                   && point.y >= bounds.y && point.y <= bounds.y + bounds.height;
        }
    }

    void Menu::SetItems(std::vector<MenuItem> next, bool preserveFocus) {
        items = std::move(next);
        selected = preserveFocus && !items.empty() ? std::clamp(selected, 0, static_cast<int>(items.size()) - 1) : 0;
        if (!preserveFocus) hovered = -1;
    }

    std::optional<Action> Menu::Update(const InputFrame &input) {
        hoverEntered = clicked = sliderReleased = false;
        int nextHovered = -1;
        for (int i = 0; i < static_cast<int>(items.size()); ++i) {
            const auto *button = std::get_if<Button>(&items[i]);
            if ((!button || !button->disabled) && Contains(ItemBounds(items[i]), input.mouse)) {
                nextHovered = i;
                break;
            }
        }
        const bool overButton = nextHovered >= 0 && std::holds_alternative<Button>(items[nextHovered]);
        hoverEntered = overButton && nextHovered != hovered;
        clicked = input.click && overButton;
        hovered = nextHovered;
        if (items.empty()) return std::nullopt;
        const int count = static_cast<int>(items.size());
        bool dragging = false;
        for (int i = 0; i < count; ++i) {
            if (auto *item = std::get_if<SliderItem>(&items[i]); item && item->slider.IsDragging()) {
                selected = i;
                dragging = true;
                break;
            }
        }
        // Keep pointer capture on the same slider until the button is released.
        if (!dragging) {
            // Vertical navigation is spatial: Up/Down moves to the nearest
            // item in that direction, preferring the closest row and then
            // the closest horizontal position. A row's primary item (e.g.
            // Level Select, to the right of New Game) therefore wins over
            // a side item when moving vertically from above or below.
            const auto moveVertical = [&](int direction) {
                const Rectangle current = ItemBounds(items[selected]);
                const float currentX = current.x + current.width / 2;
                const float currentY = current.y + current.height / 2;
                int best = -1;
                float bestScore = 0;
                for (int i = 0; i < count; ++i) {
                    if (i == selected) continue;
                    const Rectangle bounds = ItemBounds(items[i]);
                    const float dy = (bounds.y + bounds.height / 2 - currentY) * direction;
                    if (dy <= 0.5f) continue;
                    const float dx = std::abs(bounds.x + bounds.width / 2 - currentX);
                    const float score = dy + dx * 0.25f;
                    if (best < 0 || score < bestScore) {
                        best = i;
                        bestScore = score;
                    }
                }
                if (best >= 0) selected = best;
            };
            // Left/Right moves within the current row only.
            const auto moveHorizontal = [&](int direction) {
                const Rectangle current = ItemBounds(items[selected]);
                const float currentX = current.x + current.width / 2;
                const float currentY = current.y + current.height / 2;
                int best = -1;
                float bestScore = 0;
                for (int i = 0; i < count; ++i) {
                    if (i == selected) continue;
                    const Rectangle bounds = ItemBounds(items[i]);
                    if (std::abs(bounds.y + bounds.height / 2 - currentY) > 1.0f) continue;
                    const float dx = (bounds.x + bounds.width / 2 - currentX) * direction;
                    if (dx <= 0.5f) continue;
                    if (best < 0 || dx < bestScore) {
                        best = i;
                        bestScore = dx;
                    }
                }
                if (best >= 0) selected = best;
            };
            if (input.up) moveVertical(-1);
            if (input.down) moveVertical(1);
            if (input.decrease) moveHorizontal(-1);
            if (input.increase) moveHorizontal(1);
            if (input.mouseMoved || input.click)
                for (int i = 0; i < count; ++i)
                    if (Contains(ItemBounds(items[i]), input.mouse)) {
                        selected = i;
                        break;
                    }
        }
        if (auto *slider = std::get_if<SliderItem>(&items[selected])) {
            const bool wasDragging = slider->slider.IsDragging();
            const bool changed = slider->slider.Update(input, true);
            sliderReleased = wasDragging && !slider->slider.IsDragging();
            if (changed) return Action{slider->action, 0, slider->slider.Value()};
        } else if (const auto *button = std::get_if<Button>(&items[selected])) {
            // A disabled button can be selected (so its description and
            // preview stay visible) but never activated, by mouse or key.
            if (button->disabled) return std::nullopt;
            if (input.confirm || (input.click && Contains(button->bounds, input.mouse))) {
                clicked = true;
                return button->action;
            }
        }
        return std::nullopt;
    }

    void Menu::Draw(const Resources &resources) const {
        const Color cream = theme::paper;
        for (int i = 0; i < static_cast<int>(items.size()); ++i) {
            const bool focused = i == selected;
            if (const auto *slider = std::get_if<SliderItem>(&items[i])) {
                const Rectangle bounds = slider->slider.Bounds();
                DrawTextFit(resources, slider->label, {bounds.x, bounds.y - 88, bounds.width, 28}, 24, cream);
                const std::string valueText = slider->slider.Value() == 0.0f && !slider->zeroText.empty()
                                                  ? slider->zeroText
                                                  : std::to_string(static_cast<int>(std::round(slider->slider.Value() * slider->displayScale))) + slider->unit;
                DrawTextFit(resources, valueText, {bounds.x, bounds.y - 52, bounds.width, 30}, 26, RAYWHITE);
                slider->slider.Draw(focused, slider->highlight);
                continue;
            }
            const auto &button = std::get<Button>(items[i]);
            const auto bounds = button.bounds;
            if (button.style == ButtonStyle::BackArrow) {
                DrawTriangle({bounds.x, bounds.y + bounds.height / 2},
                             {bounds.x + bounds.width, bounds.y + bounds.height}, {bounds.x + bounds.width, bounds.y},
                             focused ? cream : button.fill);
                continue;
            }
            if (button.style == ButtonStyle::Checkbox) {
                const Rectangle box = {bounds.x, bounds.y + (bounds.height - 48) / 2, 48, 48};
                DrawRectangleRec(box, button.checked ? button.fill : theme::background);
                DrawRectangleLinesEx(box, 2.0f, theme::border);
                if (focused) DrawRectangleLinesEx({box.x - 4, box.y - 4, box.width + 8, box.height + 8}, 2.0f, button.highlight);
                if (button.checked) {
                    DrawLineEx({box.x + 11, box.y + 24}, {box.x + 21, box.y + 34}, 4, theme::background);
                    DrawLineEx({box.x + 21, box.y + 34}, {box.x + 38, box.y + 14}, 4, theme::background);
                }
                DrawTextFit(resources, button.label, {bounds.x + 70, bounds.y + (bounds.height - button.fontSize) / 2, bounds.width - 70, button.fontSize},
                            button.fontSize, focused ? cream : RAYWHITE);
                continue;
            }
            if (button.disabled) {
                DrawRectangleRec(bounds, Color{52, 52, 66, 255});
            } else if (!resources.DrawArt(ArtId::Button, bounds, ArtFit::Stretch)) {
                DrawRectangleRec(bounds, button.fill);
            }
            DrawRectangleLinesEx(bounds, focused ? 3.0f : 1.0f, focused ? button.highlight : theme::border);
            if (focused) DrawRectangle(static_cast<int>(bounds.x), static_cast<int>(bounds.y), 6, static_cast<int>(bounds.height), button.highlight);
            // A disabled button draws a small padlock next to its label.
            float labelOffset = 0;
            if (button.disabled) {
                const float lockX = bounds.x + 22;
                const float lockY = bounds.y + bounds.height / 2;
                DrawRing({lockX, lockY - 3}, 5, 8, 180, 360, 12, theme::muted);
                DrawRectangleRec({lockX - 8, lockY - 3, 16, 13}, theme::muted);
                labelOffset = 18;
            }
            const float textWidth = bounds.width - 30 - labelOffset;
            float fit = button.fontSize;
            Vector2 size = resources.MeasureText(button.label, fit, 1);
            while (fit > 10 && size.x > textWidth) {
                fit = std::max(10.0f, std::min(fit - 1, std::floor(fit * textWidth / size.x)));
                size = resources.MeasureText(button.label, fit, 1);
            }
            resources.DrawText(button.label, {bounds.x + labelOffset + (bounds.width - labelOffset - size.x) / 2,
                                              bounds.y + (bounds.height - size.y) / 2},
                               fit, 1, button.disabled ? theme::muted : RAYWHITE);
        }
    }
}
