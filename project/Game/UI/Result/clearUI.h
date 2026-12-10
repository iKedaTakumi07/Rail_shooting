#pragma once
#include <memory>
namespace MyEngine {
class Sprite;
}
class ClearUI {
public:
    void Initialize();

    void Update(float clearTimer);

    void Draw();

    void SpritDraw();

private:
    float clearTimer_;

    // UI(スプライト)
    std::unique_ptr<MyEngine::Sprite> missionCompletedSprite1_;
    std::unique_ptr<MyEngine::Sprite> missionCompletedSprite2_;
    std::unique_ptr<MyEngine::Sprite> missionCompletedSprite3_;
    std::unique_ptr<MyEngine::Sprite> missionCompletedSprite4_;
};
