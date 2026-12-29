#pragma once
#include "../../../Game/UI/Game/GameOverUI.h"
#include "../../3d/Camera.h"
#include "../../audio/Sound.h"
#include "../base/BaseScene.h"
#include "../gameState/GamePlayState.h"
#include <memory>

class StageDataEditor;
class IntroUI;
class Skydome;
class PauseUI;
class PlayerTutorial;
class SceneTransition;
class PlayerManager;
class EnemyManager;
class CameraController;
class ClearUI;
class StageObjectManager;
class StageManager;
class EnemyTutorial;
class CollisionManager;
class StageObjectTutorial;

namespace MyEngine {
class Model;
class Object3d;
class Skybox;
class GamePlayScene : public BaseScene {
public:
    GamePlayScene();
    ~GamePlayScene();

public:
    // 初期化
    void Initialize() override;

    // 終了
    void Finalize() override;

    // 毎フレーム更新
    void Update() override;

    // 描画
    void Draw() override;

public:
    void ChangeState(std::unique_ptr<IGamePlayState> nextState);
    void PushPauseState();
    void PopPauseState();
    void FinishAndChangeScene(const std::string& nextSceneName);
    void UpdateCollisions(bool includeStageObjectRoot = false);

    // 各get
    StageManager* GetStageManager() const { return stageManager_.get(); }
    PlayerManager* GetPlayerManager() const { return playerManager_.get(); }
    EnemyManager* GetEnemyManager() const { return enemyManager_.get(); }
    CameraController* GetCameraController() const { return cameraController_.get(); }
    StageObjectManager* GetStageObjectManager() const { return stageObject_.get(); }
    CollisionManager* GetCollisionManager() const { return collisionManager_.get(); }
    SceneTransition* GetTransition() const { return transition_.get(); }
    IntroUI* GetIntroUI() const { return introUI_.get(); }
    GameOverUI* GetGameOverUI() const { return gameOverUI_.get(); }
    ClearUI* GetClearUI() const { return clearUI_.get(); }
    PauseUI* GetPauseUI() const { return pauseUI_.get(); }
    bool IsTutorialStage() const { return isTutorialStage_; }
    PlayerTutorial* GetPlayerTutorial() const { return playerTutorial_.get(); }
    EnemyTutorial* GetEnemyTutorial() const { return enemyTutorial_.get(); }
    StageObjectTutorial* GetStageObjectTutorial() const { return stageObjectTutorial_.get(); }

private:
    std::unique_ptr<IGamePlayState> currentState_ = nullptr;
    std::unique_ptr<IGamePlayState> pausedState_ = nullptr;

    std::unique_ptr<Skybox> skydox_;

    // プレイヤー
    std::unique_ptr<PlayerManager> playerManager_;

    // 各チュートリアルクラス(マネージャークラス作るカモメ)
    std::unique_ptr<PlayerTutorial> playerTutorial_;
    std::unique_ptr<EnemyTutorial> enemyTutorial_;
    std::unique_ptr<StageObjectTutorial> stageObjectTutorial_;
    bool isTutorialStage_ = false;
    // 敵
    std::unique_ptr<EnemyManager> enemyManager_;

    // カメラ管理
    std::unique_ptr<CameraController> cameraController_;
    std::unique_ptr<Camera> playerMainCamera_; // プレイヤーのやつ
    std::unique_ptr<Camera> bossCamera_; // ボス演出用

    std::unique_ptr<Skydome> skydome_;
    std::unique_ptr<IntroUI> introUI_;
    std::unique_ptr<GameOverUI> gameOverUI_;

    // ステージ置物
    std::unique_ptr<StageObjectManager> stageObject_;
    std::unique_ptr<StageManager> stageManager_;
    std::unique_ptr<ClearUI> clearUI_;
    std::unique_ptr<PauseUI> pauseUI_;
    std::unique_ptr<SceneTransition> transition_;

    // 当たり半テオ
    std::unique_ptr<CollisionManager> collisionManager_;
    std::unique_ptr<StageDataEditor> stageDataEditor_;

    bool isSceneFinished_ = false;

    // 音声データ(のち音声クラス(インスタンス化)になると思われ)
    Sound fanfare_;
    Sound clearSE_;
};
}