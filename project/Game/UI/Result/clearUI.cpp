#include "ClearUI.h"
#include "../Engine/2d/Sprite.h"
#include "../Engine/base/WinApp.h"

using namespace MyEngine;
void ClearUI::Initialize()
{
    missionCompletedSprite1_ = std::make_unique<MyEngine::Sprite>();
    missionCompletedSprite1_->Initialize("resources/UI/MissionCompleted1.png");
    missionCompletedSprite1_->SetPosition(MyEngine::Vector2(MyEngine::WinApp::kClientWidth_ / 2.0f, MyEngine::WinApp::kClientHeight_ / 2.0f)); // 中心位置
    missionCompletedSprite1_->SetAnchorPoint(MyEngine::Vector2(1.0f, 1.0f));

    missionCompletedSprite2_ = std::make_unique<MyEngine::Sprite>();
    missionCompletedSprite2_->Initialize("resources/UI/MissionCompleted2.png");
    missionCompletedSprite2_->SetPosition(MyEngine::Vector2(MyEngine::WinApp::kClientWidth_ / 2.0f, MyEngine::WinApp::kClientHeight_ / 2.0f)); // 中心位置
    missionCompletedSprite2_->SetAnchorPoint(MyEngine::Vector2(0.0f, 1.0f));

    missionCompletedSprite3_ = std::make_unique<MyEngine::Sprite>();
    missionCompletedSprite3_->Initialize("resources/UI/MissionCompleted3.png");
    missionCompletedSprite3_->SetPosition(MyEngine::Vector2(MyEngine::WinApp::kClientWidth_ / 2.0f, MyEngine::WinApp::kClientHeight_ / 2.0f)); // 中心位置
    missionCompletedSprite3_->SetAnchorPoint(MyEngine::Vector2(1.0f, 0.0f));

    missionCompletedSprite4_ = std::make_unique<MyEngine::Sprite>();
    missionCompletedSprite4_->Initialize("resources/UI/MissionCompleted4.png");
    missionCompletedSprite4_->SetPosition(MyEngine::Vector2(MyEngine::WinApp::kClientWidth_ / 2.0f, MyEngine::WinApp::kClientHeight_ / 2.0f)); // 中心位置
    missionCompletedSprite4_->SetAnchorPoint(MyEngine::Vector2(0.0f, 0.0f));

    clearTimer_ = 0.0f;
}

void ClearUI::Update(float clearTimer)
{
    clearTimer_ = clearTimer;

    missionCompletedSprite1_->Update();
    missionCompletedSprite2_->Update();
    missionCompletedSprite3_->Update();
    missionCompletedSprite4_->Update();
}

void ClearUI::Draw()
{
}

void ClearUI::SpritDraw()
{
    if (clearTimer_ >= 1.0f) {
        missionCompletedSprite1_->Draw();
    }
    if (clearTimer_ >= 1.5f) {
        missionCompletedSprite2_->Draw();
    }
    if (clearTimer_ >= 2.0f) {
        missionCompletedSprite3_->Draw();
    }
    if (clearTimer_ >= 2.5f) {
        missionCompletedSprite4_->Draw();
    }
}
