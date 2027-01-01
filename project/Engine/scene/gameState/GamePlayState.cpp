#include "GamePlayState.h"
#include "../../../Game/Camera/CameraController.h"
#include "../../../Game/Collision/CollisionManager.h"
#include "../../../Game/Enemy/EnemyManager.h"
#include "../../../Game/Enemy/EnemyTutorial.h"
#include "../../../Game/Player/MainBody/Player.h"
#include "../../../Game/Player/PlayerManager.h"
#include "../../../Game/Player/PlayerTutorial.h"
#include "../../../Game/SceneTransition.h"
#include "../../../Game/UI/Game/GameOverUI.h"
#include "../../../Game/UI/Game/IntroUI.h"
#include "../../../Game/UI/Game/PauseUI.h"
#include "../../../Game/UI/Result/ClearUI.h"
#include "../../../Game/stage/StageManager.h"
#include "../../../Game/stage/StageObjectManager.h"
#include "../../../Game/stage/StageObjectTutorial.h"
#include "../../3d/CameraManager.h"
#include "../../audio/SoundManager.h"
#include "../SceneManager.h"
#include "../gameScene/GamePlayScene.h"
#include <memory>
namespace MyEngine {
// イントロ
void IntroState::Update(GamePlayScene& scene, float deltaTime)
{
    (void)deltaTime;
    auto* stageManager = scene.GetStageManager();
    auto* pauseUI = scene.GetPauseUI();
    auto* introUI = scene.GetIntroUI();
    auto* playerManager = scene.GetPlayerManager();

    stageManager->Update();
    Vector3 railPos = stageManager->CalcRailPosition();
    Vector2 railMoveLimit = stageManager->CalcRailMoveLimit();

    pauseUI->Update();
    if (pauseUI->GetPause()) {
        scene.PushPauseState();
        return;
    }

    Player* player = playerManager->GetPlayer();
    player->SetBasePosition(railPos);
    player->SetMoveLimit(railMoveLimit.x, railMoveLimit.y);

    // 進行速度の5秒分
    float currentZ = stageManager->GetCurrentZ();
    constexpr float kIntroDistance = 50.0f;
    float progress = (currentZ - (-kIntroDistance)) / kIntroDistance;

    bool isFinished = false;
    if (progress >= 1.0f) {
        progress = 1.0f;
        introUI->SetIntroEnd(true);
        isFinished = true;
    }

    playerManager->UpdateIntro(progress);
    scene.GetCameraController()->UpdateIntro(railPos);
    introUI->Update(progress);

    scene.GetEnemyManager()->Update();
    scene.GetStageObjectManager()->Update();

    if (isFinished) {
        scene.ChangeState(std::make_unique<PlayState>());
    }
}

void IntroState::OnPause(GamePlayScene& scene)
{
    scene.GetIntroUI()->SetiskPause(true);
}

void IntroState::OnResume(GamePlayScene& scene)
{
    scene.GetIntroUI()->SetiskPause(false);
}

// プレイ画面
void PlayState::Update(GamePlayScene& scene, float deltaTime)
{
    (void)deltaTime;
    auto* stageManager = scene.GetStageManager();
    auto* pauseUI = scene.GetPauseUI();
    auto* playerManager = scene.GetPlayerManager();
    auto* enemyManager = scene.GetEnemyManager();

    Vector3 railPos = stageManager->CalcRailPosition();
    Vector2 railMoveLimit = stageManager->CalcRailMoveLimit();

    pauseUI->Update();
    if (pauseUI->GetPause()) {
        scene.PushPauseState();
        return;
    }

    if (scene.IsTutorialStage()) {
        if (auto* playerTutorial = scene.GetPlayerTutorial()) {
            playerTutorial->Update(deltaTime);
            if (auto* stageObjTutorial = scene.GetStageObjectTutorial()) {
                stageObjTutorial->Update();
            }
            if (auto* enemyTutorial = scene.GetEnemyTutorial()) {
                enemyTutorial->Update();
            }
            // ステップ6完了時はクリア演出（ClearState）へ遷移
            if (playerTutorial->ShouldEnterClearState()) {
                scene.ChangeState(std::make_unique<ClearState>());
                return;
            }
            // ESC / START による途中中断のみ即 SELECT へ戻る
            if (playerTutorial->ShouldExitToSelect()) {
                SoundManager::GetInstance()->StopAll();
                scene.FinishAndChangeScene("SELECT");
                return;
            }
        }
    }

    Player* player = playerManager->GetPlayer();
    player->SetBasePosition(railPos);
    player->SetMoveLimit(railMoveLimit.x, railMoveLimit.y);
    playerManager->Update();
    stageManager->SetScrollSpeedMultiplier(player->GetSpeedChangeDir());

    stageManager->Update();

    if (player->IsExplosion()) {
        SoundManager::GetInstance()->Stop("gameBGM");
        scene.ChangeState(std::make_unique<GameOverState>(true));
        return;
    } else if (player->IsDead()) {
        scene.ChangeState(std::make_unique<DeadState>());
        return;
    }

    scene.GetCameraController()->Update(railPos);
    enemyManager->Update();
    scene.GetStageObjectManager()->Update();

    // 当たり判定一括更新
    scene.UpdateCollisions();

    // クリア条件判定
    if (enemyManager->IsAllEnemiesCleared() && stageManager->IsReachedEnd()) {
        scene.ChangeState(std::make_unique<ClearState>());
    }
}

void PlayState::DrawDebug(GamePlayScene& scene)
{
    scene.GetCollisionManager()->DrawDebug(CameraManager::GetInstance()->GetActiveCamera());
}

void PlayState::DrawSprite(GamePlayScene& scene)
{
    if (scene.IsTutorialStage()) {
        if (auto* playerTutorial = scene.GetPlayerTutorial()) {
            playerTutorial->Draw();
        }
    }
}

void DeadState::Enter(GamePlayScene& scene)
{
    SoundManager::GetInstance()->Stop("gameBGM");
    scene.GetGameOverUI()->Start(false);
}

// 死亡演出
void DeadState::Update(GamePlayScene& scene, float deltaTime)
{
    auto* stageManager = scene.GetStageManager();
    auto* playerManager = scene.GetPlayerManager();
    auto* gameOverUI = scene.GetGameOverUI();

    Player* player = playerManager->GetPlayer();
    stageManager->Update();
    Vector3 railPos = stageManager->CalcRailPosition();
    Vector2 railMoveLimit = stageManager->CalcRailMoveLimit();

    player->SetMoveLimit(railMoveLimit.x, railMoveLimit.y);
    player->SetBasePosition(railPos);
    playerManager->Update();

    gameOverUI->Update(deltaTime);

    if (player->IsExplosion()) {
        gameOverUI->ClearExplosionTrigger();

        scene.ChangeState(std::make_unique<GameOverState>(false));
        return;
    }

    scene.GetCameraController()->UpdateDead(railPos);
    scene.GetEnemyManager()->Update();
    scene.GetStageObjectManager()->Update();

    scene.UpdateCollisions();
}

// ゲームオーバー
void GameOverState::Enter(GamePlayScene& scene)
{
    
    if (auto* stageManager = scene.GetStageManager()) {
        stageManager->ResetBoostEffects();
        SoundManager::GetInstance()->Play("gameOverBGM");
    }

    if (isImmediateExplosion_) {
        scene.GetGameOverUI()->Start(true);
    }
}

void GameOverState::Update(GamePlayScene& scene, float deltaTime)
{
    auto* gameOverUI = scene.GetGameOverUI();

    scene.GetPlayerManager()->Update();
    scene.GetEnemyManager()->Update();
    scene.GetStageObjectManager()->Update();

    gameOverUI->Update(deltaTime);

    if (gameOverUI->IsInteractive() && gameOverUI->IsSelected()) {
        if (gameOverUI->GetSelectedOption() == GameOverUI::SelectOption::kRetry) {
            SoundManager::GetInstance()->StopAll();
            scene.FinishAndChangeScene("GAMEPLAY");
        } else {
            SoundManager::GetInstance()->StopAll();
            scene.FinishAndChangeScene("SELECT");
        }
    }
}

void GameOverState::DrawSprite(GamePlayScene& scene)
{
    scene.GetGameOverUI()->SpritDraw();
}

// ポーズ
void PauseState::Update(GamePlayScene& scene, float deltaTime)
{
    auto* pauseUI = scene.GetPauseUI();
    auto* playerManager = scene.GetPlayerManager();
    auto* enemyManager = scene.GetEnemyManager();

    playerManager->UpdatePause();
    enemyManager->UpdatePause();
    pauseUI->Update();

    if (pauseUI->GetResetOrder()) {
        if (!isChange_ && !isReset_) {
            isReset_ = true;
            SoundManager::GetInstance()->StopAll();
            scene.FinishAndChangeScene("GAMEPLAY");
        }
        return;
    }

    if (pauseUI->GetSelectOrder()) {
        if (!isChange_ && !isReset_) {
            isChange_ = true;
            scene.GetTransition()->Start(SceneTransition::State::kOut, 0.5f);
        }

        changeTimer_ -= deltaTime;
        if (changeTimer_ <= 0.0f) {
            SoundManager::GetInstance()->StopAll();
            scene.FinishAndChangeScene("SELECT");
        }
        return;
    }

    if (!pauseUI->GetPause() && !isChange_ && !isReset_) {
        scene.PopPauseState();
    }
}

// クリア
void ClearState::Enter(GamePlayScene& scene)
{
    clearTimer_ = 0.0f;
    scene.GetPlayerManager()->GetPlayer()->SetIsClear(true);
}

void ClearState::Update(GamePlayScene& scene, float deltaTime)
{
    clearTimer_ += deltaTime;

    scene.GetPlayerManager()->UpdateClear();

    auto* transition = scene.GetTransition();
    if (clearTimer_ >= 4.0f && transition->GetState() == SceneTransition::State::kNone) {
        transition->Start(SceneTransition::State::kOut, 1.0f);
    }

    transition->Update(deltaTime);
    scene.GetStageObjectManager()->ClearUpdate();
    scene.GetClearUI()->Update(clearTimer_);

    if (clearTimer_ >= 5.0f) {
        if (scene.IsTutorialStage()) {
            SoundManager::GetInstance()->StopAll();
            scene.FinishAndChangeScene("SELECT");
        } else {
            SoundManager::GetInstance()->StopAll();
            scene.FinishAndChangeScene("RESULT");
        }
    }
}
}