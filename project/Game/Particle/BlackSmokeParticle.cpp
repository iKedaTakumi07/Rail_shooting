#include "BlackSmokeParticle.h"
#include "../../Engine/3d/CPUParticle/CPUParticleManager.h"

void BlackSmokeParticle::Initialize()
{
    // 事前に読み込ませるため多分?
    MyEngine::CPUParticleManager::GetInstance()->CreateParticleGroup("blackSmoke", "resources/particle/blackSmoke.png", MyEngine::ParticleMeshType::kPlane);
    MyEngine::CPUParticleManager::GetInstance()->CreateParticleGroup("fireCircle", "resources/circle.png", MyEngine::ParticleMeshType::kPlane, MyEngine::BlendMode::kBlendModeAdd);

    startColor_ = MyEngine::Vector4(0.1f, 0.1f, 0.1f, 0.8f);
    endColor_ = MyEngine::Vector4(0.0f, 0.0f, 0.0f, 0.0f);
    fireColor_ = MyEngine::Vector4(1.0f, 0.2f, 0.0f, 1.0f);

    std::random_device seedGenerator;
    randomEngine_ = std::mt19937(seedGenerator());
}

void BlackSmokeParticle::NewParticle(const MyEngine::Transform& emitterTransform)
{
    MyEngine::EmitterParam laserfireParam;

    auto randomFloat = [&](float min, float max) {
        std::uniform_real_distribution<float> dist(min, max);
        return dist(randomEngine_);
    };

    MyEngine::Vector3 smokeVelocity = {
        randomFloat(-0.5f, 0.5f),
        1.0f,
        randomFloat(-0.5f, 0.5f)
    };
    float lifeTimer = randomFloat(2.0f, 5.0f);

    laserfireParam.SetRotate({ 0.0f, 0.0f, 0.0f });
    laserfireParam.minScale = { 0.4f, 0.4f, 0.4f };
    laserfireParam.maxScale = { 0.4f, 0.4f, 0.4f };
    laserfireParam.minEndScale = { 0.8f, 0.8f, 0.8f };
    laserfireParam.maxEndScale = { 0.8f, 0.8f, 0.8f };
    laserfireParam.SetStartColor({ startColor_ });
    laserfireParam.SetEndColor({ endColor_ });
    laserfireParam.SetVelocity(smokeVelocity); // その場に固定
    laserfireParam.SetLifeTime(lifeTimer);

    MyEngine::CPUParticleManager::GetInstance()->Emit("blackSmoke", emitterTransform, 1, laserfireParam);

    MyEngine::Vector3 fireVelocity = {
        randomFloat(-1.0f, 1.0f),
        randomFloat(1.0f, 2.5f),
        randomFloat(-1.0f, 1.0f)
    };
    MyEngine::Vector4 fireColor = fireColor_;
    fireColor.x = randomFloat(0.8f, 1.0f);

    laserfireParam.SetRotate({ 0.0f, 0.0f, 0.0f });
    laserfireParam.minScale = { 0.1f, 0.1f, 0.1f };
    laserfireParam.maxScale = { 0.1f, 0.1f, 0.1f };
    laserfireParam.minEndScale = { 0.05f, 0.05f, 0.05f };
    laserfireParam.maxEndScale = { 0.05f, 0.05f, 0.05f };
    laserfireParam.SetStartColor({ fireColor });
    laserfireParam.SetEndColor({ fireColor });
    laserfireParam.SetVelocity(fireVelocity);
    laserfireParam.SetLifeTime(1.0f);
    MyEngine::CPUParticleManager::GetInstance()->Emit("fireCircle", emitterTransform, 1, laserfireParam);
}
