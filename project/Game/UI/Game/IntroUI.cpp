#include "IntroUI.h"
#include "../../../Game/Loader/StageDataLoad.h"
#include "../Engine/2d/Sprite.h"
#include "../Engine/base/PostProcess.h"

using namespace MyEngine;
void IntroUI::Initialize()
{
    int i = StageDataLoad::GetInstance()->GetloadNumber();

    textNumber_ = {
        "resources/UI/intro/IntroStage0.png",
        "resources/UI/intro/IntroStage1.png",
        "resources/UI/intro/IntroStage2.png"
    };

    int rawStageNum = StageDataLoad::GetInstance()->GetloadNumber();
    size_t safeIndex = static_cast<size_t>(std::clamp(rawStageNum - 1, 0, static_cast<int>(textNumber_.size()) - 1));

    introStage_ = std::make_unique<Sprite>();
    introStage_->Initialize(textNumber_[safeIndex]);
    introStage_->SetPosition(Vector2(WinApp::kClientWidth / 2.0f, WinApp::kClientHeight / 8.0f * 1.0f));
    introStage_->SetAnchorPoint(Vector2(0.5f, 0.5f));

    introMission_ = std::make_unique<Sprite>();
    introMission_->Initialize("resources/UI/intro/IntroMission.png");
    if (safeIndex == 0) {
        introMission_->SetTexture("resources/UI/intro/IntroMission0.png");
    }
    introMission_->SetPosition(Vector2(WinApp::kClientWidth / 2.0f, WinApp::kClientHeight / 8.0f * 3.0f));
    introMission_->SetAnchorPoint(Vector2(0.5f, 0.5f));
}

void IntroUI::Update(float progress)
{
    // -20.0fまでブラーを入れる
    if (progress <= 0.2f) {
        Vector2 Center = { 0.5f, 0.5f }; // 中心位置

        float Blur = 1.0f - (progress * 5.0f);

        PostProcess::GetInstance()->SetRadialBlur(true);
        PostProcess::GetInstance()->SetRadialBlurParam(Center, Blur);
        PostProcess::GetInstance()->SetBlackout(true);
        PostProcess::GetInstance()->SetBlackout(Blur);

    } else {
        PostProcess::GetInstance()->SetRadialBlur(false);
        PostProcess::GetInstance()->SetBlackout(false);
    }

    if (progress <= 0.4f) {
        float t = progress - 0.2f;
        t = std::clamp(t, 0.0f, 0.1f);
        float Height = 0.1f - t;

        PostProcess::GetInstance()->SetLetterbox(true);
        PostProcess::GetInstance()->SetLetterboxHeight(Height);
    } else {
        isSprite_ = true;
        PostProcess::GetInstance()->SetLetterbox(false);
    }

    if (progress <= 0.5f) {
        float t = (progress - 0.4f) * 10.0f;

        introStage_->SetColor(Vector4(1.0f, 1.0f, 1.0f, t));
        introMission_->SetColor(Vector4(1.0f, 1.0f, 1.0f, t));
    }

    if (progress >= 0.95f) {
        float t = (1.0f - progress) * 20.0f;

        introStage_->SetColor(Vector4(1.0f, 1.0f, 1.0f, t));
        introMission_->SetColor(Vector4(1.0f, 1.0f, 1.0f, t));
    }

    introStage_->Update();
    introMission_->Update();
}

void IntroUI::Draw()
{
}

void IntroUI::SpritDraw()
{
    if (!isIntroEnd_ && isSprite_ && !iskPause_) {
        introStage_->Draw();
        introMission_->Draw();
    }
}

void IntroUI::IntroUpdate()
{
}
