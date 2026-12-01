#include "WindStreakParitcle.h"
#include "../../../Engine/3d/CameraManager.h"
#include "../../../Engine/3d/GPUParticleManager.h"
#include "../../../Engine/base/TextureManager.h"

void WindStreakParitcle::Initialize()
{
    TextureManager::getInstance()->LoadTexture("resources/gradationLine.png");
    Camera* camera_ = CameraManager::GetInstance()->GetActiveCamera();

    auto* pm = GPUParticleManager::getInstance();
    pm->CreateParticleGroup("WindStreak", "resources/particle/gradationLine.png", ParticleMeshType::kLine, kBlendModeAdd, { 0.8f, 0.95f, 1.0f, 0.6f });

    WindEmit_ = pm->AddEmitter(
        "WindStreak",
        camera_->GetTranslate(), // カメラ前方（例: カメラ位置 + 前方 25.0f）
        1.0f, // radius
        4, // 1回あたりの射出本数
        0.04f, // frequency（射出間隔）
        0.35f, // particleLifeTime（短命にしてキレを出す）
        { 0.0f, 0.0f, 0.0f }, // gravity なし
        { 0.0f, 0.0f, -20.0f }, // 手前方向（-Z）へ加速
        0.0f // airResistance なし
    );
}

void WindStreakParitcle::Emit(Vector3 pos) const
{
}

void WindStreakParitcle::Update()
{
}
