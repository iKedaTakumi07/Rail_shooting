#pragma once
#include "../../Engine/base/Math.h"
#include <random>
#include <vector>

class SonicBoomParticle {
public:
    // 初期化
    void Initialize();

    // 生成
    void NewParticle(const MyEngine::Vector3& emitterTransformA, const MyEngine::Vector3& emitterTransformB) const;

public:
    void SetStartColor(const MyEngine::Vector4 color) { startColor_ = color; }
    void SetEndColor(const MyEngine::Vector4 color) { endColor_ = color; }

private:
    // ステータス設定。
    MyEngine::Vector4 startColor_;
    MyEngine::Vector4 endColor_;

    MyEngine::Vector3 endScale_ = { 10.0f, 10.0f, 10.0f };
};
