#pragma once
#include "../../../Engine/base/Math.h"
#include "../../Loader/StageDataLoad.h"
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
    void SetIntroEnd(bool num) { isIntroEnd_ = num; };
    void SetiskPause(bool num) { iskPause_ = num; }

private:
    void IntroUpdate();

private:
    // UI(スプライト)
    std::unique_ptr<MyEngine::Sprite> introStage_;
    std::unique_ptr<MyEngine::Sprite> introMission_;

    std::vector<std::string> textNumber_;

    MyEngine::Vector2 gameReturnBaseSize_ { 1.0f, 1.0f };
    MyEngine::Vector2 resetBaseSize_ { 1.0f, 1.0f };
    MyEngine::Vector2 returnSelectBaseSize_ { 1.0f, 1.0f };

    bool isIntroEnd_ = false;
    bool isSprite_ = false;
    bool iskPause_ = false;

    float size_ = 1.0f; // 可変式スケール倍率
    float maxSize_ = 1.2f;
    float minSize_ = 0.8f;
    float speed_ = 0.5f;
};