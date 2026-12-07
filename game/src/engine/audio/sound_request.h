#pragma once

#include <string>
#include <algorithm>

namespace rage {
    enum class SoundAction { Play, StopEffects };
    // Gameplay describes audio without depending on the playback device.
    struct SoundRequest {
        std::string id;
        float fadeInSeconds = 0;
        float fadeOutSeconds = 0; // -1: fade from the fade-in peak through the end of the clip.
        float maxSeconds = 0; // 0: use the full clip; otherwise fade and stop within this limit.
        bool fullVolume = false; // Game-over scare only: bypass row volume, sliders and mute.
        SoundAction action = SoundAction::Play;
        bool operator==(const SoundRequest &) const = default;
    };

    inline float SoundVolumeGain(float row, float category, float master, bool fullVolume) {
        return fullVolume ? 1.0f : std::clamp(row * category * master, 0.0f, 1.0f);
    }

    struct SceneSound {
        std::string id;
        float volume = 1;
        float fadeSeconds = 0.2f;
    };

    // -1 fade-out uses the remainder of the clip, peaking exactly at the fade-in time.
    inline float SoundEnvelopeGain(float age, float duration, float fadeInSeconds, float fadeOutSeconds) {
        if (fadeOutSeconds < 0) fadeOutSeconds = std::max(0.0f, duration - fadeInSeconds);
        const float fadeIn = fadeInSeconds > 0 ? std::clamp(age / fadeInSeconds, 0.0f, 1.0f) : 1;
        const float fadeOut = fadeOutSeconds > 0 ? std::clamp((duration - age) / fadeOutSeconds, 0.0f, 1.0f) : 1;
        return std::min(fadeIn, fadeOut);
    }
}
