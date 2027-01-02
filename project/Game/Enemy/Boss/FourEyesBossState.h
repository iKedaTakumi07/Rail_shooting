#pragma once
#include "../../../Engine/base/Math.h"
#include <cstddef>

class FourEyesBoss;

class IBossSpecialState {
public:
    virtual ~IBossSpecialState() = default;

    // 状態開始時に1度だけ呼ばれる初期化処理
    virtual void Enter(FourEyesBoss& boss) = 0;

    // 毎フレーム呼ばれる更新処理
    virtual void Update(FourEyesBoss& boss, float deltaTime) = 0;

    // 状態終了時に1度だけ呼ばれる終了処理
    virtual void Exit(FourEyesBoss& boss) { (void)boss; }

    /// <summary>
    /// 移動更新を行うかどうか(MoveUpdate)
    /// </summary>
    /// <returns>合否</returns>
    virtual bool ShouldMoveBody() const { return false; }

    /// <summary>
    /// 終了時に moveTimer_ を 0.0f にリセットするか
    /// </summary>
    virtual bool ShouldResetMoveTimer() const { return false; }
};

// 画面中央(そのうち指定した座標にするかも)
class BossReturnToCenterState : public IBossSpecialState {
public:
    void Enter(FourEyesBoss& boss) override;
    void Update(FourEyesBoss& boss, float deltaTime) override;

private:
    static constexpr float kReturnDuration = 1.0f;
    float timer_ = 0.0f;
    MyEngine::Vector3 startPos_ = { 0.0f, 0.0f, 0.0f };
};

// 必殺技
class BossMinigunFireState : public IBossSpecialState {
public:
    void Enter(FourEyesBoss& boss) override;
    void Update(FourEyesBoss& boss, float deltaTime) override;

private:
    static constexpr float kDuration = 3.0f;
    static constexpr float kFireInterval = 0.08f;
    float timer_ = 0.0f;
    float intervalTimer_ = 0.0f;
    size_t currentPartIndex_ = 0;
};

// 隙
class BossStunnedState : public IBossSpecialState {
public:
    void Enter(FourEyesBoss& boss) override;
    void Update(FourEyesBoss& boss, float deltaTime) override;
    bool ShouldResetMoveTimer() const override { return true; }

private:
    static constexpr float kStunDuration = 3.0f;
    float timer_ = 0.0f;
};

// とどめ
class BossCoreExposedState : public IBossSpecialState {
public:
    void Enter(FourEyesBoss& boss) override;
    void Update(FourEyesBoss& boss, float deltaTime) override;

private:
    float timer_ = 0.0f;
    static constexpr float kMoveToCenterDuration = 1.0f;
    MyEngine::Vector3 startPos_ = { 0.0f, 0.0f, 0.0f };
};

// パンチ攻撃
class BossPunchAttackState : public IBossSpecialState {
public:
    void Enter(FourEyesBoss& boss) override;
    void Update(FourEyesBoss& boss, float deltaTime) override;
    void Exit(FourEyesBoss& boss) override;
    bool ShouldMoveBody() const override { return true; }

private:
    enum class Phase {
        kAim,
        kRush,
        kReturn
    };
    Phase phase_ = Phase::kAim;
    size_t targetPartIndex_ = 0;
    float timer_ = 0.0f;
    MyEngine::Vector3 startPos_ { };
    MyEngine::Vector3 targetPos_ { };
    MyEngine::Vector3 startRotate_ { };
};

// レーザー攻撃
class BossEdgeLaserState : public IBossSpecialState {
public:
    void Enter(FourEyesBoss& boss) override;
    void Update(FourEyesBoss& boss, float deltaTime) override;
    void Exit(FourEyesBoss& boss) override;
    bool ShouldMoveBody() const override { return true; }

private:
    enum class Phase {
        kMoveToEdge,
        kCharge,
        kFire,
        kReturn
    };
    Phase phase_ = Phase::kMoveToEdge;
    size_t partA_ = 2; // 右パーツ等
    size_t partB_ = 3; // 左パーツ等
    float timer_ = 0.0f;
    MyEngine::Vector3 startA_ { }, startB_ { };
    MyEngine::Vector3 edgeA_ { }, edgeB_ { };
    MyEngine::Vector3 startRotateA_ { }, startRotateB_ { };
};