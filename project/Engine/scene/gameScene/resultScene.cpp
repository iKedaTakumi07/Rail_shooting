#include "ResultScene.h"
#include "../../../Game/SceneTransition.h"
#include "../../../Game/UI//Result/ResultObject.h"
#include "../../../Game/UI//Result/ResultUI.h"
#include "../../../Game/stage/Skydome.h"
#include "../../2d/Sprite.h"
#include "../../2d/SpriteCommon.h"
#include "../../3d/CPUParticle/CPUParticleManager.h"
#include "../../3d/CPUParticle/ParticleEmitter.h"
#include "../../3d/Camera.h"
#include "../../3d/CameraManager.h"
#include "../../3d/GPUParticleManager.h"
#include "../../3d/Model.h"
#include "../../3d/ModelManager.h"
#include "../../3d/Object3d.h"
#include "../../3d/Object3dCommon.h"
#include "../../3d/Skybox/SkyBoxCommon.h"
#include "../../3d/Skybox/Skybox.h"
#include "../../Loder/TextureLoader.h"
#include "../../base/PostProcess.h"
#include "../../base/TextureManager.h"
#include "../../base/WinApp.h"
#include "../../io/Input.h"
#include "../SceneManager.h"
#include "math.h"
#include <random>
#include <utility>

namespace MyEngine {
ResultScene::ResultScene()
{
}

ResultScene::~ResultScene() = default;

void ResultScene::Initialize()
{
    GPUParticleManager::getInstance()->ParticleGroupClrea();
    TextureLoader::getInstance()->Load(SceneAssetGroup::kResult);

    Camera* mainCamera = CameraManager::GetInstance()->CreateCamera("PlayMain");
    mainCamera->SetTranslate({ 0.0f, 2.0f, -15.0f });

    CameraManager::GetInstance()->SetActiveCamera("PlayMain");

    resultObject_ = std::make_unique<ResultObject>();
    resultObject_->Initialize();

    ResultUI_ = std::make_unique<ResultUI>();
    ResultUI_->Initialize();

    Transition_ = std::make_unique<SceneTransition>();
    Transition_->Initialize("resources/noise3.png");

    skydome_ = std::make_unique<Skydome>();
    skydome_->Initialize();

    ChangeState(std::make_unique<SceneChange>());
}

void ResultScene::Finalize()
{
}

void ResultScene::Update()
{
    float deltaTime = SceneManager::GetInstance()->GetDeltaTime();

    if (isSceneFinished_) {
        return;
    }

    Transition_->Update(deltaTime);
    resultObject_->Update();
    ResultUI_->Update();
    skydome_->Update();

    if (currentState_) {
        currentState_->Update(*this, deltaTime);
    }
}

void ResultScene::Draw()
{
    Object3dCommon::GetInstance()->PrepareObjectDraw();

    skydome_->Draw();
    resultObject_->Draw();

#ifdef USE_IMGUI

#endif // USE_IMGUI

    SkyBoxCommon::GetInstance()->PrepareObjectDraw();
    // skydox->Draw();

    CPUParticleManager::getInstance()->Draw();
    GPUParticleManager::getInstance()->Draw();

    SpriteCommon::GetInstance()->PrepareSpriteDraw();
    ResultUI_->SpritDraw();
}

void ResultScene::ChangeState(std::unique_ptr<IResultSceneState> nextState)
{
    if (currentState_) {
        currentState_->Exit(*this);
    }
    currentState_ = std::move(nextState);
    if (currentState_) {
        currentState_->Enter(*this);
    }
}

void ResultScene::FinishAndChangeScene(const std::string& nextSceneName)
{
    isSceneFinished_ = true;
    SceneManager::GetInstance()->ChangeScene(nextSceneName);
}
}