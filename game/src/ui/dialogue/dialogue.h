#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>
#include "raylib.h"
#include "engine/resources/resources.h"
#include <functional>

namespace rage {
    struct DialogueEffects {
        float shakePixels = 0;
        float shakeHz = 12;
        float holdSeconds = 0;
        float fadeSeconds = 0; // Zero keeps the message visible until replaced.
    };

    // Owns one complete message, including all lines. Rendering never changes reveal state.
    class Typewriter {
    public:
        void Replace(std::string text);

        void Reset();

        void Complete();

        void Update(float dt);

        void SetSpeed(float charactersPerSecond);
        void SetEffects(DialogueEffects settings);
        void BeginFadeIn() { fadeInFrom = 0; age = 0; }
        bool HoldComplete() const { return IsComplete() && timeFullyVisible >= effects.holdSeconds && (fadeInFrom >= 1 || age >= fadeInSeconds); }
        bool FadesOut() const { return effects.fadeSeconds > 0; }
        float Opacity() const;
        Vector2 TextOffset() const;

        bool IsComplete() const { return revealed == boundaries.size(); }
        const std::string &Text() const { return text; }
        std::size_t VisibleBytes() const { return revealed == 0 ? 0 : boundaries[revealed - 1]; }
        std::string_view VisibleText() const { return std::string_view(text).substr(0, VisibleBytes()); }

    private:
        std::string text;
        std::vector<std::size_t> boundaries;
        std::size_t revealed = 0;
        double fraction = 0.0;
        float speed = 40.0f;
        DialogueEffects effects;
        static constexpr double fadeInSeconds = 0.35;
        float fadeInFrom = 1;
        double age = 0;
        double timeFullyVisible = 0;
    };

    // Returns a UTF-8 codepoint boundary (ASCII is the common case for this scaffold).
    std::size_t NextCharacter(std::string_view text, std::size_t offset);

    struct TextLine {
        std::size_t begin;
        std::size_t end;
    };

    using TextMeasure = std::function<float(std::string_view)>;

    std::vector<TextLine> WrapText(std::string_view text, float width, const TextMeasure &measure);

    class DialogueBox {
    public:
        Typewriter writer;

        void Draw(const Resources &resources, Rectangle bounds, const char *speaker = "The Entity", float fontSize = 20.0f,
                  bool allowSkip = true, float opacityMultiplier = 1.0f) const;
    };
}
