#include "EnemyTutorial.h"
#include "../../Engine/scene/SceneManager.h"
#include "../Player/MainBody/Player.h"
#include "../Player/PlayerTutorial.h"
#include <cmath>

using namespace MyEngine;

void EnemyTutorial::Initialize(Player* player, EnemyManager* enemyManager, PlayerTutorial* playerTutorial)
{
    player_ = player;
    enemyManager_ = enemyManager;
    playerTutorial_ = playerTutorial;

    isWaitingP2Clear_ = false;
    isWaitingP3Clear_ = false;

    if (enemyManager_) {
        enemyManager_->DisableAutoSpawn(true);
        enemyManager_->ClearEnemies();
    }
}

void EnemyTutorial::OnStepEnter(TutorialStep step)
{
    if (!enemyManager_) {
        return;
    }

    // 既存ステップの残骸をクリア
    enemyManager_->ClearEnemies();
    isWaitingP2Clear_ = false;
    isWaitingP3Clear_ = false;
    p2TotalCount_ = 0;
    isP3GraceActive_ = false;
    p3GraceTimer_ = 0.0f;
    p3KilledInWindow_ = 0;
    prevEnemyCount_ = 0;
    switch (step) {
    case TutorialStep::kRapidFire: // p2: 連射射撃
        p2TotalCount_ = SpawnEnemiesForStep(kP2SpawnKeyZ); // 生成数を保存
        prevEnemyCount_ = enemyManager_->GetEnemyes().size();
        if (playerTutorial_) {
            playerTutorial_->SetP2Progress(0, p2TotalCount_);
        }
        isWaitingP2Clear_ = true;
        break;
    case TutorialStep::kChargeShot: // p3: チャージショット
        SpawnEnemiesForStep(kP3SpawnKeyZ);
        prevEnemyCount_ = enemyManager_->GetEnemyes().size();
        isWaitingP3Clear_ = true;
        break;
    case TutorialStep::kRolling:
    case TutorialStep::kMoveAvoid:
    case TutorialStep::kBoostBrake:
    case TutorialStep::kClear:
    case TutorialStep::kFinished:
    default:
        break;
    }
}

void EnemyTutorial::Update()
{
    if (!player_ || !enemyManager_ || !playerTutorial_) {
        return;
    }

    const float deltaTime = SceneManager::GetInstance()->GetDeltaTime();
    const size_t currentCount = enemyManager_->GetEnemyes().size();

    if (isWaitingP2Clear_) {
        MaintainEnemyPositionsZ();

        // [追加] p2 撃破進捗をメーターへ通知
        const int defeated = std::clamp(p2TotalCount_ - static_cast<int>(currentCount), 0, p2TotalCount_);
        playerTutorial_->SetP2Progress(defeated, p2TotalCount_);

        if (currentCount == 0) {
            isWaitingP2Clear_ = false;
            playerTutorial_->NotifyP2AllEnemiesDefeated();
        }
    } else if (isWaitingP3Clear_) {
        MaintainEnemyPositionsZ();

        // 敵が撃破（減少）されたかチェック
        if (currentCount < prevEnemyCount_) {
            const int killedThisFrame = static_cast<int>(prevEnemyCount_ - currentCount);
            if (!isP3GraceActive_) {
                isP3GraceActive_ = true;
                p3GraceTimer_ = kP3GraceDuration;
                p3KilledInWindow_ = killedThisFrame;
            } else {
                p3KilledInWindow_ += killedThisFrame;
            }
        }

        // [追加] 0.75f の猶予カウントによる複数体撃破判定
        if (isP3GraceActive_) {
            if (p3KilledInWindow_ >= 2) {
                // 複数体撃破成功 → クリア通知して残りの敵を削除
                isWaitingP3Clear_ = false;
                isP3GraceActive_ = false;
                enemyManager_->ClearEnemies();
                playerTutorial_->NotifyP3AllEnemiesDefeated();
                prevEnemyCount_ = 0;
                return;
            }

            p3GraceTimer_ -= deltaTime;
            if (p3GraceTimer_ <= 0.0f) {
                // 通常弾等で1体だけ倒されたと判定 → 再生成してやり直し
                isP3GraceActive_ = false;
                p3GraceTimer_ = 0.0f;
                p3KilledInWindow_ = 0;
                enemyManager_->ClearEnemies();
                SpawnEnemiesForStep(kP3SpawnKeyZ);
                prevEnemyCount_ = enemyManager_->GetEnemyes().size();
                return;
            }
        }
    }

    prevEnemyCount_ = currentCount;
}

int EnemyTutorial::SpawnEnemiesForStep(float targetStepKey)
{
    if (!player_ || !enemyManager_) {
        return 0;
    }

    const Vector3 playerPos = player_->GetTranslate();
    const auto& popDatas = enemyManager_->GetPopDatas();
    int spawnedCount = 0;

    for (const auto& baseData : popDatas) {
        if (std::fabs(baseData.spawn_Z - targetStepKey) > 0.01f) {
            continue;
        }

        EnemyPopData spawned = baseData;
        spawned.popPosition.x = baseData.popPosition.x;
        spawned.popPosition.y = baseData.popPosition.y;
        spawned.popPosition.z = playerPos.z + kFollowOffsetZ;

        for (auto& wp : spawned.waypoints) {
            wp.pos.z = spawned.popPosition.z;
        }

        enemyManager_->PopEnemyCheck(spawned);
        ++spawnedCount;
    }

    return spawnedCount;
}
void EnemyTutorial::MaintainEnemyPositionsZ()
{
    const float targetZ = player_->GetTranslate().z + kFollowOffsetZ;

    for (auto& enemy : enemyManager_->GetEnemyes()) {
        if (!enemy || !enemy->GetIsAvile()) {
            continue;
        }

        // ※BaseEnemy に SetTranslate が未定義の場合は仮想関数を追加してください
        Vector3 pos = enemy->GetTranslate();
        pos.z = targetZ;
        enemy->SetBasePos(pos);
        enemy->SetTranslate(pos);
    }
}