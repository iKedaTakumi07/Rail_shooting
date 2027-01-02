#pragma once
#include "../../../Engine/base/Math.h"
#include <cstddef>

class ArmBoss;

class IArmBossState {
public:
    virtual ~IArmBossState() = default;
    virtual void Enter(ArmBoss& boss) = 0;
    virtual void Update(ArmBoss& boss, float deltaTime) = 0;
    virtual void Exit(ArmBoss& boss) { (void)boss; }

    /// <summary>本体の左右移動を継続するか</summary>
    virtual bool ShouldMoveBody() const { return false; }
};

// 片手パンチ
class ArmPunchState : public IArmBossState {
public:
    void Enter(ArmBoss& boss) override;
    void Update(ArmBoss& boss, float deltaTime) override;
    void Exit(ArmBoss& boss) override;
    bool ShouldMoveBody() const override { return true; }

private:
    enum class Phase {
        kAim,
        kRush,
        kReturn
    };
    Phase phase_ = Phase::kAim;
    size_t partIndex_ = 0;
    float timer_ = 0.0f;
    MyEngine::Vector3 startPos_ { };
    MyEngine::Vector3 targetPos_ { };
    MyEngine::Vector3 startRot_ { };
    MyEngine::Vector3 targetRot_ { };
};

// 時差パンチ
class ArmStaggeredPunchState : public IArmBossState {
public:
    void Enter(ArmBoss& boss) override;
    void Update(ArmBoss& boss, float deltaTime) override;
    void Exit(ArmBoss& boss) override;
    bool ShouldMoveBody() const override { return true; }

private:
    struct HandMotion {
        enum class Phase {
            kWait,
            kAim,
            kRush,
            kReturn,
            kDone
        };
        Phase phase = Phase::kWait;
        float timer = 0.0f;
        MyEngine::Vector3 startPos { };
        MyEngine::Vector3 targetPos { };
        MyEngine::Vector3 startRot_ { };
        MyEngine::Vector3 targetRot_ { };
    };
    HandMotion hands_[2];
    size_t firstIndex_ = 0;
    size_t secondIndex_ = 1;
    static constexpr float kStaggerDelay = 1.0f;
};

// 画面横からパンチ
class ArmSidePunchState : public IArmBossState {
public:
    void Enter(ArmBoss& boss) override;
    void Update(ArmBoss& boss, float deltaTime) override;
    void Exit(ArmBoss& boss) override;
    bool ShouldMoveBody() const override { return true; }

private:
    enum class Phase {
        kMoveToEdge,
        kWarning,
        kRush,
        kReturn
    };
    Phase phase_ = Phase::kWarning;
    size_t partIndex_ = 0;
    bool fromLeft_ = true;
    float timer_ = 0.0f;
    MyEngine::Vector3 moveStartPos_ { };
    MyEngine::Vector3 edgeStartPos_ { };
    MyEngine::Vector3 edgeEndPos_ { };
    MyEngine::Vector3 returnStartPos_ { };
    MyEngine::Vector3 startRot_ { };
    MyEngine::Vector3 targetRot_ { };

    // 進行速度に合わせた先置き予測用定数
    static constexpr float kPlayerScrollSpeed = 20.0f;
    static constexpr float kEdgeX = 12.0f;
};

// とどめ
class ArmCoreExposedState : public IArmBossState {
public:
    void Enter(ArmBoss& boss) override;
    void Update(ArmBoss& boss, float deltaTime) override;

private:
    static constexpr float kMoveDuration = 1.0f;
    float timer_ = 0.0f;
    MyEngine::Vector3 startPos_ { };
};
