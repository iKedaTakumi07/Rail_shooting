#include "ClearUI.h"
#include "../Engine/2d/Sprite.h"
#include "../Engine/base/WinApp.h"

using namespace MyEngine;
void ClearUI::Initialize()
{
    MissionCompletedSprite1 = std::make_unique<MyEngine::Sprite>();
    MissionCompletedSprite1->Initialize("resources/UI/MissionCompleted1.png");
    MissionCompletedSprite1->SetPosition(MyEngine::Vector2(MyEngine::WinApp::kClientWidth_ / 2.0f, MyEngine::WinApp::kClientHeight_ / 2.0f)); // 中心位置
    MissionCompletedSprite1->SetAnchorPoint(MyEngine::Vector2(1.0f, 1.0f));

    MissionCompletedSprite2 = std::make_unique<MyEngine::Sprite>();
    MissionCompletedSprite2->Initialize("resources/UI/MissionCompleted2.png");
    MissionCompletedSprite2->SetPosition(MyEngine::Vector2(MyEngine::WinApp::kClientWidth_ / 2.0f, MyEngine::WinApp::kClientHeight_ / 2.0f)); // 中心位置
    MissionCompletedSprite2->SetAnchorPoint(MyEngine::Vector2(0.0f, 1.0f));

    MissionCompletedSprite3 = std::make_unique<MyEngine::Sprite>();
    MissionCompletedSprite3->Initialize("resources/UI/MissionCompleted3.png");
    MissionCompletedSprite3->SetPosition(MyEngine::Vector2(MyEngine::WinApp::kClientWidth_ / 2.0f, MyEngine::WinApp::kClientHeight_ / 2.0f)); // 中心位置
    MissionCompletedSprite3->SetAnchorPoint(MyEngine::Vector2(1.0f, 0.0f));

    MissionCompletedSprite4 = std::make_unique<MyEngine::Sprite>();
    MissionCompletedSprite4->Initialize("resources/UI/MissionCompleted4.png");
    MissionCompletedSprite4->SetPosition(MyEngine::Vector2(MyEngine::WinApp::kClientWidth_ / 2.0f, MyEngine::WinApp::kClientHeight_ / 2.0f)); // 中心位置
    MissionCompletedSprite4->SetAnchorPoint(MyEngine::Vector2(0.0f, 0.0f));

    clearTimer_ = 0.0f;
}

void ClearUI::Update(float clearTimer)
{
    clearTimer_ = clearTimer;

    MissionCompletedSprite1->Update();
    MissionCompletedSprite2->Update();
    MissionCompletedSprite3->Update();
    MissionCompletedSprite4->Update();
}

void ClearUI::Draw()
{
}

void ClearUI::SpritDraw()
{
    if (clearTimer_ >= 1.0f) {
        MissionCompletedSprite1->Draw();
    }
    if (clearTimer_ >= 1.5f) {
        MissionCompletedSprite2->Draw();
    }
    if (clearTimer_ >= 2.0f) {
        MissionCompletedSprite3->Draw();
    }
    if (clearTimer_ >= 2.5f) {
        MissionCompletedSprite4->Draw();
    }
}
