#pragma once

#include "raylib.h"
#include "engine/resources/resources.h"


namespace rage::level3art {

    void Hallway(const Resources &resources, float worldWidth, float hallX, float time);

    void LectureHall(const Resources &resources, float hallX);


    // Stand-in drawings for objects, used until Hunter's sprite for them is in Game Data
    // (set up in Level3::SetUpStandIns).
    void Floor(Rectangle bounds);
    void TextbookTower(Rectangle bounds);
    // A plain grey box, like the game's own placeholder (used for the shaking books).
    void PlaceholderBox(Rectangle bounds);
}
