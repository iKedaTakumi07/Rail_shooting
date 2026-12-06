#pragma once
#include "../../../Engine/base/Math.h"
#include "../../Loder/stageDataLoad.h"
#include <memory>
#include <vector>
namespace MyEngine {
class Sprite;
}
class IntroUI {
public:
    void Initialize();

    void Update(float progress);

    void Draw();

    void SpritDraw();

public:
    void SetIntroEnd(bool num) { isIntroEnd = num; };
    void SetiskPause(bool num) { iskPause = num; }

private:
    void IntroUpdate();

private:
    // UI(スプライト)
    std::unique_ptr<MyEngine::Sprite> IntroStage;
    std::unique_ptr<MyEngine::Sprite> IntroMission;

    std::vector<std::string> textNumber;

    MyEngine::Vector2 gameReturnBaseSize_ { 1.0f, 1.0f };
    MyEngine::Vector2 resetBaseSize_ { 1.0f, 1.0f };
    MyEngine::Vector2 returnSelectBaseSize_ { 1.0f, 1.0f };

    bool isIntroEnd = false;
    bool isSprite = false;
    bool iskPause = false;

    float Size = 1.0f; // 可変式スケール倍率
    float MaxSize = 1.2f;
    float MinSize = 0.8f;
    float Speed = 0.5f;
};