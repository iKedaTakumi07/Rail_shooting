#include "WindStreakParitcle.h"
#include "../../../Engine/3d/CameraManager.h"
#include "../../../Engine/3d/GPUParticleManager.h"
#include "../../../Engine/base/Math.h"
#include "../../../Engine/base/TextureManager.h"

void WindStreakParitcle::Initialize()
{
    TextureManager::getInstance()->LoadTexture("resources/particle/gradationLine.png");
    Camera* camera_ = CameraManager::GetInstance()->GetActiveCamera();

    auto* pm = GPUParticleManager::getInstance();
    pm->CreateParticleGroup("WindStreak", "resources/particle/gradationLine.png", ParticleMeshType::kBox, kBlendModeNormal, { 1.0f, 1.0f, 1.0f, 0.3f });

    Vector3 EmitPos = camera_->GetTranslate();
    EmitPos.z += 75.0f;

    WindEmitIndex_ = pm->AddEmitter("WindStreak",
        EmitPos,
        1.0f, // radius
        4, // 1回あたりの射出本数
        0.04f, // frequency（射出間隔）
        0.35f, // particleLifeTime（短命にしてキレを出す）
        { 0.0f, 0.0f, 0.0f }, // gravity なし
        { 0.0f, 0.0f, -60.0f }, // 手前方向（-Z）へ加速
        0.0f // airResistance なし
    );

    pm->SetEmitterEmitBox(
        WindEmitIndex_,
        Vector3(-18.0f, -10.0f, -5.0f),
        Vector3(18.0f, 10.0f, 5.0f),
        1);

    pm->SetEmitterSpeedRange(
        WindEmitIndex_,
        80.0f, // minSpeed
        120.0f, // maxSpeed
        Vector3(0.0f, 0.0f, -1.0f), // minVel
        Vector3(0.0f, 0.0f, -1.0f) // maxVel
    );

    pm->SetEmitterScaleRange(
        WindEmitIndex_,
        Vector3(0.08f, 0.08f, 3.0f), // minStartScale
        Vector3(0.12f, 0.12f, 5.0f), // maxStartScale
        Vector3(0.0f, 0.0f, 1.0f), // minEndScale
        Vector3(0.0f, 0.0f, 2.0f) // maxEndScale
    );
}

void WindStreakParitcle::Emit(Vector3 pos) const
{
}

void WindStreakParitcle::Update(float speedMultiplier)
{
    auto* pm = GPUParticleManager::getInstance();
    Camera* camera_ = CameraManager::GetInstance()->GetActiveCamera();

    Vector3 EmitPos = camera_->GetTranslate();
    EmitPos.z += 75.0f;
    pm->SetEmitterPosition(WindEmitIndex_, EmitPos);

    // ブースト時発生個数を上げる
    constexpr float kWindThreshold = 1.05f;
    bool shouldEmit = (speedMultiplier > kWindThreshold);

    if (shouldEmit) {
        pm->SetEmitterCount(WindEmitIndex_, 8);
    } else {
        pm->SetEmitterCount(WindEmitIndex_, 4);
    }
}
