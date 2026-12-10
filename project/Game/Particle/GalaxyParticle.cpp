#include "GalaxyParticle.h"
#include "../../Engine/3d/CPUParticle/CPUParticleManager.h"
#include "../../Engine/base/Math.h"

using namespace MyEngine;
void GalaxyParticle::Initialize()
{
    // 事前に読み込ませるため多分?
    CPUParticleManager::GetInstance()->CreateParticleGroup("firstClassStar", "resources/firstClassStar.png", ParticleMeshType::kPlane, BlendMode::kBlendModeAdd);

    // ランダムエンジン初期化
    std::random_device seedGenerator;
    randomEngine_ = std::mt19937(seedGenerator());

    startColor_ = Vector4(1.0f, 1.0f, 1.0f, 1.0f);
    endColor_ = Vector4(1.0f, 1.0f, 1.0f, 0.0f);

    randomPos_.max = { 10.0f, 10.0f, 200.0f };
    randomPos_.min = { -10.0f, -10.0f, 100.0f };
}

void GalaxyParticle::NewParticle()
{
    EmitterParam laserfireParam;
    Transform ParticleTransform;

    ParticleTransform.scale = { 1.0f, 1.0f, 1.0 };
    ParticleTransform.rotate = { 0.0f, 0.0f, 0.0f };

    auto randomFloat = [&](float min, float max) {
        std::uniform_real_distribution<float> dist(min, max);
        return dist(randomEngine_);
    };

    laserfireParam.SetStartColor({ startColor_ });
    laserfireParam.SetEndColor({ endColor_ });
    laserfireParam.SetScale({ 1.0f, 1.0f, 1.0f });
    laserfireParam.SetEndScale({ 0.1f, 0.1f, 0.1f });

    laserfireParam.SetVelocity({ 0.0f, 0.0f, 0.0f }); // 残像なのでその場に固定

    for (int i = 0; i < 10; i++) {
        laserfireParam.SetLifeTime(randomFloat(1.0f, 3.0f));
        ParticleTransform.translate.x = randomFloat(randomPos_.min.x, randomPos_.max.x);
        ParticleTransform.translate.y = randomFloat(randomPos_.min.y, randomPos_.max.y);
        ParticleTransform.translate.z = randomFloat(randomPos_.min.z, randomPos_.max.z);

        CPUParticleManager::GetInstance()->Emit("firstClassStar", ParticleTransform, 1, laserfireParam);
    }
}
