#pragma once
#include "../../Engine/base/Math.h"
#include "StageObjectManager.h"

class Player;
class PlayerTutorial;
enum class TutorialStep;

class StageObjectTutorial {
public:
    void Initialize(Player* player, StageObjectManager* stageObjectManager, PlayerTutorial* playerTutorial);
    void Update();

    // PlayerTutorial::SetOnStepEnter に登録して呼ぶ
    void OnStepEnter(TutorialStep step);

private:
    void SpawnP1Obstacles();

private:
    Player* player_ = nullptr;
    StageObjectManager* stageObjectManager_ = nullptr;
    PlayerTutorial* playerTutorial_ = nullptr;

    // プレイヤー前方へ配置するオフセット Z
    static constexpr float kSpawnOffsetZ = 200.0f;

    bool isWaitingP1Clear_ = false;
    bool hitDuringAttempt_ = false;
    bool prevInvincible_ = false;

    // 通過判定用の基準 Z 座標
    float clearCheckTargetZ_ = 0.0f;
};
