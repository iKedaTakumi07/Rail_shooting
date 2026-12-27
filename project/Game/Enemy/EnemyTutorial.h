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
    int SpawnEnemiesForStep(float targetStepKey);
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

    // p2メータ用
    int p2TotalCount_ = 0;

    static constexpr float kP3GraceDuration = 0.75f;
    bool isP3GraceActive_ = false;
    float p3GraceTimer_ = 0.0f;
    int p3KilledInWindow_ = 0;
    size_t prevEnemyCount_ = 0;

    bool isWaitingP2Clear_ = false;
    bool isWaitingP3Clear_ = false;
};