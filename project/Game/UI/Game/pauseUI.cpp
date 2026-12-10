#include "PauseUI.h"
#include "../Engine/2d/Sprite.h"
#include "../Engine/base/PostProcess.h"
#include "../Engine/io/Input.h"
#include "../Engine/scene/SceneManager.h"

using namespace MyEngine;
void PauseUI::Initialize()
{
    pauseUI1_ = std::make_unique<Sprite>();
    pauseUI1_->Initialize("resources/UI/PauseUI1.png");
    pauseUI1_->SetPosition(Vector2(WinApp::kClientWidth_ / 2.0f, WinApp::kClientHeight_ / 8.0f * 1.0f));
    pauseUI1_->SetAnchorPoint(Vector2(0.5f, 0.5f));

    gameReturn_ = std::make_unique<Sprite>();
    gameReturn_->Initialize("resources/UI/PauseUI2.png");
    gameReturn_->SetPosition(Vector2(WinApp::kClientWidth_ / 2.0f, WinApp::kClientHeight_ / 8.0f * 3.0f));
    gameReturn_->SetAnchorPoint(Vector2(0.5f, 0.5f));

    reset_ = std::make_unique<Sprite>();
    reset_->Initialize("resources/UI/PauseUI3.png");
    reset_->SetPosition(Vector2(WinApp::kClientWidth_ / 2.0f, WinApp::kClientHeight_ / 8.0f * 5.0f));
    reset_->SetAnchorPoint(Vector2(0.5f, 0.5f));

    returnSelect_ = std::make_unique<Sprite>();
    returnSelect_->Initialize("resources/UI/PauseUI4.png");
    returnSelect_->SetPosition(Vector2(WinApp::kClientWidth_ / 2.0f, WinApp::kClientHeight_ / 8.0f * 7.0f));
    returnSelect_->SetAnchorPoint(Vector2(0.5f, 0.5f));

    gameReturnBaseSize_ = gameReturn_->GetSize();
    resetBaseSize_ = reset_->GetSize();
    returnSelectBaseSize_ = returnSelect_->GetSize();

    size_ = 1.0f;
    maxSize_ = 1.2f;
    minSize_ = 0.8f;
    speed_ = 0.5f;
}

void PauseUI::Update()
{
    auto* input = Input::GetInstance();

    if (input->TriggerKey(DIK_ESCAPE) || input->TriggerButton(XINPUT_GAMEPAD_START)) {
        // ポーズ画面ON,OFF
        isPause_ = !isPause_;
        nowChoice_ = isPause_ ? State::kGameReturn : State::kNull;
    }

    // ポーズなら
    if (isPause_) {
        // ブラーを強制解除
        PostProcess::GetInstance()->SetRadialBlur(false);
        PostProcess::GetInstance()->SetBlackout(false);
        PostProcess::GetInstance()->SetLetterbox(false);

        PauseUpdate();
    }

    pauseUI1_->Update();
    gameReturn_->Update();
    reset_->Update();
    returnSelect_->Update();
}

void PauseUI::Draw()
{
}

void PauseUI::SpritDraw()
{
    if (isPause_) {
        pauseUI1_->Draw();
        gameReturn_->Draw();
        reset_->Draw();
        returnSelect_->Draw();
    }
}

void PauseUI::PauseUpdate()
{
    auto* input = Input::GetInstance();
    float deltaTime = SceneManager::GetInstance()->GetDeltaTime();

    size_ += speed_ * deltaTime;

    if (size_ >= maxSize_ || size_ < minSize_) {
        speed_ = speed_ * -1.0f;
    }

    switch (nowChoice_) {
    case PauseUI::State::kGameReturn:

        gameReturn_->SetSize(Vector2(gameReturnBaseSize_.x * size_, gameReturnBaseSize_.y * size_));
        reset_->SetSize(resetBaseSize_);
        returnSelect_->SetSize(returnSelectBaseSize_);

        // ポーズ解除又は移動キー
        if (input->IsControllerConnected()) {
            Vector2 leftStick = input->GetLeftStick();

            bool isStickDown = (leftStick.y < -0.5f) && (prevStickY_ >= -0.5f);
            prevStickY_ = leftStick.y;
            if (isStickDown) {
                nowChoice_ = State::kReset;
            }
        }

        if (input->TriggerKey(DIK_S) || input->TriggerButton(XINPUT_GAMEPAD_DPAD_DOWN)) {
            nowChoice_ = State::kReset;
        } else if (input->TriggerKey(DIK_RETURN) || input->TriggerButton(XINPUT_GAMEPAD_A)) {
            isPause_ = false;
            nowChoice_ = State::kNull;
        }
        break;
    case PauseUI::State::kReset:
        gameReturn_->SetSize(gameReturnBaseSize_);
        reset_->SetSize(Vector2(resetBaseSize_.x * size_, resetBaseSize_.y * size_));
        returnSelect_->SetSize(returnSelectBaseSize_);

        // 再トライ
        if (input->IsControllerConnected()) {
            Vector2 leftStick = input->GetLeftStick();

            bool isStickDown = (leftStick.y < -0.5f) && (prevStickY_ >= -0.5f);
            bool isStickUp = (leftStick.y > 0.5f) && (prevStickY_ <= 0.5f);

            prevStickY_ = leftStick.y;
            if (isStickDown) {
                nowChoice_ = State::kReturnSelect;
            } else if (isStickUp) {
                nowChoice_ = State::kGameReturn;
            }
        }

        if (input->TriggerKey(DIK_W) || input->TriggerButton(XINPUT_GAMEPAD_DPAD_UP)) {
            nowChoice_ = State::kGameReturn;
        } else if (input->TriggerKey(DIK_RETURN) || input->TriggerButton(XINPUT_GAMEPAD_A)) {
            isResetOrder_ = true;
        } else if (input->TriggerKey(DIK_S) || input->TriggerButton(XINPUT_GAMEPAD_DPAD_DOWN)) {
            nowChoice_ = State::kReturnSelect;
        }
        break;
    case PauseUI::State::kReturnSelect:
        gameReturn_->SetSize(gameReturnBaseSize_);
        reset_->SetSize(resetBaseSize_);
        returnSelect_->SetSize(Vector2(returnSelectBaseSize_.x * size_, returnSelectBaseSize_.y * size_));

        // ステージ選択
        if (input->IsControllerConnected()) {
            Vector2 leftStick = input->GetLeftStick();

            bool isStickUp = (leftStick.y > 0.5f) && (prevStickY_ <= 0.5f);

            prevStickY_ = leftStick.y;
            if (isStickUp) {
                nowChoice_ = State::kReset;
            }
        }

        if (input->TriggerKey(DIK_W) || input->TriggerButton(XINPUT_GAMEPAD_DPAD_UP)) {
            nowChoice_ = State::kReset;
        } else if (input->TriggerKey(DIK_RETURN) || input->TriggerButton(XINPUT_GAMEPAD_A)) {
            isSelectOrder_ = true;
        }
        break;
    }
}
