#include "PlayerTutorial.h"
#include "../../Engine/2d/Sprite.h"
#include "../../Engine/base/WinApp.h"
#include "../../Engine/io/Input.h"
#include "MainBody/Player.h"
#include <algorithm>

using namespace MyEngine;
void PlayerTutorial::Initialize(Player* player)
{
    player_ = player;
    if (player_) {
        player_->SetTutorialMode(true);
    }

    shouldExitToSelect_ = false;
    p1Cleared_ = false;
    p2Cleared_ = false;
    p3Cleared_ = false;
    prevRolling_ = false;
    rollingCount_ = 0;
    boostBrakeAccumTime_ = 0.0f;

    currentStep_ = TutorialStep::kMoveAvoid;
    if (onStepEnter_) {
        onStepEnter_(currentStep_);
    }

    numberList_ = {
        "resources/UI/number/number0.png",
        "resources/UI/number/number1.png",
        "resources/UI/number/number2.png",
        "resources/UI/number/number3.png",
        "resources/UI/number/number4.png",
        "resources/UI/number/number5.png",
        "resources/UI/number/number6.png",
        "resources/UI/number/number7.png",
        "resources/UI/number/number8.png",
        "resources/UI/number/number9.png",
    };
    constexpr float kGaugeWidth = 400.0f;
    constexpr float kGaugeHeight = 60.0f;
    constexpr float kDigitSize = 48.0f;
    constexpr float kCommaWidth = 12.0f;
    constexpr float kCommaHeight = 48.0f;
    constexpr float kDigitOffsetX = 30.0f;

    const float centerX = WinApp::kClientWidth / 2.0f;
    const float stepY = WinApp::kClientHeight / 8.0f * 1.0f;
    const float gaugeY = WinApp::kClientHeight / 8.0f * 2.0f;

    stepNumberUI_ = std::make_unique<Sprite>();
    stepNumberUI_->Initialize("resources/UI/Game/tutorial/step1UI.png");
    stepNumberUI_->SetPosition(Vector2(centerX, stepY));
    stepNumberUI_->SetAnchorPoint(Vector2(0.5f, 0.5f));

    step5GaugeFrameUI_ = std::make_unique<Sprite>();
    step5GaugeFrameUI_->Initialize("resources/UI/Game/tutorial/step5gaugeFrameUI.png");
    step5GaugeFrameUI_->SetPosition(Vector2(centerX, gaugeY));
    step5GaugeFrameUI_->SetAnchorPoint(Vector2(0.5f, 0.5f));

    step5GaugeUI_ = std::make_unique<Sprite>();
    step5GaugeUI_->Initialize("resources/UI/Game/tutorial/step5gaugeUI.png");
    step5GaugeUI_->SetAnchorPoint(Vector2(0.0f, 0.5f));
    step5GaugeUI_->SetPosition(Vector2(centerX - kGaugeWidth * 0.5f, gaugeY));
    step5GaugeUI_->SetSize(Vector2(0.0f, kGaugeHeight));

    // ブレーキ・ブースト使用時間はゲージと同じ位置で描画順的に最後?に描画
    const char* commaPath = "resources/UI/number/numberComma.png";

    auto initTimeSprites = [&](std::array<std::unique_ptr<Sprite>, 3>& arr, float baseX, float baseY, int sec, int deci) {
        arr[0] = std::make_unique<Sprite>();
        arr[0]->Initialize(numberList_[std::clamp(sec, 0, 9)]);
        arr[0]->SetPosition(Vector2(baseX - 40.0f, baseY));
        arr[0]->SetAnchorPoint(Vector2(0.5f, 0.5f));
        arr[0]->SetSize(Vector2(kDigitSize, kDigitSize));

        arr[1] = std::make_unique<Sprite>();
        arr[1]->Initialize(commaPath);
        arr[1]->SetPosition(Vector2(baseX, baseY));
        arr[1]->SetAnchorPoint(Vector2(0.5f, 0.5f));
        arr[1]->SetSize(Vector2(kCommaWidth, kCommaHeight));

        arr[2] = std::make_unique<Sprite>();
        arr[2]->Initialize(numberList_[std::clamp(deci, 0, 9)]);
        arr[2]->SetPosition(Vector2(baseX + 40.0f, baseY));
        arr[2]->SetAnchorPoint(Vector2(0.5f, 0.5f));
        arr[2]->SetSize(Vector2(kDigitSize, kDigitSize));
    };

    // 現在時間（初期値 0.0）
    initTimeSprites(numberUI_, centerX - 100.0f, gaugeY, 0, 0);

    // 目標時間（kTargetBoostBrakeTime = 4.0）
    int targetTotalTenths = static_cast<int>(kTargetBoostBrakeTime * 10.0f + 0.5f);
    initTimeSprites(maxNumberUI_, centerX + 100.0f, gaugeY, targetTotalTenths / 10, targetTotalTenths % 10);
}

void PlayerTutorial::Update(float deltaTime)
{
    if (!player_) {
        return;
    }

    // ESC で即終了してステージセレクトへ
    auto* input = Input::GetInstance();
    if (input->TriggerKey(DIK_ESCAPE) || input->TriggerButton(XINPUT_GAMEPAD_START)) {
        shouldExitToSelect_ = true;
        currentStep_ = TutorialStep::kFinished;
        return;
    }

    stepNumberUI_->Update();

    switch (currentStep_) {
    case TutorialStep::kMoveAvoid:
        if (p1Cleared_) {
            ChangeStep(TutorialStep::kRapidFire);
        }
        break;
    case TutorialStep::kRapidFire:
        if (p2Cleared_) {
            ChangeStep(TutorialStep::kChargeShot);
        }
        break;
    case TutorialStep::kChargeShot:
        if (p3Cleared_) {
            ChangeStep(TutorialStep::kRolling);
        }
        break;
    case TutorialStep::kRolling:
        UpdateP4Rolling();
        if (rollingCount_ >= kTargetRollingCount) {
            ChangeStep(TutorialStep::kBoostBrake);
        }
        break;
    case TutorialStep::kBoostBrake:
        UpdateP5BoostBrake(deltaTime);
        if (step5GaugeFrameUI_) {
            step5GaugeFrameUI_->Update();
        }
        if (step5GaugeUI_) {
            step5GaugeUI_->Update();
        }

        {
            float clampedTime = std::clamp(boostBrakeAccumTime_, 0.0f, kTargetBoostBrakeTime);
            float progress = clampedTime / kTargetBoostBrakeTime;

            // 進捗率（0.0〜1.0）に応じてゲージ幅を更新
            if (step5GaugeUI_) {
                step5GaugeUI_->SetSize(Vector2(400.0f * progress, 60.0f));
                step5GaugeUI_->Update();
            }
            if (step5GaugeFrameUI_) {
                step5GaugeFrameUI_->Update();
            }

            int totalTenths = static_cast<int>(clampedTime * 10.0f);
            int sec = std::clamp(totalTenths / 10, 0, 9);
            int deci = std::clamp(totalTenths % 10, 0, 9);

            if (numberUI_[0]) {
                numberUI_[0]->SetTexture(numberList_[sec]);
            }
            if (numberUI_[2]) {
                numberUI_[2]->SetTexture(numberList_[deci]);
            }
            for (auto& sp : numberUI_) {
                if (sp) {
                    sp->Update();
                }
            }
            for (auto& sp : maxNumberUI_) {
                if (sp) {
                    sp->Update();
                }
            }
        }

        if (boostBrakeAccumTime_ >= kTargetBoostBrakeTime) {
            shouldExitToSelect_ = true;
            ChangeStep(TutorialStep::kFinished);
        }
        break;
    case TutorialStep::kFinished:
        break;
    }
}

void PlayerTutorial::Draw()
{
    if (currentStep_ == TutorialStep::kFinished) {
        return;
    }

    if (stepNumberUI_) {
        stepNumberUI_->Draw();
    }

    if (currentStep_ == TutorialStep::kBoostBrake) {
        if (step5GaugeFrameUI_) {
            step5GaugeFrameUI_->Draw();
        }
        if (step5GaugeUI_) {
            step5GaugeUI_->Draw();
        }
        for (const auto& sp : numberUI_) {
            if (sp) {
                sp->Draw();
            }
        }
        for (const auto& sp : maxNumberUI_) {
            if (sp) {
                sp->Draw();
            }
        }
    }
}

void PlayerTutorial::ChangeStep(TutorialStep nextStep)
{
    if (currentStep_ == nextStep) {
        return;
    }

    currentStep_ = nextStep;
    prevRolling_ = player_ ? player_->IsRolling() : false;

    if (stepNumberUI_) {
        bool isPad = Input::GetInstance()->IsControllerConnected();
        switch (currentStep_) {
        case TutorialStep::kMoveAvoid:
            stepNumberUI_->SetTexture("resources/UI/Game/tutorial/step1UI.png");

            break;
        case TutorialStep::kRapidFire:
            stepNumberUI_->SetTexture(isPad
                    ? "resources/UI/Game/tutorial/step2controllerUI.png"
                    : "resources/UI/Game/tutorial/step2keyboardUI.png");
            break;
        case TutorialStep::kChargeShot:
            stepNumberUI_->SetTexture(isPad
                    ? "resources/UI/Game/tutorial/step3controllerUI.png"
                    : "resources/UI/Game/tutorial/step3keyboardUI.png");
            break;
        case TutorialStep::kRolling:
            stepNumberUI_->SetTexture(isPad
                    ? "resources/UI/Game/tutorial/step4controllerUI.png"
                    : "resources/UI/Game/tutorial/step4keyboardUI.png");
            break;
        case TutorialStep::kBoostBrake:
            stepNumberUI_->SetTexture(isPad
                    ? "resources/UI/Game/tutorial/step5controllerUI.png"
                    : "resources/UI/Game/tutorial/step5keyboardUI.png");
            break;
        }
    }

    if (onStepEnter_ && currentStep_ != TutorialStep::kFinished) {
        onStepEnter_(currentStep_);
    }
}

void PlayerTutorial::UpdateP4Rolling()
{
    bool isRolling = player_->IsRolling();
    if (isRolling && !prevRolling_) {
        ++rollingCount_;
    }
    prevRolling_ = isRolling;
}

void PlayerTutorial::UpdateP5BoostBrake(float deltaTime)
{
    if (player_->IsSpeedChange()) {
        boostBrakeAccumTime_ += deltaTime;
    }
}
