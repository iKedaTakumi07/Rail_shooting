#include "StageSelectUI.h"
#include "../../../Engine/2d/Sprite.h"
#include "../../../Engine/audio/SoundManager.h"
#include "../../../Engine/base/PostProcess.h"
#include "../../../Engine/base/WinApp.h"
#include "../../../Engine/io/Input.h"
#include "../../../Game/Loader/StageDataLoad.h"
#include "../../../Game/SceneTransition.h"
#include "SelectUIObject.h"
#include <algorithm>

using namespace MyEngine;

void StageSelectUI::Initialize(SelectUIObject* selectObject)
{
    // ポインター保持
    selectUIObject_ = selectObject;

    transition_ = std::make_unique<SceneTransition>();
    transition_->Initialize("resources/noise5.png");
    transition_->Start(SceneTransition::State::kIn, 1.0f);

    std::array<std::string, kMaxStage> stageTexturePaths = {
        "resources/UI/SelectUIStage0.png",
        "resources/UI/SelectUIStage1.png",
        "resources/UI/SelectUIStage2.png"
    };

    for (int i = 0; i < kMaxStage; i++) {
        stageSprite_[i] = std::make_unique<Sprite>();
        stageSprite_[i]->Initialize(stageTexturePaths[i]);
        stageSprite_[i]->SetPosition(Vector2(WinApp::kClientWidth / 2.0f, WinApp::kClientHeight / 8.0f));
        stageSprite_[i]->SetAnchorPoint(Vector2(0.5f, 0.5f));
        stageSpriteBaseSize_[i] = stageSprite_[i]->GetSize();
    }

    ui_ = std::make_unique<Sprite>();
    ui_->Initialize("resources/UI/SelectUI1.png");
    ui_->SetPosition(Vector2(0.0f, WinApp::kClientHeight / 8.0f * 6.0f));
    ui_->SetAnchorPoint(Vector2(0.0f, 0.0f));

    stageNumber_ = 1;
    uiAnimTimer_ = 0.0f;
    state_ = State::kSelect;
}

void StageSelectUI::Update(float deltaTime)
{
    switch (state_) {
    case State::kSelect:
        SelectUpdate(deltaTime);
        break;
    case State::kSortie:
        SortieUpdate(deltaTime);
        break;
    case State::kTitleBack:
        TitleBackUpdate(deltaTime);
        break;
    }

    UIAnimationUpdate(deltaTime);
    transition_->Update(deltaTime);

    ui_->Update();
    for (int i = 0; i < kMaxStage; i++) {
        stageSprite_[i]->Update();
    }
}

void StageSelectUI::SpriteDraw()
{
    if (state_ != State::kSelect) {
        return;
    }
    int idx = std::clamp(stageNumber_ - 1, 0, kMaxStage - 1);
    stageSprite_[idx]->Draw();
    ui_->Draw();
}

void StageSelectUI::ChangeStage(int stageIndex)
{
    stageNumber_ = stageIndex;
    if (selectUIObject_) {
        selectUIObject_->ChangeStage(stageIndex);
    }
    uiAnimTimer_ = 0.0f;
}

void StageSelectUI::StartSortie(int stageIndex)
{
    stageNumber_ = stageIndex;
    if (selectUIObject_) {
        selectUIObject_->StartSortie(stageIndex);
    }
}

void StageSelectUI::SelectUpdate(float deltaTime)
{
    if (selectUIObject_ && selectUIObject_->IsMoving()) {
        return;
    }

    auto* input = Input::GetInstance();
    int prevStage = stageNumber_;

    bool isRightTriggered = false;
    bool isLeftTriggered = false;

    if (input->IsControllerConnected()) {
        Vector2 leftStick = input->GetLeftStick();

        if (leftStick.x > 0.5f && prevStickX_ <= 0.5f) {
            isRightTriggered = true;
        }
        if (leftStick.x < -0.5f && prevStickX_ >= -0.5f) {
            isLeftTriggered = true;
        }
        prevStickX_ = leftStick.x;

        if (input->TriggerButton(XINPUT_GAMEPAD_DPAD_RIGHT)) {
            isRightTriggered = true;
        }
        if (input->TriggerButton(XINPUT_GAMEPAD_DPAD_LEFT)) {
            isLeftTriggered = true;
        }

        if (input->TriggerButton(XINPUT_GAMEPAD_A)) {
            state_ = State::kSortie;
            gameChangeTimer_ = kGameChangeTimer;
            StartSortie(stageNumber_);
            StageDataLoad::GetInstance()->SetStage(stageNumber_);
            return;
        }

        if (input->TriggerButton(XINPUT_GAMEPAD_B)) {
            state_ = State::kTitleBack;
            titleChangeTimer_ = 1.0f;
            if (selectUIObject_)
                selectUIObject_->StartTitleBack();
            transition_->Start(SceneTransition::State::kOut, 1.0f);
            return;
        }
    }

    if (input->TriggerKey(DIK_D) || input->TriggerKey(DIK_RIGHTARROW)) {
        isRightTriggered = true;
    }
    if (input->TriggerKey(DIK_A) || input->TriggerKey(DIK_LEFTARROW)) {
        isLeftTriggered = true;
    }

    if (isRightTriggered && stageNumber_ < kMaxStage) {
        stageNumber_++;
    }
    if (isLeftTriggered && stageNumber_ > kMinStageNumber) {
        stageNumber_--;
    }

    if (stageNumber_ != prevStage) {
        ChangeStage(stageNumber_);
    }

    if (input->TriggerKey(DIK_SPACE) || input->TriggerKey(DIK_RETURN)) {
        state_ = State::kSortie;
        SoundManager::GetInstance()->Stop("selectBGM");
        gameChangeTimer_ = kGameChangeTimer;
        StartSortie(stageNumber_);
        StageDataLoad::GetInstance()->SetStage(stageNumber_);
        return;
    }

    if (input->TriggerKey(DIK_BACKSPACE) || input->TriggerKey(DIK_ESCAPE)) {
        state_ = State::kTitleBack;
        SoundManager::GetInstance()->Stop("selectBGM");
        titleChangeTimer_ = 1.0f;
        if (selectUIObject_)
            selectUIObject_->StartTitleBack();
        transition_->Start(SceneTransition::State::kOut, 1.0f);
        return;
    }
}

void StageSelectUI::SortieUpdate(float deltaTime)
{
    // 4 : 出撃状態
    if (static_cast<int>(selectUIObject_->GetSequenceState()) == 4) {
        gameChangeTimer_ -= deltaTime;
    }

    Vector2 center = { 0.5f, 0.5f };
    float blur = 1.0f - (gameChangeTimer_ / kGameChangeTimer);
    if (gameChangeTimer_ <= 0.0f) {
        gameChangeTimer_ = 0.0f;
        blur = 1.0f;

        if (transition_->IsFinished()) {
            isGameChangeFinished_ = true;
        }
    }

    PostProcess::GetInstance()->SetRadialBlur(true);
    PostProcess::GetInstance()->SetRadialBlurParam(center, blur);
    PostProcess::GetInstance()->SetFade(true);
    PostProcess::GetInstance()->SetBlackout(blur);
}

void StageSelectUI::TitleBackUpdate(float deltaTime)
{
    titleChangeTimer_ -= deltaTime;
    if (titleChangeTimer_ <= 0.0f) {
        isTitleBackFinished_ = true;
    }
}

void StageSelectUI::UIAnimationUpdate(float deltaTime)
{
    if (uiAnimTimer_ < kUIAnimDuration) {
        uiAnimTimer_ += deltaTime;
        float t = std::clamp(uiAnimTimer_ / kUIAnimDuration, 0.0f, 1.0f);
        float easedT = EaseOutCubic(t);

        int activeIdx = std::clamp(stageNumber_ - 1, 0, kMaxStage - 1);
        Vector2 baseSize = stageSpriteBaseSize_[activeIdx];
        stageSprite_[activeIdx]->SetSize({ baseSize.x, baseSize.y * easedT });
    }
}
