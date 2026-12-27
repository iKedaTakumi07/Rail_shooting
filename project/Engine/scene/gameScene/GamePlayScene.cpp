#include "GamePlayScene.h"
#include "../../../Game/Camera/CameraController.h"
#include "../../../Game/Collision/CollisionManager.h"
#include "../../../Game/Enemy/EnemyManager.h"
#include "../../../Game/Enemy/EnemyTutorial.h"
#include "../../../Game/Enemy/base/BaseEnemy.h"
#include "../../../Game/Loader/GameScoreManager.h"
#include "../../../Game/Loader/StageDataEditor.h"
#include "../../../Game/Loader/StageDataLoad.h"
#include "../../../Game/Player/MainBody/Player.h"
#include "../../../Game/Player/PlayerManager.h"
#include "../../../Game/Player/PlayerTutorial.h"
#include "../../../Game/SceneTransition.h"
#include "../../../Game/UI/Game/HitUI.h"
#include "../../../Game/UI/Game/IntroUI.h"
#include "../../../Game/UI/Game/PauseUI.h"
#include "../../../Game/UI/Result/ClearUI.h"
#include "../../../Game/stage/Skydome.h"
#include "../../../Game/stage/StageManager.h"
#include "../../../Game/stage/StageObjectManager.h"
#include "../../../Game/stage/StageObjectTutorial.h"
#include "../../2d/Sprite.h"
#include "../../2d/SpriteCommon.h"
#include "../../3d/CPUParticle/CPUParticleManager.h"
#include "../../3d/CameraManager.h"
#include "../../3d/GPUParticleManager.h"
#include "../../3d/Object3dCommon.h"
#include "../../3d/Skybox/SkyBoxCommon.h"
#include "../../3d/Skybox/Skybox.h"
#include "../../io/Input.h"
#include "../../loader/TextureLoader.h"
#include "../SceneManager.h"

namespace MyEngine {
void GamePlayScene::Finalize()
{
    fanfare_.Unload();
    clearSE_.Unload();
}

GamePlayScene::GamePlayScene()
{
}

GamePlayScene::~GamePlayScene() = default;

void GamePlayScene::Initialize()
{
    TextureLoader::GetInstance()->Load(SceneAssetGroup::kGamePlay);
    isTutorialStage_ = (StageDataLoad::GetInstance()->GetloadNumber() == 1);
    if (isTutorialStage_) {
        TextureLoader::GetInstance()->Load(SceneAssetGroup::kTutorial);
    }
    GPUParticleManager::GetInstance()->ParticleGroupClrea();

    CameraManager::GetInstance()->Clear();
    GameScoreManager::GetInstance()->Reset();

    Camera* mainCamera = CameraManager::GetInstance()->CreateCamera("PlayMain");
    mainCamera->SetTranslate({ 0.0f, 0.0f, -15.0f });
    mainCamera->SetRotate({ 0.0f, 0.0f, 0.0f });

    Camera* bossCamera = CameraManager::GetInstance()->CreateCamera("PlayBoss");
    bossCamera->SetTranslate({ 0.0f, 10.0f, -40.0f });

    HitUI::GetInstance()->Initialize();

    // skydox = std::make_unique<Skybox>();
    // skydox->Initialize("resources/rostock_laage_airport_4k.dds");

    // fanfare.SoundLoadFile("resources/fanfare.wav");
    // clearSe.SoundLoadFile("resources/stage.mp3");

    stageManager_ = std::make_unique<StageManager>();
    stageManager_->Initialize(StageDataLoad::GetInstance()->GetStageData());

    playerManager_ = std::make_unique<PlayerManager>();
    playerManager_->Initialize();
    Player* player = playerManager_->GetPlayer();

    enemyManager_ = std::make_unique<EnemyManager>();
    enemyManager_->Initialize(player, StageDataLoad::GetInstance()->GetEnemyPopData()); // 読み込むファイルを決めるクラス(インスタンス化)で作成する
    player->SetEnemyManager(enemyManager_.get());

    collisionManager_ = std::make_unique<CollisionManager>();

    cameraController_ = std::make_unique<CameraController>();
    cameraController_->Initialize(player);

    transition_ = std::make_unique<SceneTransition>();
    transition_->Initialize("resources/noise2.png");

    stageObject_ = std::make_unique<StageObjectManager>();
    stageObject_->Initialize(StageDataLoad::GetInstance()->GetStageObjectData(), player);
    player->SetsStageObjectManager(stageObject_.get());

    if (isTutorialStage_) {
        playerTutorial_ = std::make_unique<PlayerTutorial>();
        enemyTutorial_ = std::make_unique<EnemyTutorial>();
        stageObjectTutorial_ = std::make_unique<StageObjectTutorial>();

        // ステップ切替時に StageObjectTutorial と EnemyTutorial の両方を呼ぶ
        playerTutorial_->SetOnStepEnter([this](TutorialStep step) {
            if (stageObjectTutorial_) {
                stageObjectTutorial_->OnStepEnter(step);
            }
            if (enemyTutorial_) {
                enemyTutorial_->OnStepEnter(step);
            }
        });

        // 先に Manager 側の自動スポーンを止めてから PlayerTutorial を開始する
        stageObjectTutorial_->Initialize(player, stageObject_.get(), playerTutorial_.get());
        enemyTutorial_->Initialize(player, enemyManager_.get(), playerTutorial_.get());
        playerTutorial_->Initialize(player);
    } else {
        playerTutorial_.reset();
        enemyTutorial_.reset();
        stageObjectTutorial_.reset();
    }

    clearUI_ = std::make_unique<ClearUI>();
    clearUI_->Initialize();

    pauseUI_ = std::make_unique<PauseUI>();
    pauseUI_->Initialize();

    introUI_ = std::make_unique<IntroUI>();
    introUI_->Initialize();

    gameOverUI_ = std::make_unique<GameOverUI>();
    gameOverUI_->Initialize();

    skydome_ = std::make_unique<Skydome>();
    skydome_->Initialize();

    stageDataEditor_ = std::make_unique<StageDataEditor>();
    stageDataEditor_->Initialize(enemyManager_.get(), stageObject_.get(), stageManager_.get());

    pausedState_.reset();
    ChangeState(std::make_unique<IntroState>());

    // 音がうるさいので停止中
    // Audio::GetInstance()->Play(fanfare);
    // Audio::GetInstance()->Play(clearSe);
}

void GamePlayScene::Update()
{
    auto* input = Input::GetInstance();
    float deltaTime = SceneManager::GetInstance()->GetDeltaTime();

    if (isSceneFinished_) {
        return;
    }

#ifdef USE_IMGUI
    // リリース版使用不可
    if (input->TriggerKey(DIK_T)) {
        FinishAndChangeScene("TITLE");
        return;
    }

    if (input->TriggerKey(DIK_P)) {
        CameraManager::GetInstance()->SetActiveCamera("PlayMain");
    }
    if (input->TriggerKey(DIK_B)) {
        CameraManager::GetInstance()->SetActiveCamera("PlayBoss");
    }

    stageDataEditor_->DrawImGui();
    playerManager_->DrawImGui();

#endif // DEBUG

    skydome_->Update();

    if (isTutorialStage_ && playerTutorial_) {
        playerTutorial_->Update(deltaTime);
        if (stageObjectTutorial_) {
            stageObjectTutorial_->Update();
        }
        if (enemyTutorial_) {
            enemyTutorial_->Update();
        }

        if (playerTutorial_->ShouldExitToSelect()) {
            FinishAndChangeScene("SELECT");
            return;
        }
    }

    if (currentState_) {
        currentState_->Update(*this, deltaTime);
    }
    HitUI::GetInstance()->Update();
}

void GamePlayScene::Draw()
{

    Object3dCommon::GetInstance()->PrepareObjectDraw();

    //
    // モデルデータ
    //
    skydome_->Draw();
    stageObject_->GrauondDraw();

    playerManager_->Draw();
    enemyManager_->Draw();
    stageObject_->Draw();

#ifdef USE_IMGUI
    stageDataEditor_->DrawPreview();

    // リリース版使用不可
    Object3dCommon::GetInstance()->PreLineObjectDraw();
    if (currentState_) {
        currentState_->DrawDebug(*this);
    }
#endif // DEBUG

    SkyBoxCommon::GetInstance()->PrepareObjectDraw();

    CPUParticleManager::GetInstance()->Draw();

    GPUParticleManager::GetInstance()->Draw();

    // 早期割り込み描画(そのうちインスタンス化したオーダー型実行関数作るカモメ)
    bool isEarlyBlur = (playerManager_ && playerManager_->GetPlayer() && playerManager_->GetPlayer()->IsSpeedChange());
    if (isEarlyBlur) {
        PostProcess::GetInstance()->ExecuteEarlyAndBeginInterrupt(
            PostProcess::EffectType::RadialBlur,
            PostProcess::InterruptScene::kSprite);
    }

    //
    // 2d/スプライト
    //
    SpriteCommon::GetInstance()->PrepareSpriteDraw();
    introUI_->SpritDraw();
    playerManager_->SpritDraw();
    enemyManager_->SpriteDraw();
    clearUI_->SpritDraw();
    pauseUI_->SpritDraw();
    HitUI::GetInstance()->Draw();
    if (isTutorialStage_ && playerTutorial_) {
        playerTutorial_->Draw();
    }
    if (currentState_) {
        currentState_->DrawSprite(*this);
    }
}

void GamePlayScene::ChangeState(std::unique_ptr<IGamePlayState> nextState)
{
    if (currentState_) {
        currentState_->Exit(*this);
    }
    currentState_ = std::move(nextState);
    if (currentState_) {
        currentState_->Enter(*this);
    }
}

void GamePlayScene::PushPauseState()
{
    if (currentState_) {
        currentState_->OnPause(*this);
        pausedState_ = std::move(currentState_);
    }
    currentState_ = std::make_unique<PauseState>();
    currentState_->Enter(*this);
}

void GamePlayScene::PopPauseState()
{
    if (currentState_) {
        currentState_->Exit(*this);
    }
    if (pausedState_) {
        currentState_ = std::move(pausedState_);
        currentState_->OnResume(*this);
    }
}

void GamePlayScene::FinishAndChangeScene(const std::string& nextSceneName)
{
    isSceneFinished_ = true;
    SceneManager::GetInstance()->ChangeScene(nextSceneName);
}

void GamePlayScene::UpdateCollisions(bool includeStageObjectRoot)
{
    collisionManager_->Clear();
    playerManager_->RegisterColliders(collisionManager_.get());

    for (auto& enemy : enemyManager_->GetEnemyes()) {
        collisionManager_->AddCollider(enemy.get());
        for (auto& enemyBullet : enemy->GetBullets()) {
            collisionManager_->AddCollider(enemyBullet.get());
        }
    }
    for (auto& stageObj : stageObject_->GetstageObjects()) {
        collisionManager_->AddCollider(stageObj.get());
    }
    if (includeStageObjectRoot) {
        collisionManager_->AddCollider(stageObject_.get());
    }

    collisionManager_->CheckAllCollisions();
}
}