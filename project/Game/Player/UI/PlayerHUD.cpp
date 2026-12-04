#define NOMINMAX

#include "PlayerHUD.h"
#include "../../../Engine/3d/Camera.h"
#include "../../../Engine/base/WinApp.h"
#include "../../Loder/GameScoreManager.h"
#include <algorithm>
#include <cmath>
#include <numbers>

void PlayerHUD::Initialize()
{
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
    playerMaxHpUI_->SetPosition(Vector2(WinApp::KClientWidth / 1280.0f, WinApp::KClientHeight / 720.0f * 12.0f));

    playerHpUI_ = std::make_unique<Sprite>();
    playerHpUI_->Initialize("resources/player/playerHpUI3.png");
    playerHpUI_->SetPosition(Vector2(WinApp::KClientWidth / 1280.0f, WinApp::KClientHeight / 720.0f * 12.0f));

    playerBoostFrameUI_ = std::make_unique<Sprite>();
    playerBoostFrameUI_->Initialize("resources/player/playerBoostFrame.png");
    playerBoostFrameUI_->SetPosition(Vector2(WinApp::KClientWidth / 1280.0f, WinApp::KClientHeight / 720.0f * 48.0f));

    playerBoostGaugeUI_ = std::make_unique<Sprite>();
    playerBoostGaugeUI_->Initialize("resources/player/playerBoostGauge.png");
    playerBoostGaugeUI_->SetPosition(Vector2(WinApp::KClientWidth / 1280.0f, WinApp::KClientHeight / 720.0f * 48.0f));

    playerHpWindowUI_ = std::make_unique<Sprite>();
    playerHpWindowUI_->Initialize("resources/player/playerHpWindowUI.png");
    playerHpWindowUI_->SetPosition(Vector2(WinApp::KClientWidth / 1280.0f, WinApp::KClientHeight / 720.0f));

    // スコア
}

void PlayerHUD::Update(const PlayerHudViewData& data, Camera* camera)
{
    UpdateHpAndBoost(data);
    UpdateReticles(data, camera);
    UpdateScoreUI();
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

    shortReticleSprite_->Draw();
    longReticleSprite_->Draw();
}

void PlayerHUD::UpdateHpAndBoost(const PlayerHudViewData& data)
{
    // 体力ゲージ
    float hpRate = (data.maxHp > 0) ? (static_cast<float>(data.hp) / static_cast<float>(data.maxHp)) : 0.0f;
    playerHpUI_->SetGaugeRateRight(std::clamp(hpRate, 0.0f, 1.0f));

    playerMaxHpUI_->Update();
    playerHpUI_->Update();

    // ブーストゲージ
    float boostRate = 1.0f;
    if (data.isSpeedChange) {
        boostRate = std::clamp(data.speedChangeTimer / std::max(data.speedChangeMaxTimer, 0.0001f), 0.0f, 1.0f);
        playerBoostGaugeUI_->SetTexture("resources/player/playerBoostUsedGauge.png");

        constexpr float kMinAlpha = 0.3f;
        constexpr float kMaxAlpha = 1.0f;
        float t = (std::sin(data.speedChangeTimer * 20.0f) + 1.0f) * 0.5f;
        playerBoostGaugeUI_->SetColor(Vector4(1.0f, 1.0f, 1.0f, kMinAlpha + (kMaxAlpha - kMinAlpha) * t));
    } else if (data.speedChangeCoolTimer > 0.01f) {
        boostRate = 1.0f - std::clamp(data.speedChangeCoolTimer / std::max(data.speedChangeMaxCoolTimer, 0.0001f), 0.0f, 1.0f);
        playerBoostGaugeUI_->SetTexture("resources/player/playerBoostRechargeGauge.png");

        constexpr float kMinAlpha = 0.5f;
        constexpr float kMaxAlpha = 1.0f;
        float t = (std::sin(data.speedChangeCoolTimer * 10.0f) + 1.0f) * 0.5f;
        playerBoostGaugeUI_->SetColor(Vector4(1.0f, 1.0f, 1.0f, kMinAlpha + (kMaxAlpha - kMinAlpha) * t));
    } else {
        boostRate = 1.0f;
        playerBoostGaugeUI_->SetTexture("resources/player/playerBoostGauge.png");
        if (playerBoostGaugeUI_->GetColor().w != 1.0f) {
            playerBoostGaugeUI_->SetColor(Vector4(1.0f, 1.0f, 1.0f, 1.0f));
        }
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

        Vector2 baseSize = chargeReticleSprite_->GetextureSize();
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
    (void)currentScore;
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
        (ndcX + 1.0f) * 0.5f * static_cast<float>(WinApp::KClientWidth),
        (1.0f - ndcY) * 0.5f * static_cast<float>(WinApp::KClientHeight));
}
