#pragma once
#include "../../../Engine/base/Math.h"
#include <memory>
#include <vector>

namespace MyEngine {
class Sprite;
}
class GameOverUI {
public:
    // 演出フェーズの定義
    enum class Phase {
        kNone,
        kLetterIn, // 1. レターイン
        kExplosion, // 2. 爆発演出ウェイト
        kGameOverShow, // 3. ゲームオーバー表示
        kLetterOut, // 4. レターアウト
        kRetryUIShow, // 5. リトライ系列UI表示
        kInteractive // 演出完了・入力受付中
    };

    enum class SelectOption {
        kRetry,
        kRetire
    };

    void Initialize();
    void Start(bool isInstantExplosion);

    void Update(float deltaTime);

    void Draw();

    void SpritDraw();

public:
    Phase GetPhase() const { return phase_; }
    bool IsInteractive() const { return phase_ == Phase::kInteractive; }

    bool IsSelected() const { return isSelected_; }
    SelectOption GetSelectedOption() const { return currentSelect_; }

    bool ShouldTriggerExplosion() const { return shouldTriggerExplosion_; }
    void ClearExplosionTrigger() { shouldTriggerExplosion_ = false; }

private:
    void UpdateSelectionInput();
    void UpdateSelectAnimation(float deltaTime);
    void UIUpdaate(float deltaTime);

private:
    // UI(スプライト)
    std::unique_ptr<MyEngine::Sprite> gameOver_;
    std::unique_ptr<MyEngine::Sprite> retirementUI_;
    std::unique_ptr<MyEngine::Sprite> retryUI_;

    Phase phase_ = Phase::kNone;
    float timer_ = 0.0f;
    bool isInstantExplosion_ = false;
    bool shouldTriggerExplosion_ = false;

    // UI選択パラメータ
    SelectOption currentSelect_ = SelectOption::kRetry;
    bool isSelected_ = false;

    // スケーリングアニメーション用
    float retryScale_ = 1.0f;
    float retireScale_ = 1.0f;
    MyEngine::Vector2 baseSpriteSize_ = { 200.0f, 100.0f };

    MyEngine::Vector2 baseGameOverPos_ = { 0.0f, 0.0f };
    MyEngine::Vector2 endGameOverPos_ = { 0.0f, 0.0f };

    // 各演出の規定時間（秒）
    static constexpr float kLetterInTime_ = 0.2f;
    static constexpr float kGameOverShowTime_ = 1.0f;
    static constexpr float kLetterOutTime_ = 1.0f;
    static constexpr float kRetryUIShowTime_ = 1.0f;

    // レターボックスの目標高さ割合 (画面全体の約12%)
    static constexpr float kTargetLetterboxHeight_ = 0.12f;
};
