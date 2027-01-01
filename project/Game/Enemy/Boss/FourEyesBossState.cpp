#include "FourEyesBossState.h"
#include "../../../Engine/audio/SoundManager.h"
#include "FourEyesBoss.h"
#include <algorithm>
#include <cmath>
#include <memory>
using namespace MyEngine;

void BossReturnToCenterState::Enter(FourEyesBoss& boss)
{
    timer_ = 0.0f;
    startPos_ = boss.GetTranslate();
}

void BossReturnToCenterState::Update(FourEyesBoss& boss, float deltaTime)
{
    timer_ += deltaTime;
    float t = std::clamp(timer_ / kReturnDuration, 0.0f, 1.0f);

    Vector3 targetCenter = boss.GetSpecialTargetCenter();
    Vector3 nextPos = {
        std::lerp(startPos_.x, targetCenter.x, t),
        std::lerp(startPos_.y, targetCenter.y, t),
        targetCenter.z
    };
    boss.SetSpecialPosition(nextPos);

    if (t >= 1.0f) {
        boss.ChangeSpecialState(std::make_unique<BossMinigunFireState>());
    }
}

void BossMinigunFireState::Enter(FourEyesBoss& boss)
{
    (void)boss;
    timer_ = 0.0f;
    intervalTimer_ = 0.0f;
    currentPartIndex_ = 0;
}

void BossMinigunFireState::Update(FourEyesBoss& boss, float deltaTime)
{
    timer_ += deltaTime;

    boss.SetSpecialPosition(boss.GetSpecialTargetCenter());

    intervalTimer_ -= deltaTime;
    if (intervalTimer_ <= 0.0f) {
        boss.FireMinigunFromNextPart(currentPartIndex_);
        intervalTimer_ = kFireInterval;
    }

    if (timer_ >= kDuration) {
        boss.ChangeSpecialState(std::make_unique<BossStunnedState>());
    }
}

void BossStunnedState::Enter(FourEyesBoss& boss)
{
    (void)boss;
    timer_ = 0.0f;
}

void BossStunnedState::Update(FourEyesBoss& boss, float deltaTime)
{
    timer_ += deltaTime;

    boss.SetSpecialPosition(boss.GetSpecialTargetCenter());

    if (timer_ >= kStunDuration) {
        boss.OnSpecialAttackFinished();
    }
}

void BossCoreExposedState::Enter(FourEyesBoss& boss)
{
    timer_ = 0.0f;
    startPos_ = boss.GetTranslate();
}

void BossCoreExposedState::Update(FourEyesBoss& boss, float deltaTime)
{
    timer_ += deltaTime;
    float t = std::clamp(timer_ / kMoveToCenterDuration, 0.0f, 1.0f);

    // 全部位破壊後、中央へ移動してとどめを待ち受ける
    Vector3 targetCenter = boss.GetSpecialTargetCenter();
    Vector3 nextPos = {
        std::lerp(startPos_.x, targetCenter.x, t),
        std::lerp(startPos_.y, targetCenter.y, t),
        targetCenter.z
    };
    boss.SetSpecialPosition(nextPos);
}

void BossPunchAttackState::Enter(FourEyesBoss& boss)
{
    phase_ = Phase::kAim;
    timer_ = 0.0f;
    // ※ 壊れている部位も使用可能（例：0〜3を順番またはランダムで選択）
    targetPartIndex_ = 0;
    boss.SetPartDetached(targetPartIndex_, true);
    startPos_ = boss.GetPartWorldPos(targetPartIndex_);
    targetPos_ = boss.GetPlayerWorldPos();
}

void BossPunchAttackState::Update(FourEyesBoss& boss, float deltaTime)
{
    timer_ += deltaTime;
    constexpr float kAimTime = 0.3f;
    constexpr float kRushTime = 0.75f;
    constexpr float kReturnTime = 0.75f;

    if (phase_ == Phase::kAim) {
        // 溜め中にプレイヤーの最新座標へ照準を合わせる
        targetPos_ = boss.GetPlayerWorldPos();
        if (timer_ >= kAimTime) {
            timer_ = 0.0f;
            startPos_ = boss.GetPartWorldPos(targetPartIndex_);
            SoundManager::GetInstance()->Play("enemyPunch");
            phase_ = Phase::kRush;
        }
    } else if (phase_ == Phase::kRush) {
        float t = std::clamp(timer_ / kRushTime, 0.0f, 1.0f);
        Vector3 pos = {
            std::lerp(startPos_.x, targetPos_.x, t),
            std::lerp(startPos_.y, targetPos_.y, t),
            std::lerp(startPos_.z, targetPos_.z, t)
        };
        boss.SetPartWorldPos(targetPartIndex_, pos);
        if (t >= 1.0f) {
            timer_ = 0.0f;
            startPos_ = pos;
            phase_ = Phase::kReturn;
        }
    } else if (phase_ == Phase::kReturn) {
        float t = std::clamp(timer_ / kReturnTime, 0.0f, 1.0f);
        Vector3 homePos = boss.GetPartHomeWorldPos(targetPartIndex_);
        Vector3 pos = {
            std::lerp(startPos_.x, homePos.x, t),
            std::lerp(startPos_.y, homePos.y, t),
            std::lerp(startPos_.z, homePos.z, t)
        };
        boss.SetPartWorldPos(targetPartIndex_, pos);
        if (t >= 1.0f) {
            boss.OnSpecialAttackFinished();
        }
    }
}

void BossPunchAttackState::Exit(FourEyesBoss& boss)
{
    boss.SetPartDetached(targetPartIndex_, false);
}

void BossEdgeLaserState::Enter(FourEyesBoss& boss)
{
    phase_ = Phase::kMoveToEdge;
    timer_ = 0.0f;
    partA_ = 2; // 右パーツ
    partB_ = 3; // 左パーツ

    boss.SetPartDetached(partA_, true);
    boss.SetPartDetached(partB_, true);

    startA_ = boss.GetPartWorldPos(partA_);
    startB_ = boss.GetPartWorldPos(partB_);

    Vector3 center = boss.GetSpecialTargetCenter();
    float playerY = boss.GetPlayerWorldPos().y;
    constexpr float kEdgeOffsetX = 18.0f; // 画面端へのオフセット幅
    edgeA_ = { center.x - kEdgeOffsetX, playerY, center.z };
    edgeB_ = { center.x + kEdgeOffsetX, playerY, center.z };
}

void BossEdgeLaserState::Update(FourEyesBoss& boss, float deltaTime)
{
    timer_ += deltaTime;
    constexpr float kMoveTime = 0.8f;
    constexpr float kChargeTime = 0.5f;
    constexpr float kFireTime = 1.5f;
    constexpr float kReturnTime = 0.6f;

    auto calcLookAtRotate = [](const Vector3& from, const Vector3& to) -> Vector3 {
        Vector3 dir = { to.x - from.x, to.y - from.y, to.z - from.z };
        float len = std::sqrt(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
        if (len <= 0.0001f) {
            return { 0.0f, 0.0f, 0.0f };
        }
        dir.x /= len;
        dir.y /= len;
        dir.z /= len;

        float rotY = std::atan2(dir.x, dir.z);
        float rotX = std::atan2(-dir.y, std::sqrt(dir.x * dir.x + dir.z * dir.z));
        return { rotX, -rotY, 0.0f };
    };

    if (phase_ == Phase::kMoveToEdge) {
        float t = std::clamp(timer_ / kMoveTime, 0.0f, 1.0f);
        Vector3 posA = { std::lerp(startA_.x, edgeA_.x, t), std::lerp(startA_.y, edgeA_.y, t), std::lerp(startA_.z, edgeA_.z, t) };
        Vector3 posB = { std::lerp(startB_.x, edgeB_.x, t), std::lerp(startB_.y, edgeB_.y, t), std::lerp(startB_.z, edgeB_.z, t) };
        boss.SetPartWorldPos(partA_, posA);
        boss.SetPartWorldPos(partB_, posB);

        // 射出方向に向きを変更
        boss.SetPartWorldRotate(partA_, calcLookAtRotate(posA, posB));
        boss.SetPartWorldRotate(partB_, calcLookAtRotate(posB, posA));

        if (t >= 1.0f) {
            timer_ = 0.0f;
            phase_ = Phase::kCharge;
        }
    } else if (phase_ == Phase::kCharge) {
        Vector3 posA = boss.GetPartWorldPos(partA_);
        Vector3 posB = boss.GetPartWorldPos(partB_);
        boss.SetPartWorldRotate(partA_, calcLookAtRotate(posA, posB));
        boss.SetPartWorldRotate(partB_, calcLookAtRotate(posB, posA));

        if (timer_ >= kChargeTime) {
            timer_ = 0.0f;
            boss.SpawnEdgeLaser(partA_, partB_, kFireTime);
            phase_ = Phase::kFire;
        }
    } else if (phase_ == Phase::kFire) {
        if (timer_ >= kFireTime) {
            timer_ = 0.0f;
            startA_ = boss.GetPartWorldPos(partA_);
            startB_ = boss.GetPartWorldPos(partB_);
            phase_ = Phase::kReturn;
        }
    } else if (phase_ == Phase::kReturn) {
        float t = std::clamp(timer_ / kReturnTime, 0.0f, 1.0f);
        Vector3 homeA = boss.GetPartHomeWorldPos(partA_);
        Vector3 homeB = boss.GetPartHomeWorldPos(partB_);
        boss.SetPartWorldPos(partA_, { std::lerp(startA_.x, homeA.x, t), std::lerp(startA_.y, homeA.y, t), std::lerp(startA_.z, homeA.z, t) });
        boss.SetPartWorldPos(partB_, { std::lerp(startB_.x, homeB.x, t), std::lerp(startB_.y, homeB.y, t), std::lerp(startB_.z, homeB.z, t) });
        if (t >= 1.0f) {
            boss.OnSpecialAttackFinished();
        }
    }
}

void BossEdgeLaserState::Exit(FourEyesBoss& boss)
{
    boss.SetPartDetached(partA_, false);
    boss.SetPartDetached(partB_, false);
}