#include "ChargeParticle.h"
#include "../../Engine/3d/CPUParticle/CPUParticleManager.h"
#include "../../Engine/base/Math.h"

using namespace MyEngine;

void ChargeParticle::Initialize()
{
    // 事前に読み込ませるため多分?
    MyEngine::CPUParticleManager::GetInstance()->CreateParticleGroup("gradationLine", "resources/gradationLine.png", ParticleMeshType::kRing, BlendMode::kBlendModeAdd);

    // ランダムエンジン初期化
    std::random_device seedGenerator;
    randomEngine_ = std::mt19937(seedGenerator());

    startColor_ = Vector4(1.0f, 1.0f, 1.0f, 1.0f);
    endColor_ = Vector4(1.0f, 1.0f, 1.0f, 0.0f);
}

void ChargeParticle::NewParticle(const MyEngine::Transform& emitterTransform)
{
    MyEngine::EmitterParam laserfireParam;

    auto randomFloat = [&](float min, float max) {
        std::uniform_real_distribution<float> dist(min, max);
        return dist(randomEngine_);
    };

    for (int i = 0; i < 3; ++i) {

        laserfireParam.SetRotate({ randomFloat(-std::numbers::pi_v<float>, std::numbers::pi_v<float>), randomFloat(-std::numbers::pi_v<float>, std::numbers::pi_v<float>), 0.0f });
        laserfireParam.minScale = { 0.5f, 0.5f, 0.5f };
        laserfireParam.maxScale = { 5.0f, 5.0f, 5.0f };
        laserfireParam.SetStartColor({ startColor_ });
        laserfireParam.SetEndColor({ endColor_ });
        laserfireParam.SetVelocity({ 0.0f, 0.0f, 0.0f }); // その場に固定
        laserfireParam.SetLifeTime(0.8f);

        MyEngine::CPUParticleManager::GetInstance()->Emit("gradationLine", emitterTransform, 1, laserfireParam);
    }
}

void ChargeParticle::Update()
{
}

void ChargeParticle::Draw()
{
    // パーティクルの全体描画実行あるため空。
}
