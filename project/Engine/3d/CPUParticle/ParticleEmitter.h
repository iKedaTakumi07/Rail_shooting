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
    // --- コンストラクタ ---
    /// <summary>
    /// パーティクルエミッタを生成する
    /// </summary>
    /// <param name="groupName">発生先のParticleGroup名</param>
    /// <param name="transform">エミッタのトランスフォーム</param>
    /// <param name="emitRate">1秒あたりの発生回数</param>
    /// <param name="emitCount">1回の発生で放出するパーティクル数</param>
    /// <param name="isLoop">繰り返し発生させるかどうか</param>
    ParticleEmitter(
        const std::string& groupName,
        const Transform& transform,
        float emitRate,
        uint32_t emitCount,
        bool isLoop);

    // --- 更新・発生処理 ---
    /// <summary>
    /// 経過時間を進め、条件に応じてパーティクルを発生させる
    /// </summary>
    void Update();

    /// <summary>
    /// 現在の設定でパーティクルを即座に発生させる
    /// </summary>
    void Emit();

    // --- Setter ---
    /// <summary>
    /// エミッタのトランスフォームを設定する
    /// </summary>
    /// <param name="transform">新しいトランスフォーム</param>
    void SetTransform(const Transform& transform) { transform_ = transform; }

    /// <summary>
    /// パーティクル発生時のパラメータを設定する
    /// </summary>
    /// <param name="param">発生パラメータ</param>
    void SetParam(const EmitterParam& param) { param_ = param; }

private:
    // --- エミッタ識別・配置 ---
    std::string groupName_; // 発生先のParticleGroup名
    Transform transform_; // エミッタの位置・回転・スケール

    // --- 発生パラメータ・制御状態 ---
    EmitterParam param_; // 生成パーティクルのパラメータ
    float emitRate_ = 0.0f; // 発生頻度（回/秒）
    uint32_t emitCount_ = 0; // 1回の発生数
    float elapsedTime_ = 0.0f; // 経過時間
    bool isLoop_ = true; // 繰り返し発生させるかどうか
    bool hasEmitted_ = false; // 単発発生済みフラグ
};
}