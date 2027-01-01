#include "TitleScene.h"
#include "../../../Game/Particle/GalaxyParticle.h"
#include "../../../Game/Player/MainBody/TitleFloating.h"
#include "../../../Game/SceneTransition.h"
#include "../../../Game/UI/Title/TitleUI.h"
#include "../../../Game/stage//object/Meteorite.h"
#include "../../../Game/stage/Skydome.h"
#include "../../2d/Sprite.h"
#include "../../2d/SpriteCommon.h"
#include "../../3d/CPUParticle/CPUParticleManager.h"
#include "../../3d/Camera.h"
#include "../../3d/CameraManager.h"
#include "../../3d/GPUParticleManager.h"
#include "../../3d/ModelManager.h"
#include "../../3d/Object3d.h"
#include "../../3d/Object3dCommon.h"
#include "../../3d/Skybox/SkyBoxCommon.h"
#include "../../audio/SoundManager.h"
#include "../../base/Math.h"
#include "../../base/PostProcess.h"
#include "../../base/TextureManager.h"
#include "../../base/WinApp.h"
#include "../../io/Input.h"
#include "../../loader/SoundLoader.h"
#include "../../loader/TextureLoader.h"
#include "../SceneManager.h"
#include <random>

namespace MyEngine {
TitleScene::TitleScene()
{
}
TitleScene::~TitleScene() = default;

void TitleScene::Initialize()
{
    TextureLoader::GetInstance()->Load(SceneAssetGroup::kCommon);
    TextureLoader::GetInstance()->Load(SceneAssetGroup::kTitle);
    SoundLoader::GetInstance()->Load(SceneAssetSoundGroup::kCommon);
    SoundLoader::GetInstance()->Load(SceneAssetSoundGroup::kTitle);

    Camera* mainCamera = CameraManager::GetInstance()->CreateCamera("PlayMain");
    mainCamera->SetTranslate({ 0.0f, 0.0f, -30.0f });

    Camera* subCamera = CameraManager::GetInstance()->CreateCamera("SubView");
    subCamera->SetTranslate({ 0.0f, 10.0f, -40.0f });

    CameraManager::GetInstance()->SetActiveCamera("PlayMain");

    ModelManager::GetInstance()->LoadModel("axis.obj");
    ModelManager::GetInstance()->LoadModel("terrain.obj");
    ModelManager::GetInstance()->LoadModel("plane.gltf");
    ModelManager::GetInstance()->LoadModel("AnimatedCube.gltf");
    ModelManager::GetInstance()->LoadModel("simpleSkin/simpleSkin.gltf");
    ModelManager::GetInstance()->LoadModel("human/walk.gltf");
    ModelManager::GetInstance()->LoadModel("human/sneakWalk.gltf");

    transition_ = std::make_unique<SceneTransition>();
    transition_->Initialize("resources/noise5.png");

    galaxyParticle_ = std::make_unique<GalaxyParticle>();
    galaxyParticle_->Initialize();

    particleTimer_ = 0.0f;

    titleUI_ = std::make_unique<TitleUI>();
    titleUI_->Initialize();

    skydome_ = std::make_unique<Skydome>();
    skydome_->Initialize();
    skydome_->SetTexture("resources/skydone/sky_night.png");

    titleFloating_ = std::make_unique<TitleFloating>();
    titleFloating_->Initialize();
    titleFloating_->SetStartPos(Vector3(-20.0f, 0.0f, 0.0f));
    titleFloating_->SetEndPos(Vector3(0.0f, 0.0f, 0.0f));

    meteorite_ = std::make_unique<Meteorite>();
    meteorite_->Initialize();

    SoundManager::GetInstance()->Play("titleBGM", 0.5f);

    transition_->Start(SceneTransition::State::kIn, 1.0f);
}

void TitleScene::Finalize()
{
}

void TitleScene::Update()
{
    auto* input = Input::GetInstance();
    float deltaTime = SceneManager::GetInstance()->GetDeltaTime();
    auto* camera = CameraManager::GetInstance()->GetActiveCamera();
    cameraPos_ = camera->GetTranslate();

#ifdef USE_IMGUI
    if (input->TriggerKey(DIK_9)) {
        CameraManager::GetInstance()->SetActiveCamera("PlayMain");
    }
    if (input->TriggerKey(DIK_0)) {
        CameraManager::GetInstance()->SetActiveCamera("SubView");
    }
    if (input->TriggerKey(DIK_1)) {
        SceneManager::GetInstance()->ChangeScene("TEST");
    }

#endif // USE_IMGUI

    titleUI_->Update();
    skydome_->Update();
    titleFloating_->Update();
    meteorite_->Update();
    transition_->Update(deltaTime);

    if (titleUI_->GetIsEndGame()) {
        SoundManager::GetInstance()->StopAll();
        SceneManager::GetInstance()->RequestEnd();
        return;
    }

    sceneTransitionTimer_ -= deltaTime;
    if (sceneTransitionTimer_ <= 0.0f) {
        titleSceneTransition_ = true;
    }

    // ゲームスタート処理
    if (!isChange_) {
        if (titleUI_->GetIsStartGame() && titleSceneTransition_) {
            isChange_ = true;
            transition_->SetMask("resources/noise4.png");
            transition_->Start(SceneTransition::State::kOut, sceneChangeTimer_);

            Vector3 pos = titleFloating_->GetPosition();
            if (titleFloating_->GetIntro()) {
                pos = Vector3(0.0f, 0.0f, 0.0f);
            }
            float offsetX = 20.0f;
            pos.x += offsetX;
            titleFloating_->SetEndPos(Vector3(pos.x, 0.0f, 0.0f));
            titleFloating_->SetSortie(true);
        }
    } else {
        sceneChangeTimer_ -= deltaTime;
        if (sceneChangeTimer_ <= 0.0f) {
            SoundManager::GetInstance()->StopAll();
            SceneManager::GetInstance()->ChangeScene("SELECT");
        }
    }

    // x座標だけ追尾
    if (!titleFloating_->GetIntro() && !titleFloating_->GetSortie()) {

        cameraPos_.x = titleFloating_->GetPosition().x;
        CameraManager::GetInstance()->GetActiveCamera()->SetTranslate(cameraPos_);
    }

    // 星の輝きをパーティクルで再現
    particleTimer_ += deltaTime;
    if (particleTimer_ >= 0.5f) {
        Vector3 TragetPosMax = { cameraPos_.x + 100.0f, cameraPos_.y + 100.0f, 200.0f };
        Vector3 TragetPosMin = { cameraPos_.x - 100.0f, cameraPos_.y - 100.0f, 100.0f };
        galaxyParticle_->SetMaxPos(TragetPosMax);
        galaxyParticle_->SetMinPos(TragetPosMin);

        particleTimer_ -= 0.5f;
        galaxyParticle_->NewParticle();
    }
}

void TitleScene::Draw()
{
    //
    // モデルデータ
    //
    Object3dCommon::GetInstance()->PrepareObjectDraw();

    skydome_->Draw();
    titleFloating_->Draw();
    meteorite_->Draw();

#ifdef USE_IMGUI

#endif // USE_IMGUI

    CPUParticleManager::GetInstance()->Draw();
    GPUParticleManager::GetInstance()->Draw();

    SkyBoxCommon::GetInstance()->PrepareObjectDraw();

    SpriteCommon::GetInstance()->PrepareSpriteDraw();
    titleUI_->SpriteDraw();
}
}