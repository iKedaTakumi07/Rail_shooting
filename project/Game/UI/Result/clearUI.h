#pragma once
#include <memory>
namespace MyEngine {
class Sprite;
}
class clearUI {
public:
    void Initialize();

    void Update(float clearTimer);

    void Draw();

    void SpritDraw();

private:
    float clearTimer_;

    // UI(スプライト)
    std::unique_ptr<MyEngine::Sprite> MissionCompletedSprite1;
    std::unique_ptr<MyEngine::Sprite> MissionCompletedSprite2;
    std::unique_ptr<MyEngine::Sprite> MissionCompletedSprite3;
    std::unique_ptr<MyEngine::Sprite> MissionCompletedSprite4;
};
