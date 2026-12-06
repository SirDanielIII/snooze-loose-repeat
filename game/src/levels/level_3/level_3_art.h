#pragma once

#include "raylib.h"
#include "engine/resources/resources.h"


namespace rage::level3art {

    void Hallway(const Resources &resources, float hallX, float time);

    void LectureHall(const Resources &resources, float hallX);
    void Vent(float hallX);
    void LectureRoom(const Resources &resources, float roomX, float worldWidth);



    void Floor(Rectangle bounds);
    void TextbookTower(Rectangle bounds);

    void PlaceholderBox(Rectangle bounds);
}
