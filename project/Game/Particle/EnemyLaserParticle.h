#pragma once
#include "../../Engine/base/Math.h"
#include <array>
#include <vector>

class EnemyLaserParticle {
public:
    // 初期化（コア用・外側用の2グループとエミッターを生成）
    void Initialize();

    // 生成（位置・回転・スケールを更新して射出）
    void NewParticle(
        const MyEngine::Vector3& emitterTransformA,
        const MyEngine::Vector3& emitterTransformB,
        const MyEngine::Transform& bulletTransform) const;

    // 毎フレーム更新
    void Update();

    // 描画
    void Draw();

public:
    void SetCoreColor(const MyEngine::Vector4& color) { coreColor_ = color; }
    void SetOuterColor(const MyEngine::Vector4& color) { outerColor_ = color; }

private:
    size_t coreEmitterIndex_ = 0; // ★追加: 中心部（白）エミッター
    size_t outerEmitterIndex_ = 0; // ★追加: 外側（赤）エミッター

    MyEngine::Vector4 coreColor_ = { 1.0f, 1.0f, 1.0f, 1.0f };
    MyEngine::Vector4 outerColor_ = { 1.0f, 0.2f, 0.2f, 0.6f };
};
