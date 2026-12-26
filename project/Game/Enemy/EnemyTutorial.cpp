#include "EnemyTutorial.h"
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

    switch (step) {
    case TutorialStep::kRapidFire: // p2: 連射射撃
        SpawnEnemiesForStep(kP2SpawnKeyZ);
        isWaitingP2Clear_ = true;
        break;
    case TutorialStep::kChargeShot: // p3: チャージショット
        SpawnEnemiesForStep(kP3SpawnKeyZ);
        isWaitingP3Clear_ = true;
        break;
    case TutorialStep::kRolling: // p4: ややこしくなるので生成しない
    case TutorialStep::kMoveAvoid:
    case TutorialStep::kBoostBrake:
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

    // p2 / p3 の間は敵をプレイヤー前方の一定距離へ維持する
    if (isWaitingP2Clear_ || isWaitingP3Clear_) {
        MaintainEnemyPositionsZ();

        // 全滅検知 → PlayerTutorial へ完了通知
        if (enemyManager_->GetEnemyes().empty()) {
            if (isWaitingP2Clear_) {
                isWaitingP2Clear_ = false;
                playerTutorial_->NotifyP2AllEnemiesDefeated();
            } else if (isWaitingP3Clear_) {
                isWaitingP3Clear_ = false;
                playerTutorial_->NotifyP3AllEnemiesDefeated();
            }
        }
    }
}

void EnemyTutorial::SpawnEnemiesForStep(float targetStepKey)
{
    if (!player_ || !enemyManager_) {
        return;
    }

    const Vector3 playerPos = player_->GetTranslate();
    const auto& popDatas = enemyManager_->GetPopDatas();

    for (const auto& baseData : popDatas) {
        if (std::fabs(baseData.spawn_Z - targetStepKey) > 0.01f) {
            continue;
        }

        EnemyPopData spawned = baseData;
        // プレイヤーの現在位置を基準に前方一定距離へ相対配置
        spawned.popPosition.x = baseData.popPosition.x;
        spawned.popPosition.y = baseData.popPosition.y;
        spawned.popPosition.z = playerPos.z + kFollowOffsetZ;

        // ウェイポイントの Z 座標もプレイヤー前方オフセットへ揃える
        for (auto& wp : spawned.waypoints) {
            wp.pos.z = spawned.popPosition.z;
        }

        enemyManager_->PopEnemyCheck(spawned);
    }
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