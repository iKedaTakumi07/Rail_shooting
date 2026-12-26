#pragma once
#include "../../Engine/base/Math.h"
#include "EnemyManager.h"
#include <vector>

class Player;
class PlayerTutorial;
enum class TutorialStep;

class EnemyTutorial {
public:
    void Initialize(Player* player, EnemyManager* enemyManager, PlayerTutorial* playerTutorial);
    void Update();

    // PlayerTutorial::SetOnStepEnter に登録して呼ぶ
    void OnStepEnter(TutorialStep step);

private:
    void SpawnEnemiesForStep(float targetStepKey);
    void MaintainEnemyPositionsZ();

private:
    Player* player_ = nullptr;
    EnemyManager* enemyManager_ = nullptr;
    PlayerTutorial* playerTutorial_ = nullptr;

    // ステップ識別用の spawn_z キー（enemyPopData0.json と対応）
    static constexpr float kP2SpawnKeyZ = 10.0f;
    static constexpr float kP3SpawnKeyZ = 20.0f;

    // プレイヤー前方へ維持する基準 Z オフセット
    static constexpr float kFollowOffsetZ = 50.0f;

    bool isWaitingP2Clear_ = false;
    bool isWaitingP3Clear_ = false;
};