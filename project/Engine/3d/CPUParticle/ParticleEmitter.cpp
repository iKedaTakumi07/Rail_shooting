#include "ParticleEmitter.h"
#include "../../scene/SceneManager.h"
#include "CPUParticleManager.h"

namespace MyEngine {
ParticleEmitter::ParticleEmitter(const std::string& groupName, const Transform& transform, float emitRate, uint32_t emitCount, bool isLoop)
    : groupName_(groupName)
    , transform_(transform)
    , emitRate_(emitRate)
    , emitCount_(emitCount)
    , elapsedTime_(0.0f)
    , isLoop_(isLoop)
    , hasEmitted_(false)
{
}

void ParticleEmitter::Update()
{
    if (isLoop_) {
        // 発生頻度が0以下の場合は発生させない
        if (emitRate_ <= 0.0f) {
            return;
        }

        // 経過時間を加算し、発生間隔を算出
        elapsedTime_ += SceneManager::GetInstance()->GetDeltaTime();
        const float emitInterval = 1.0f / emitRate_;

        // 発生可能な回数分だけEmitを実行し、余剰時間を保持
        while (elapsedTime_ >= emitInterval) {
            Emit();
            elapsedTime_ -= emitInterval;
        }
    } else {
        // 単発モード時は未発生の場合のみ1度だけEmitを実行
        if (!hasEmitted_) {
            Emit();
            hasEmitted_ = true;
        }
    }
}

void ParticleEmitter::Emit()
{
    // マネージャを介して対象グループへパーティクルを放出
    CPUParticleManager::GetInstance()->Emit(groupName_, transform_, emitCount_, param_);
}
}