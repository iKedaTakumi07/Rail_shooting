#include "SelectScene.h"
#include "../../../Game/Loader/StageDataLoad.h"
#include "../../../Game/Particle/GalaxyParticle.h"
#include "../../../Game/SceneTransition.h"
#include "../../../Game/UI/Select/SelectUIObject.h"
#include "../../../Game/UI/Select/StageSelectUI.h"
#include "../../../Game/stage/Skydome.h"
#include "../../2d/SpriteCommon.h"
#include "../../3d/CPUParticle/CPUParticleManager.h"
#include "../../3d/Camera.h"
#include "../../3d/CameraManager.h"
#include "../../3d/Object3d.h"
#include "../../3d/Object3dCommon.h"
#include "../../3d/Skybox/SkyBoxCommon.h"
#include "../../audio/SoundManager.h"
#include "../../io/Input.h"
#include "../../loader/SoundLoader.h"
#include "../../loader/TextureLoader.h"
#include "../SceneManager.h"
namespace MyEngine {
SelectScene::SelectScene()
{
}

SelectScene::~SelectScene() = default;

void SelectScene::Finalize()
{
}

void SelectScene::Initialize()
{
    TextureLoader::GetInstance()->Load(SceneAssetGroup::kCommon); // 必要ないはず。念入りに
    TextureLoader::GetInstance()->Load(SceneAssetGroup::kSelect);

    SoundLoader::GetInstance()->Load(SceneAssetSoundGroup::kCommon);
    SoundLoader::GetInstance()->Load(SceneAssetSoundGroup::kSelect);

    Camera* mainCamera = CameraManager::GetInstance()->CreateCamera("PlayMain");
    mainCamera->SetTranslate({ 0.0f, 2.0f, -15.0f });

    CameraManager::GetInstance()->SetActiveCamera("PlayMain");

    selectUIObject_ = std::make_unique<SelectUIObject>();
    selectUIObject_->Initialize();

    stageSelectUI_ = std::make_unique<StageSelectUI>();
    stageSelectUI_->Initialize(selectUIObject_.get());

    skydome_ = std::make_unique<Skydome>();
    skydome_->Initialize();
    skydome_->SetTexture("resources/skydone/sky_night.png");

    galaxyParticle_ = std::make_unique<GalaxyParticle>();
    galaxyParticle_->Initialize();

    particleTimer_ = 0.0f;

    SoundManager::GetInstance()->Play("selectBGM", 0.5f);
}

void SelectScene::Update()
{
    float deltaTime = SceneManager::GetInstance()->GetDeltaTime();
    auto* camera = CameraManager::GetInstance()->GetActiveCamera();

    selectUIObject_->Update(deltaTime, stageSelectUI_->GetState() == StageSelectUI::State::kSortie);
    stageSelectUI_->Update(deltaTime);
    skydome_->Update();

    // 星の輝きをパーティクルで再現
    particleTimer_ += deltaTime;
    if (particleTimer_ >= 0.5f) {
        Vector3 cameraPos = camera->GetTranslate();
        Vector3 tragetPosMax = { cameraPos.x + 100.0f, cameraPos.y + 100.0f, 200.0f };
        Vector3 tragetPosMin = { cameraPos.x - 100.0f, cameraPos.y - 100.0f, 100.0f };
        galaxyParticle_->SetMaxPos(tragetPosMax);
        galaxyParticle_->SetMinPos(tragetPosMin);

        particleTimer_ -= 0.5f;
        galaxyParticle_->NewParticle();
    }

    if (stageSelectUI_->IsGameChangeFinished()) {
        SceneManager::GetInstance()->ChangeScene("GAMEPLAY");
        SoundManager::GetInstance()->StopAll();
    } else if (stageSelectUI_->IsTitleBackFinished()) {
        SceneManager::GetInstance()->ChangeScene("TITLE");
        SoundManager::GetInstance()->StopAll();
    }
}

void SelectScene::Draw()
{
    Object3dCommon::GetInstance()->PrepareObjectDraw();
    //
    // モデルデータ
    //
    skydome_->Draw();
    selectUIObject_->Draw();

    SkyBoxCommon::GetInstance()->PrepareObjectDraw();

    //
    // 2d/スプライト
    //
    SpriteCommon::GetInstance()->PrepareSpriteDraw();

    stageSelectUI_->SpriteDraw();

    CPUParticleManager::GetInstance()->Draw();
}
}