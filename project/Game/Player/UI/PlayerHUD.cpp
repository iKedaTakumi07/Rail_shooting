#define NOMINMAX

#include "PlayerHUD.h"
#include "../../../Engine/2d/Sprite.h"
#include "../../../Engine/3d/Camera.h"
#include "../../../Engine/base/WinApp.h"
#include "../../../Engine/io/Input.h"
#include "../../../Engine/scene/SceneManager.h"
#include "../../Loder/GameScoreManager.h"
#include <algorithm>
#include <cmath>
#include <numbers>

using namespace MyEngine;

PlayerHUD::PlayerHUD() = default;
PlayerHUD::~PlayerHUD() = default;

void PlayerHUD::Initialize()
{
    numberList_ = {
        "resources/UI/number/GameNumber0.png",
        "resources/UI/number/GameNumber1.png",
        "resources/UI/number/GameNumber2.png",
        "resources/UI/number/GameNumber3.png",
        "resources/UI/number/GameNumber4.png",
        "resources/UI/number/GameNumber5.png",
        "resources/UI/number/GameNumber6.png",
        "resources/UI/number/GameNumber7.png",
        "resources/UI/number/GameNumber8.png",
        "resources/UI/number/GameNumber9.png"
    };

    shortReticleSprite_ = std::make_unique<Sprite>();
    shortReticleSprite_->Initialize("resources/player/playerReticle.png");
    shortReticleSprite_->SetAnchorPoint(Vector2(0.5f, 0.5f));
    shortReticleSprite_->SetSize({ 64.0f, 64.0f });
    shortReticleSprite_->SetColor(Vector4(1.0f, 1.0f, 1.0f, 0.6f));

    longReticleSprite_ = std::make_unique<Sprite>();
    longReticleSprite_->Initialize("resources/player/playerReticle.png");
    longReticleSprite_->SetAnchorPoint(Vector2(0.5f, 0.5f));
    longReticleSprite_->SetSize({ 48.0f, 48.0f });

    chargeReticleSprite_ = std::make_unique<Sprite>();
    chargeReticleSprite_->Initialize("resources/player/ChargeReticle.png");
    chargeReticleSprite_->SetAnchorPoint(Vector2(0.5f, 0.5f));

    playerMaxHpUI_ = std::make_unique<Sprite>();
    playerMaxHpUI_->Initialize("resources/player/playerHpUI2.png");
    playerMaxHpUI_->SetPosition(Vector2(WinApp::kClientWidth_ / 1280.0f, WinApp::kClientHeight_ / 720.0f * 12.0f));

    playerHpUI_ = std::make_unique<Sprite>();
    playerHpUI_->Initialize("resources/player/playerHpUI3.png");
    playerHpUI_->SetPosition(Vector2(WinApp::kClientWidth_ / 1280.0f, WinApp::kClientHeight_ / 720.0f * 12.0f));

    playerBoostFrameUI_ = std::make_unique<Sprite>();
    playerBoostFrameUI_->Initialize("resources/player/playerBoostFrame.png");
    playerBoostFrameUI_->SetPosition(Vector2(WinApp::kClientWidth_ / 1280.0f, WinApp::kClientHeight_ / 720.0f * 48.0f));

    playerBoostGaugeUI_ = std::make_unique<Sprite>();
    playerBoostGaugeUI_->Initialize("resources/player/playerBoostGauge.png");
    playerBoostGaugeUI_->SetPosition(Vector2(WinApp::kClientWidth_ / 1280.0f, WinApp::kClientHeight_ / 720.0f * 48.0f));

    Vector2 ScorewindouPosOffset = { -48.0f, -36.0f };
    scoreWindowUI_ = std::make_unique<Sprite>();
    scoreWindowUI_->Initialize("resources/player/playerScoreWindowUI.png");
    scoreWindowUI_->SetPosition(Vector2(startX + ScorewindouPosOffset.x, startY + ScorewindouPosOffset.y));

    playerHpWindowUI_ = std::make_unique<Sprite>();
    playerHpWindowUI_->Initialize("resources/player/playerHpWindowUI.png");
    playerHpWindowUI_->SetPosition(Vector2(WinApp::kClientWidth_ / 1280.0f, WinApp::kClientHeight_ / 720.0f));

    playerOperationInstructionsUI_ = std::make_unique<Sprite>();
    playerOperationInstructionsUI_->Initialize("resources/UI/Game/guide_a.png");
    playerOperationInstructionsUI_->SetPosition(Vector2(WinApp::kClientWidth_ / 1280.0f, WinApp::kClientHeight_ / 4.0f * 3.0f));
    playerOperationInstructionsUI_->SetColor(Vector4(1.0f, 1.0f, 1.0f, 0.5f));

    for (size_t i = 0; i < scoreNumber_.size(); ++i) {
        scoreNumber_[i] = std::make_unique<Sprite>();
        scoreNumber_[i]->Initialize(numberList_[0]);
        scoreNumber_[i]->SetPosition(Vector2(startX + (i * size_.x), startY));
        scoreNumber_[i]->SetSize(size_);
    }
}

void PlayerHUD::Update(const PlayerHudViewData& data, Camera* camera)
{
    UpdateHpAndBoost(data);
    UpdateReticles(data, camera);
    UpdateScoreUI();
    UpdateGuide();
}

void PlayerHUD::Draw(bool shouldDrawHud)
{
    if (!shouldDrawHud) {
        return;
    }

    playerHpWindowUI_->Draw();
    playerMaxHpUI_->Draw();
    playerHpUI_->Draw();
    playerBoostFrameUI_->Draw();
    playerBoostGaugeUI_->Draw();

    if (isChargeLocked_) {
        chargeReticleSprite_->Draw();
    }

    playerOperationInstructionsUI_->Draw();

    shortReticleSprite_->Draw();
    longReticleSprite_->Draw();

    scoreWindowUI_->Draw();
    for (size_t i = 0; i < scoreNumber_.size(); ++i) {
        scoreNumber_[i]->Draw();
    }
}

void PlayerHUD::UpdateHpAndBoost(const PlayerHudViewData& data)
{
    totalDeltaTime_ += SceneManager::GetInstance()->GetDeltaTime();
    if (totalDeltaTime_ >= 60.0f) {
        totalDeltaTime_ = 0.0f;
    }

    // 体力ゲージ
    constexpr float kMinHpAlpha = 0.6f;
    constexpr float kMaxAlpha = 1.0f;
    constexpr float kMinAlpha = 0.5f;
    float HpInterval = 50.0f - (static_cast<float>(data.hp) / static_cast<float>(data.maxHp) * 48.0f);
    float hpt = (std::sin(totalDeltaTime_ * HpInterval) + 1.0f) * 0.5f;
    float hpRate = (data.maxHp > 0) ? (static_cast<float>(data.hp) / static_cast<float>(data.maxHp)) : 0.0f;
    playerHpUI_->SetGaugeRateRight(std::clamp(hpRate, 0.0f, 1.0f));
    playerHpUI_->SetColor(Vector4(1.0f, 1.0f, 1.0f, kMinHpAlpha + (kMaxAlpha - kMinHpAlpha) * hpt));
    if (data.hp < 25) {
        playerHpUI_->SetTexture("resources/player/playerHpDangerGauge.png");
    }

    playerMaxHpUI_->Update();
    playerHpUI_->Update();

    // ブーストゲージ
    float boostRate = 1.0f;
    if (data.isSpeedChange) {
        boostRate = std::clamp(data.speedChangeTimer / std::max(data.speedChangeMaxTimer, 0.0001f), 0.0f, 1.0f);
        playerBoostGaugeUI_->SetTexture("resources/player/playerBoostUsedGauge.png");

        constexpr float kMinAlpha = 0.3f;

        float t = (std::sin(data.speedChangeTimer * 20.0f) + 1.0f) * 0.5f;
        playerBoostGaugeUI_->SetColor(Vector4(1.0f, 1.0f, 1.0f, kMinAlpha + (kMaxAlpha - kMinAlpha) * t));
    } else if (data.speedChangeCoolTimer > 0.01f) {
        boostRate = 1.0f - std::clamp(data.speedChangeCoolTimer / std::max(data.speedChangeMaxCoolTimer, 0.0001f), 0.0f, 1.0f);
        playerBoostGaugeUI_->SetTexture("resources/player/playerBoostRechargeGauge.png");

        float t = (std::sin(data.speedChangeCoolTimer * 10.0f) + 1.0f) * 0.5f;
        playerBoostGaugeUI_->SetColor(Vector4(1.0f, 1.0f, 1.0f, kMinAlpha + (kMaxAlpha - kMinAlpha) * t));
    } else {
        boostRate = 1.0f;
        playerBoostGaugeUI_->SetTexture("resources/player/playerBoostGauge.png");
        float BoostInterval = 2.0f;
        float BoostT = (std::sin(totalDeltaTime_ * BoostInterval) + 1.0f) * 0.5f;
        playerBoostGaugeUI_->SetColor(Vector4(1.0f, 1.0f, 1.0f, kMinAlpha + (kMaxAlpha - kMinAlpha) * BoostT));
    }

    playerBoostGaugeUI_->SetGaugeRateRight(boostRate);
    playerBoostFrameUI_->Update();
    playerBoostGaugeUI_->Update();
    playerHpWindowUI_->Update();
}

void PlayerHUD::UpdateReticles(const PlayerHudViewData& data, Camera* camera)
{
    shortReticleSprite_->SetPosition(WorldToScreen(data.shortReticleWorldPos, camera));
    shortReticleSprite_->Update();

    longReticleSprite_->SetPosition(WorldToScreen(data.longReticleWorldPos, camera));
    longReticleSprite_->Update();

    isChargeLocked_ = data.isChargeLocked;
    if (isChargeLocked_) {
        chargeReticleSprite_->SetPosition(WorldToScreen(data.lockonTargetWorldPos, camera));

        float progress = std::clamp(data.chargeProgress, 0.0f, 1.0f);
        float easeT = progress * progress * progress; // EaseInCubic

        constexpr float kStartScale = 1.5f;
        constexpr float kEndScale = 1.0f;
        float currentScale = kStartScale + (kEndScale - kStartScale) * easeT;

        constexpr float kMaxRotateZ = static_cast<float>(std::numbers::pi) * 2.0f;
        float currentRotateZ = (1.0f - easeT) * kMaxRotateZ;

        Vector2 baseSize = chargeReticleSprite_->GetTextureSize();
        chargeReticleSprite_->SetSize({ baseSize.x * currentScale, baseSize.y * currentScale });
        chargeReticleSprite_->SetRotation(currentRotateZ);

        if (progress <= 0.15f) {
            chargeReticleSprite_->SetColor(Vector4(1.0f, 1.0f, 1.0f, 0.0f));
        } else if (progress >= 1.0f) {
            chargeReticleSprite_->SetColor(Vector4(1.0f, 0.2f, 0.2f, 1.0f));
        } else {
            chargeReticleSprite_->SetColor(Vector4(1.0f, 1.0f, 1.0f, 1.0f));
        }
    }
    chargeReticleSprite_->Update();
}

void PlayerHUD::UpdateScoreUI()
{
    int currentScore = GameScoreManager::GetInstance()->GetTotalScore();
    scoreWindowUI_->Update();

    if (preScore_ == currentScore) {
        for (size_t i = 0; i < scoreNumber_.size(); ++i) {
            scoreNumber_[i]->Update();
        }
        return;
    }

    // 数字の更新
    std::array<int32_t, 3> digits;
    digits[0] = currentScore / 100; // 百の位
    digits[1] = (currentScore / 10) % 10; // 十の位
    digits[2] = currentScore % 10; // 一の位
    for (size_t i = 0; i < scoreNumber_.size(); ++i) {
        scoreNumber_[i]->SetTexture(numberList_[digits[i]]);
        scoreNumber_[i]->SetSize(size_);
        scoreNumber_[i]->SetPosition(Vector2(startX + (i * size_.x), startY));
        scoreNumber_[i]->Update();
    }

    preScore_ = currentScore;
}

void PlayerHUD::UpdateGuide()
{
    InputDeviceType type = Input::GetInstance()->GetLastInputDevice();
    InputDeviceType preType = Input::GetInstance()->GetPreLastInputDevice();

    if (type == InputDeviceType::DirectInput) {
        playerOperationInstructionsUI_->SetTexture("resources/UI/Game/guide_a.png");
    } else if (type == InputDeviceType::XInput) {
        playerOperationInstructionsUI_->SetTexture("resources/UI/Game/guide_b.png");
    }

    playerOperationInstructionsUI_->Update();
}

// 他のクラスで使う場合Mathに移動検討
Vector2 PlayerHUD::WorldToScreen(const Vector3& worldPos, Camera* camera) const
{
    if (!camera) {
        return Vector2(0.0f, 0.0f);
    }

    const Matrix4x4& vp = camera->GetViewProjectionMatrix();
    float x = worldPos.x * vp.m[0][0] + worldPos.y * vp.m[1][0] + worldPos.z * vp.m[2][0] + vp.m[3][0];
    float y = worldPos.x * vp.m[0][1] + worldPos.y * vp.m[1][1] + worldPos.z * vp.m[2][1] + vp.m[3][1];
    float w = worldPos.x * vp.m[0][3] + worldPos.y * vp.m[1][3] + worldPos.z * vp.m[2][3] + vp.m[3][3];

    if (w <= 0.0f) {
        return Vector2(0.0f, 0.0f);
    }

    float ndcX = x / w;
    float ndcY = y / w;

    return Vector2(
        (ndcX + 1.0f) * 0.5f * static_cast<float>(WinApp::kClientWidth_),
        (1.0f - ndcY) * 0.5f * static_cast<float>(WinApp::kClientHeight_));
}
