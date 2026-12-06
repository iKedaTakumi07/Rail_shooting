#pragma once
#include "../../Engine/base/Math.h"
#include <array>
#include <vector>

class EnemyLaserParticle {
public:
    // 初期化
    void Initialize();

    // 生成
    void NewParticle(const MyEngine::Vector3& emitterTransformA, const MyEngine::Vector3& emitterTransformB, const MyEngine::Transform& BulletTransform) const;

    // 毎フレーム更新
    void Update();

    // 描画
    void Draw();

public:
    void SetStartColor(const MyEngine::Vector4& color) { StartColor = color; }
    void SetEndColor(const MyEngine::Vector4& color) { EndColor = color; }

private:
    MyEngine::Vector4 StartColor = { 1.0f, 0.2f, 0.2f, 0.35f };
    MyEngine::Vector4 EndColor = { 1.0f, 0.2f, 0.2f, 0.0f };
};
