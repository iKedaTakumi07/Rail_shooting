#pragma once
#include "../../../Engine/base/Math.h"
#include "../../../Engine/base/WinApp.h"
#include <array>
#include <memory>

namespace MyEngine {
class Sprite;
class Camera;
}

struct PlayerHudViewData {
    int hp = 0;
    int maxHp = 1;

    bool isSpeedChange = false;
    float speedChangeTimer = 0.0f;
    float speedChangeMaxTimer = 1.0f;
    float speedChangeCoolTimer = 0.0f;
    float speedChangeMaxCoolTimer = 1.0f;

    MyEngine::Vector3 shortReticleWorldPos = { 0.0f, 0.0f, 0.0f };
    MyEngine::Vector3 longReticleWorldPos = { 0.0f, 0.0f, 0.0f };

    bool isChargeLocked = false;
    MyEngine::Vector3 lockonTargetWorldPos = { 0.0f, 0.0f, 0.0f };
    float chargeProgress = 0.0f; // 0.0f ~ 1.0f
};

class PlayerHUD {
public:
    PlayerHUD();
    ~PlayerHUD();

    void Initialize();
    void Update(const PlayerHudViewData& data, MyEngine::Camera* camera);
    void Draw(bool shouldDrawHud);

private:
    void UpdateHpAndBoost(const PlayerHudViewData& data);
    void UpdateReticles(const PlayerHudViewData& data, MyEngine::Camera* camera);
    void UpdateScoreUI(); // 画面右上のスコアUI更新用フック
    void UpdateGuide();

    MyEngine::Vector2 WorldToScreen(const MyEngine::Vector3& worldPos, MyEngine::Camera* camera) const;

private:
    // レティクルUI
    float totalDeltaTime_ = 0.0f;
    std::unique_ptr<MyEngine::Sprite> shortReticleSprite_;
    std::unique_ptr<MyEngine::Sprite> longReticleSprite_;
    std::unique_ptr<MyEngine::Sprite> chargeReticleSprite_;
    bool isChargeLocked_ = false;

    // ステータスゲージUI
    std::unique_ptr<MyEngine::Sprite> playerMaxHpUI_;
    std::unique_ptr<MyEngine::Sprite> playerHpUI_;
    std::unique_ptr<MyEngine::Sprite> playerBoostGaugeUI_;
    std::unique_ptr<MyEngine::Sprite> playerBoostFrameUI_;
    std::unique_ptr<MyEngine::Sprite> playerHpWindowUI_;

    // 操作説明UI
    std::unique_ptr<MyEngine::Sprite> playerOperationInstructionsUI_;

    // スコアUI
    // 文字のスペース
    MyEngine::Vector2 size_ = { 32.0f, 40.0f };
    float startX = MyEngine::WinApp::kClientWidth_ - (size_.x * 3.0f);
    float startY = MyEngine::WinApp::kClientHeight_ / MyEngine::WinApp::kClientHeight_;

    int preScore_ = 0;
    std::array<std::string, 10> numberList_; // マクロもどき
    std::array<std::unique_ptr<MyEngine::Sprite>, 3> scoreNumber_;
    std::unique_ptr<MyEngine::Sprite> scoreWindowUI_;

    // 操作UI(基本半透明)
};