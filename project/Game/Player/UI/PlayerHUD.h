#pragma once
#include "../../../Engine/2d/Sprite.h"
#include "../../../Engine/3d/Camera.h"
#include "../../../Engine/base/Math.h"
#include "../../../Engine/base/WinApp.h"
#include <array>
#include <memory>

struct PlayerHudViewData {
    int hp = 0;
    int maxHp = 1;

    bool isSpeedChange = false;
    float speedChangeTimer = 0.0f;
    float speedChangeMaxTimer = 1.0f;
    float speedChangeCoolTimer = 0.0f;
    float speedChangeMaxCoolTimer = 1.0f;

    Vector3 shortReticleWorldPos = { 0.0f, 0.0f, 0.0f };
    Vector3 longReticleWorldPos = { 0.0f, 0.0f, 0.0f };

    bool isChargeLocked = false;
    Vector3 lockonTargetWorldPos = { 0.0f, 0.0f, 0.0f };
    float chargeProgress = 0.0f; // 0.0f ~ 1.0f
};

class PlayerHUD {
public:
    void Initialize();
    void Update(const PlayerHudViewData& data, Camera* camera);
    void Draw(bool shouldDrawHud);

private:
    void UpdateHpAndBoost(const PlayerHudViewData& data);
    void UpdateReticles(const PlayerHudViewData& data, Camera* camera);
    void UpdateScoreUI(); // 画面右上のスコアUI更新用フック
    Vector2 WorldToScreen(const Vector3& worldPos, Camera* camera) const;

private:
    // レティクルUI
    float TotalDeltaTime_;
    std::unique_ptr<Sprite> shortReticleSprite_;
    std::unique_ptr<Sprite> longReticleSprite_;
    std::unique_ptr<Sprite> chargeReticleSprite_;
    bool isChargeLocked_ = false;

    // ステータスゲージUI
    std::unique_ptr<Sprite> playerMaxHpUI_;
    std::unique_ptr<Sprite> playerHpUI_;
    std::unique_ptr<Sprite> playerBoostGaugeUI_;
    std::unique_ptr<Sprite> playerBoostFrameUI_;
    std::unique_ptr<Sprite> playerHpWindowUI_;

    // スコアUI
    // 文字のスペース
    Vector2 size = { 32.0f, 40.0f };
    float startX = WinApp::KClientWidth - (size.x * 3.0f);
    float startY = WinApp::KClientHeight / WinApp::KClientHeight;

    int preScore_ = 0;
    std::array<std::string, 10> numberList_; // マクロもどき
    std::array<std::unique_ptr<Sprite>, 3> ScoreNumber_;
    std::unique_ptr<Sprite> ScoreWindowUI_;

    // 操作UI(基本半透明)
};