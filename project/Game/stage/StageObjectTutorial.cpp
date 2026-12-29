#define NOMINMAX

#include "StageObjectTutorial.h"
#include "../Player/MainBody/Player.h"
#include "../Player/PlayerTutorial.h"
#include <algorithm>

using namespace MyEngine;

void StageObjectTutorial::Initialize(Player* player, StageObjectManager* stageObjectManager, PlayerTutorial* playerTutorial)
{
    player_ = player;
    stageObjectManager_ = stageObjectManager;
    playerTutorial_ = playerTutorial;

    isWaitingP1Clear_ = false;
    hitDuringAttempt_ = false;
    prevInvincible_ = false;
    clearCheckTargetZ_ = 0.0f;

    if (stageObjectManager_) {
        stageObjectManager_->DisableAutoSpawn(true);
        stageObjectManager_->ClearStageObjects();
    }
}

void StageObjectTutorial::OnStepEnter(TutorialStep step)
{
    if (!stageObjectManager_) {
        return;
    }

    stageObjectManager_->ClearStageObjects();
    isWaitingP1Clear_ = false;
    hitDuringAttempt_ = false;

    if (step == TutorialStep::kMoveAvoid) {
        SpawnP1Obstacles();
        isWaitingP1Clear_ = true;
    }
}

void StageObjectTutorial::Update()
{
    if (!isWaitingP1Clear_ || !player_ || !stageObjectManager_ || !playerTutorial_) {
        return;
    }

    // 無敵状態の立ち上がりで被弾（ブロック衝突）を検知
    const bool isInvincible = player_->IsInvincible();
    if (isInvincible && !prevInvincible_) {
        hitDuringAttempt_ = true;
    }
    prevInvincible_ = isInvincible;

    // ブロック群の Z 座標を通過したか判定
    const float playerZ = player_->GetTranslate().z;
    if (playerZ > clearCheckTargetZ_) {
        if (hitDuringAttempt_) {
            // 失敗：衝突していたため、前方 +200.0f へ再生成してやり直し
            SpawnP1Obstacles();
        } else {
            // 成功：未衝突で通過したため p1 完了を通知
            isWaitingP1Clear_ = false;
            stageObjectManager_->ClearStageObjects();
            playerTutorial_->NotifyP1ObstacleCleared();
        }
    }
}

void StageObjectTutorial::SpawnP1Obstacles()
{
    if (!player_ || !stageObjectManager_) {
        return;
    }

    stageObjectManager_->ClearStageObjects();
    hitDuringAttempt_ = false;
    prevInvincible_ = player_->IsInvincible();

    const float playerZ = player_->GetTranslate().z;
    const auto& popDatas = stageObjectManager_->GetPopDatas();

    float minJsonZ = 0.0f;
    if (!popDatas.empty()) {
        minJsonZ = popDatas.front().popPosition.z;
        for (const auto& d : popDatas) {
            minJsonZ = std::min(minJsonZ, d.popPosition.z);
        }
    }

    float maxSpawnedZ = playerZ + kSpawnOffsetZ;

    for (const auto& baseData : popDatas) {
        StageObjectPopData spawned = baseData;
        // JSON 内の先頭ブロックが playerZ + 200.0f に来るよう相対配置（間隔を維持）
        const float relativeZ = baseData.popPosition.z - minJsonZ;
        spawned.popPosition.z = playerZ + kSpawnOffsetZ + relativeZ;

        stageObjectManager_->SpawnObject(spawned);
        maxSpawnedZ = std::max(maxSpawnedZ, spawned.popPosition.z);
    }

    // 最後のブロックを通過した後に余裕を持たせて判定
    clearCheckTargetZ_ = maxSpawnedZ + 10.0f;
}