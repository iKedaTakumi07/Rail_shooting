#pragma once
#include "../../base/Math.h"
#include "CPUParticleManager.h"
#include <string>
namespace MyEngine {
/**
 * @brief 指定したパーティクルグループへ定期的にパーティクルを発生させるエミッタクラス
 *
 * 発生位置・発生頻度・1回あたりの発生数・ループ再生の有無およびパラメータを保持し、
 * CPUParticleManagerを介してパーティクルを放出する。
 */
class ParticleEmitter {
public:
    // コンストラクタ
    ParticleEmitter(
        const std::string& groupName,
        const Transform& transform,
        float emitRate, // 1秒あたり何回 Emit するか
        uint32_t emitCount, // 1回の Emit で何個出すか
        bool isLoop // 繰り返しEimtするかどうか
    );

    // 更新
    void Update();

    void Emit();

    // Setter
    void SetTransform(const Transform& transform) { transform_ = transform; }
    void SetParam(const EmitterParam& param) { param_ = param; }

private:
    std::string groupName_; // ParticleGroup 名
    Transform transform_; // エミッタの位置

    float emitRate_ = 0.0f; // 発生頻度（回/秒）
    uint32_t emitCount_ = 0; // 1回の発生数
    bool isLoop_ = true; // 繰り返しEimtするかどうか
    float elapsedTime_ = 0.0f; // 経過時間

    bool hasEmitted_ = false;

    EmitterParam param_;
};
}