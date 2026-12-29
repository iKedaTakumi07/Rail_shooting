#pragma once
#include <array>
#include <functional>
#include <memory>
#include <string>

class Player;
namespace MyEngine {
class Sprite;
}
enum class TutorialStep {
    kMoveAvoid = 0, // s1: 縦横に動く練習（ブロック回避）
    kRapidFire, // s2: 連射射撃（3-6体撃破）
    kChargeShot, // s3: チャージショット（密集敵撃破）
    kRolling, // s4: ローリング4回（弾弾き説明文のみ）
    kBoostBrake, // s5: ブースト/ブレーキ累計4秒
    kClear, // s6: クリアおめでとう表記
    kFinished // 完了（ClearState経由でステージセレクトへ）
};

class PlayerTutorial {
public:
    using SpawnCallback = std::function<void(TutorialStep)>;

    void Initialize(Player* player);
    void Update(float deltaTime);
    void Draw();

    TutorialStep GetCurrentStep() const { return currentStep_; }
    bool IsFinished() const { return currentStep_ == TutorialStep::kFinished; }
    bool ShouldExitToSelect() const { return shouldExitToSelect_; }
    bool ShouldEnterClearState() const { return shouldEnterClearState_; } // クリア演出遷移用

    // 外部からの完了通知
    void NotifyP1ObstacleCleared() { p1Cleared_ = true; }
    void NotifyP2AllEnemiesDefeated() { p2Cleared_ = true; }
    void NotifyP3AllEnemiesDefeated() { p3Cleared_ = true; }

    // ステップ切替時コールバック
    void SetOnStepEnter(SpawnCallback callback) { onStepEnter_ = std::move(callback); }

    // UI表示用ゲッター
    int GetRollingCount() const { return rollingCount_; }
    int GetTargetRollingCount() const { return kTargetRollingCount; }
    float GetBoostBrakeTime() const { return boostBrakeAccumTime_; }
    float GetTargetBoostBrakeTime() const { return kTargetBoostBrakeTime; }

    // p2進捗
    void SetP2Progress(int defeated, int total)
    {
        p2DefeatedCount_ = defeated;
        p2TotalCount_ = total;
    }

private:
    void ChangeStep(TutorialStep nextStep);
    void UpdateP4Rolling();
    void UpdateP5BoostBrake(float deltaTime);

private:
    Player* player_ = nullptr;
    TutorialStep currentStep_ = TutorialStep::kMoveAvoid;
    bool shouldExitToSelect_ = false;
    bool shouldEnterClearState_ = false;

    bool p1Cleared_ = false;
    bool p2Cleared_ = false;
    bool p3Cleared_ = false;

    bool prevRolling_ = false;
    int rollingCount_ = 0;
    static constexpr int kTargetRollingCount = 4;

    float boostBrakeAccumTime_ = 0.0f;
    static constexpr float kTargetBoostBrakeTime = 4.0f;

    static constexpr float kGaugeWidth = 400.0f;
    static constexpr float kGaugeHeight = 40.0f;
    static constexpr float kDigitSize = 32.0f;
    static constexpr float kCommaWidth = 12.0f;
    static constexpr float kCommaHeight = 32.0f;
    static constexpr float kSlashWidth = 32.0f;
    static constexpr float kSlashHeight = 32.0f;
    static constexpr float kIntOffsetX = 40.0f; // step2,4 整数表示用（"/" から左右対称）
    static constexpr float kDecBaseOffsetX = 100.0f; // step5 小数表示用（グループ中心）
    static constexpr float kDecDigitOffsetX = 32.0f; // step5 小数表示用（コンマからの距離）

    int p2DefeatedCount_ = 0;
    int p2TotalCount_ = 0;

    // s6表着時間
    float clearStepTimer_ = 0.0f;
    static constexpr float kClearStepDuration = 2.0f;

    // [未作成]各説明文
    std::unique_ptr<MyEngine::Sprite> stepNumberUI_; // ステップ1などの説明文表記(テクスチャ差し替えする)

    // step5のみ
    std::unique_ptr<MyEngine::Sprite> step5GaugeFrameUI_; // 枠
    std::unique_ptr<MyEngine::Sprite> step5GaugeUI_; // ゲージ
    std::unique_ptr<MyEngine::Sprite> slashUI_; // スラッシュ
    // [0]: 秒 ,[1] : コンマ ,[2]: 1/10秒
    std::array<std::unique_ptr<MyEngine::Sprite>, 3> maxNumberUI_; // 使用するべき合計秒数
    std::array<std::unique_ptr<MyEngine::Sprite>, 3> numberUI_; // 使用した秒数

    std::array<std::string, 10> numberList_; // マクロもどき

    SpawnCallback onStepEnter_;
};
