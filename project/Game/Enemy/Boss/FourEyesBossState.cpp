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
        // 溜め中にプレイヤーの最新座標へイージングを用いて回転させる
        targetPos_ = boss.GetPlayerWorldPos();
        Vector3 partPos = boss.GetPartWorldPos(targetPartIndex_);

        float t = std::clamp(timer_ / kAimTime, 0.0f, 1.0f);
        float easeT = EaseOutCubic(t);

        // bossEnemyGun.obj の銃口は -Z 方向のため第3引数は true
        Vector3 targetRotate = CalcLookAtRotate(partPos, targetPos_, true);
        boss.SetPartWorldRotate(targetPartIndex_, LerpAngle(startRotate_, targetRotate, easeT));

        if (timer_ >= kAimTime) {
            timer_ = 0.0f;
            startPos_ = partPos;
            SoundManager::GetInstance()->Play("enemyPunch");
            phase_ = Phase::kRush;
        }
    } else if (phase_ == Phase::kRush) {
        float t = std::clamp(timer_ / kRushTime, 0.0f, 1.0f);
        Vector3 pos = Lerp(startPos_, targetPos_, t);
        boss.SetPartWorldPos(targetPartIndex_, pos);
        if (t >= 1.0f) {
            timer_ = 0.0f;
            startPos_ = pos;
            startRotate_ = boss.GetPartWorldRotate(targetPartIndex_);
            phase_ = Phase::kReturn;
        }
    } else if (phase_ == Phase::kReturn) {
        float t = std::clamp(timer_ / kReturnTime, 0.0f, 1.0f);
        float easeT = EaseOutCubic(t);

        Vector3 homePos = boss.GetPartHomeWorldPos(targetPartIndex_);
        Vector3 homeRotate = boss.GetPartHomeWorldRotate();
        boss.SetPartWorldPos(targetPartIndex_, Lerp(startPos_, homePos, t));
        boss.SetPartWorldRotate(targetPartIndex_, LerpAngle(startRotate_, homeRotate, easeT));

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

    if (phase_ == Phase::kMoveToEdge) {
        float t = std::clamp(timer_ / kMoveTime, 0.0f, 1.0f);
        Vector3 posA = Lerp(startA_, edgeA_, t);
        Vector3 posB = Lerp(startB_, edgeB_, t);
        boss.SetPartWorldPos(partA_, posA);
        boss.SetPartWorldPos(partB_, posB);

        // 射出方向（お互いの方向）に向きを変更（銃口が -Z のため true）
        boss.SetPartWorldRotate(partA_, CalcLookAtRotate(posA, posB, true));
        boss.SetPartWorldRotate(partB_, CalcLookAtRotate(posB, posA, true));

        if (t >= 1.0f) {
            timer_ = 0.0f;
            phase_ = Phase::kCharge;
        }
    } else if (phase_ == Phase::kCharge) {
        Vector3 posA = boss.GetPartWorldPos(partA_);
        Vector3 posB = boss.GetPartWorldPos(partB_);
        boss.SetPartWorldRotate(partA_, CalcLookAtRotate(posA, posB, true));
        boss.SetPartWorldRotate(partB_, CalcLookAtRotate(posB, posA, true));

        if (timer_ >= kChargeTime) {
            timer_ = 0.0f;
            boss.SpawnEdgeLaser(partA_, partB_, kFireTime);
            phase_ = Phase::kFire;
        }
    } else if (phase_ == Phase::kFire) {
        Vector3 posA = boss.GetPartWorldPos(partA_);
        Vector3 posB = boss.GetPartWorldPos(partB_);
        boss.SetPartWorldRotate(partA_, CalcLookAtRotate(posA, posB, true));
        boss.SetPartWorldRotate(partB_, CalcLookAtRotate(posB, posA, true));

        if (timer_ >= kFireTime) {
            timer_ = 0.0f;
            startA_ = posA;
            startB_ = posB;
            startRotateA_ = boss.GetPartWorldRotate(partA_);
            startRotateB_ = boss.GetPartWorldRotate(partB_);
            phase_ = Phase::kReturn;
        }
    } else if (phase_ == Phase::kReturn) {
        float t = std::clamp(timer_ / kReturnTime, 0.0f, 1.0f);
        float easeT = EaseOutCubic(t);

        Vector3 homeA = boss.GetPartHomeWorldPos(partA_);
        Vector3 homeB = boss.GetPartHomeWorldPos(partB_);
        Vector3 homeRot = boss.GetPartHomeWorldRotate();

        boss.SetPartWorldPos(partA_, Lerp(startA_, homeA, t));
        boss.SetPartWorldPos(partB_, Lerp(startB_, homeB, t));
        boss.SetPartWorldRotate(partA_, LerpAngle(startRotateA_, homeRot, easeT));
        boss.SetPartWorldRotate(partB_, LerpAngle(startRotateB_, homeRot, easeT));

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