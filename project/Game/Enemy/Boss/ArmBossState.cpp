#include "ArmBossState.h"
#include "../../../Engine/audio/SoundManager.h"
#include "ArmBoss.h"
#include <algorithm>
#include <cmath>

using namespace MyEngine;

void ArmPunchState::Enter(ArmBoss& boss)
{

    phase_ = Phase::kAim;
    timer_ = 0.0f;
    partIndex_ = boss.PickRandomPartIndex(); // 破壊済みも使用可
    boss.SetPartDetached(partIndex_, true);
    startPos_ = boss.GetPartWorldPos(partIndex_);
    targetPos_ = boss.GetPlayerWorldPos();
    startRot_ = boss.GetPartWorldRotate(partIndex_);
    targetRot_ = CalcLookAtRotate(startPos_, targetPos_, true);
}

void ArmPunchState::Update(ArmBoss& boss, float deltaTime)
{
    timer_ += deltaTime;
    // 破壊済みなら速度低下
    const float speedPenalty = boss.IsPartBroken(partIndex_) ? 1.5f : 1.0f;
    constexpr float kAimTime = 0.35f;
    const float kRushTime = 0.65f * speedPenalty;
    const float kReturnTime = 0.7f * speedPenalty;

    if (phase_ == Phase::kAim) {
        targetPos_ = boss.GetPlayerWorldPos();
        float t = std::clamp(timer_ / kAimTime, 0.0f, 1.0f);
        float easeT = EaseOutCubic(t);
        Vector3 currentPos = boss.GetPartWorldPos(partIndex_);
        targetRot_ = CalcLookAtRotate(currentPos, targetPos_, true);
        boss.SetPartWorldRotate(partIndex_, LerpAngle(startRot_, targetRot_, easeT));

        if (timer_ >= kAimTime) {
            timer_ = 0.0f;
            startPos_ = currentPos;
            phase_ = Phase::kRush;
            SoundManager::GetInstance()->Play("enemyPunch");
        }
    } else if (phase_ == Phase::kRush) {
        float t = std::clamp(timer_ / kRushTime, 0.0f, 1.0f);
        boss.SetPartWorldPos(partIndex_, { std::lerp(startPos_.x, targetPos_.x, t), std::lerp(startPos_.y, targetPos_.y, t), std::lerp(startPos_.z, targetPos_.z, t) });
        if (t >= 1.0f) {
            timer_ = 0.0f;
            startPos_ = boss.GetPartWorldPos(partIndex_);
            startRot_ = boss.GetPartWorldRotate(partIndex_); // ★追加
            phase_ = Phase::kReturn;
        }
    } else if (phase_ == Phase::kReturn) {
        float t = std::clamp(timer_ / kReturnTime, 0.0f, 1.0f);
        float easeT = EaseOutCubic(t); // ★追加
        Vector3 home = boss.GetPartHomeWorldPos(partIndex_);
        boss.SetPartWorldPos(partIndex_, { std::lerp(startPos_.x, home.x, t), std::lerp(startPos_.y, home.y, t), std::lerp(startPos_.z, home.z, t) });

        boss.SetPartWorldRotate(partIndex_, LerpAngle(startRot_, boss.GetBodyRotate(), easeT));
        if (t >= 1.0f) {
            boss.OnStateFinished();
        }
    }
}

void ArmPunchState::Exit(ArmBoss& boss)
{
    boss.SetPartWorldRotate(partIndex_, boss.GetBodyRotate());
    boss.SetPartDetached(partIndex_, false);
}

void ArmStaggeredPunchState::Enter(ArmBoss& boss)
{
    firstIndex_ = boss.PickRandomPartIndex();
    secondIndex_ = (firstIndex_ == 0) ? 1 : 0;

    Vector3 firstPos = boss.GetPartWorldPos(firstIndex_);
    Vector3 secondPos = boss.GetPartWorldPos(secondIndex_);
    Vector3 playerPos = boss.GetPlayerWorldPos();

    hands_[firstIndex_] = {
        HandMotion::Phase::kAim,
        0.0f,
        firstPos,
        playerPos,
        boss.GetPartWorldRotate(firstIndex_),
        CalcLookAtRotate(firstPos, playerPos, true)
    };
    hands_[secondIndex_] = {
        HandMotion::Phase::kWait,
        0.0f,
        secondPos,
        playerPos,
        boss.GetPartWorldRotate(secondIndex_),
        CalcLookAtRotate(secondPos, playerPos, true)
    };

    boss.SetPartDetached(firstIndex_, true);
    boss.SetPartDetached(secondIndex_, false);
}

void ArmStaggeredPunchState::Update(ArmBoss& boss, float deltaTime)
{
    constexpr float kAimTime = 0.35f;

    auto updateHand = [&](size_t idx) {
        HandMotion& h = hands_[idx];
        h.timer += deltaTime;

        // 部位ごとに破壊状態をチェックして速度低下
        const float speedPenalty = boss.IsPartBroken(idx) ? 1.5f : 1.0f;
        const float kRushTime = 0.65f * speedPenalty;
        const float kReturnTime = 0.7f * speedPenalty;

        if (h.phase == HandMotion::Phase::kWait) {
            if (h.timer >= kStaggerDelay) {
                h.timer = 0.0f;
                boss.SetPartDetached(idx, true);
                h.startPos = boss.GetPartWorldPos(idx);
                h.targetPos = boss.GetPlayerWorldPos();
                h.startRot_ = boss.GetPartWorldRotate(idx); // ★追加
                h.targetRot_ = CalcLookAtRotate(h.startPos, h.targetPos, true); // ★追加
                h.phase = HandMotion::Phase::kAim;
            }
        } else if (h.phase == HandMotion::Phase::kAim) {
            h.targetPos = boss.GetPlayerWorldPos();
            float t = std::clamp(h.timer / kAimTime, 0.0f, 1.0f);
            float easeT = EaseOutCubic(t);
            Vector3 currentPos = boss.GetPartWorldPos(idx);
            h.targetRot_ = CalcLookAtRotate(currentPos, h.targetPos, true);
            boss.SetPartWorldRotate(idx, LerpAngle(h.startRot_, h.targetRot_, easeT));

            if (h.timer >= kAimTime) {
                h.timer = 0.0f;
                SoundManager::GetInstance()->Play("enemyPunch");
                h.startPos = currentPos;
                h.phase = HandMotion::Phase::kRush;
            }
        } else if (h.phase == HandMotion::Phase::kRush) {
            float t = std::clamp(h.timer / kRushTime, 0.0f, 1.0f);
            boss.SetPartWorldPos(idx, { std::lerp(h.startPos.x, h.targetPos.x, t), std::lerp(h.startPos.y, h.targetPos.y, t), std::lerp(h.startPos.z, h.targetPos.z, t) });
            if (t >= 1.0f) {
                h.timer = 0.0f;
                h.startPos = boss.GetPartWorldPos(idx);
                h.startRot_ = boss.GetPartWorldRotate(idx); // ★追加
                h.phase = HandMotion::Phase::kReturn;
            }
        } else if (h.phase == HandMotion::Phase::kReturn) {
            float t = std::clamp(h.timer / kReturnTime, 0.0f, 1.0f);
            float easeT = EaseOutCubic(t); // ★追加
            Vector3 home = boss.GetPartHomeWorldPos(idx);
            boss.SetPartWorldPos(idx, { std::lerp(h.startPos.x, home.x, t), std::lerp(h.startPos.y, home.y, t), std::lerp(h.startPos.z, home.z, t) });

            boss.SetPartWorldRotate(idx, LerpAngle(h.startRot_, boss.GetBodyRotate(), easeT));
            if (t >= 1.0f) {
                h.phase = HandMotion::Phase::kDone;
                boss.SetPartWorldRotate(idx, boss.GetBodyRotate()); // ★追加
                boss.SetPartDetached(idx, false);
            }
        }
    };

    updateHand(firstIndex_);
    updateHand(secondIndex_);

    if (hands_[0].phase == HandMotion::Phase::kDone && hands_[1].phase == HandMotion::Phase::kDone) {
        boss.OnStateFinished();
    }
}

void ArmStaggeredPunchState::Exit(ArmBoss& boss)
{
    boss.SetPartWorldRotate(0, boss.GetBodyRotate());
    boss.SetPartWorldRotate(1, boss.GetBodyRotate());
    boss.SetPartDetached(0, false);
    boss.SetPartDetached(1, false);
}

void ArmSidePunchState::Enter(ArmBoss& boss)
{
    phase_ = Phase::kMoveToEdge;
    timer_ = 0.0f;
    partIndex_ = boss.PickRandomPartIndex();
    fromLeft_ = (partIndex_ == 1);

    boss.SetPartDetached(partIndex_, true);
    moveStartPos_ = boss.GetPartWorldPos(partIndex_);

    Vector3 center = boss.GetSpecialTargetCenter();
    float playerY = boss.GetPlayerWorldPos().y;
    float playerZ = boss.GetPlayerWorldPos().z;

    edgeStartPos_ = { fromLeft_ ? (center.x - kEdgeX) : (center.x + kEdgeX), playerY, playerZ };
    edgeEndPos_ = { fromLeft_ ? (center.x + kEdgeX) : (center.x - kEdgeX), playerY, playerZ };

    startRot_ = boss.GetPartWorldRotate(partIndex_);
    targetRot_ = CalcLookAtRotate(edgeStartPos_, edgeEndPos_, true);
}

void ArmSidePunchState::Update(ArmBoss& boss, float deltaTime)
{
    timer_ += deltaTime;
    constexpr float kMoveToEdgeTime = 0.5f; // 画面横への移動時間
    constexpr float kWarningTime = 0.5f; // 警告時間
    constexpr float kRushTime = 1.5f; // 横断時間
    constexpr float kReturnTime = 0.7f; // 帰還時間

    if (phase_ == Phase::kMoveToEdge) {
        // 移動中もプレイヤーの現在 Z 座標へ追従
        Vector3 playerPos = boss.GetPlayerWorldPos();
        Vector3 center = boss.GetSpecialTargetCenter();
        edgeStartPos_ = { fromLeft_ ? (center.x - kEdgeX) : (center.x + kEdgeX), playerPos.y, playerPos.z };
        edgeEndPos_ = { fromLeft_ ? (center.x + kEdgeX) : (center.x - kEdgeX), playerPos.y, playerPos.z };

        float t = std::clamp(timer_ / kMoveToEdgeTime, 0.0f, 1.0f);
        float easeT = EaseOutCubic(t); // ★追加
        boss.SetPartWorldPos(partIndex_, { std::lerp(moveStartPos_.x, edgeStartPos_.x, t), std::lerp(moveStartPos_.y, edgeStartPos_.y, t), std::lerp(moveStartPos_.z, edgeStartPos_.z, t) });

        targetRot_ = CalcLookAtRotate(edgeStartPos_, edgeEndPos_, true);
        boss.SetPartWorldRotate(partIndex_, LerpAngle(startRot_, targetRot_, easeT));

        if (t >= 1.0f) {
            timer_ = 0.0f;
            boss.SetSidePunchWarning(true, fromLeft_, edgeStartPos_.y);
            startRot_ = boss.GetPartWorldRotate(partIndex_); // ★追加
            phase_ = Phase::kWarning;
        }
    } else if (phase_ == Phase::kWarning) {
        // 警告中もプレイヤーの Z / Y を追尾しつつ、発射時の先置き座標を計算
        Vector3 playerPos = boss.GetPlayerWorldPos();
        float predictedZ = playerPos.z + (kPlayerScrollSpeed * (kRushTime * 0.5f));

        edgeStartPos_.y = playerPos.y;
        edgeStartPos_.z = predictedZ;
        edgeEndPos_.y = playerPos.y;
        edgeEndPos_.z = predictedZ;
        boss.SetPartWorldPos(partIndex_, edgeStartPos_);

        float t = std::clamp(timer_ / kWarningTime, 0.0f, 1.0f);
        float easeT = EaseOutCubic(t);
        targetRot_ = CalcLookAtRotate(edgeStartPos_, edgeEndPos_, true);
        boss.SetPartWorldRotate(partIndex_, LerpAngle(startRot_, targetRot_, easeT));

        if (timer_ >= kWarningTime) {
            timer_ = 0.0f;
            boss.SetSidePunchWarning(false, fromLeft_, edgeStartPos_.y);
            phase_ = Phase::kRush;
        }
    } else if (phase_ == Phase::kRush) {
        float t = std::clamp(timer_ / kRushTime, 0.0f, 1.0f);
        boss.SetPartWorldPos(partIndex_, { std::lerp(edgeStartPos_.x, edgeEndPos_.x, t), std::lerp(edgeStartPos_.y, edgeEndPos_.y, t), std::lerp(edgeStartPos_.z, edgeEndPos_.z, t) });
        if (t >= 1.0f) {
            timer_ = 0.0f;
            returnStartPos_ = boss.GetPartWorldPos(partIndex_);
            startRot_ = boss.GetPartWorldRotate(partIndex_); // ★追加
            phase_ = Phase::kReturn;
        }
    } else if (phase_ == Phase::kReturn) {
        float t = std::clamp(timer_ / kReturnTime, 0.0f, 1.0f);
        float easeT = EaseOutCubic(t); // ★追加
        Vector3 home = boss.GetPartHomeWorldPos(partIndex_);
        boss.SetPartWorldPos(partIndex_, { std::lerp(returnStartPos_.x, home.x, t), std::lerp(returnStartPos_.y, home.y, t), std::lerp(returnStartPos_.z, home.z, t) });

        boss.SetPartWorldRotate(partIndex_, LerpAngle(startRot_, boss.GetBodyRotate(), easeT));
        if (t >= 1.0f) {
            boss.OnStateFinished();
        }
    }
}

void ArmSidePunchState::Exit(ArmBoss& boss)
{
    boss.SetSidePunchWarning(false, fromLeft_, 0.0f);
    boss.SetPartWorldRotate(partIndex_, boss.GetBodyRotate());
    boss.SetPartDetached(partIndex_, false);
}

void ArmCoreExposedState::Enter(ArmBoss& boss)
{
    timer_ = 0.0f;
    startPos_ = boss.GetTranslate();
}

void ArmCoreExposedState::Update(ArmBoss& boss, float deltaTime)
{
    timer_ += deltaTime;
    float t = std::clamp(timer_ / kMoveDuration, 0.0f, 1.0f);
    Vector3 center = boss.GetSpecialTargetCenter();
    boss.SetSpecialPosition({ std::lerp(startPos_.x, center.x, t),
        std::lerp(startPos_.y, center.y, t),
        center.z });
}