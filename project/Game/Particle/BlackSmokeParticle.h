#pragma once
#include "../../Engine/base/Math.h"
#include <random>
#include <vector>

class BlackSmokeParticle {
public:
    // 初期化
    void Initialize();

    // 生成
    void NewParticle(const MyEngine::Transform& emitterTransform);

public:
    void SetStartColor(const MyEngine::Vector4& color) { startColor_ = color; }
    void SetEndColor(const MyEngine::Vector4& color) { endColor_ = color; }

private:
    // ステータス設定。
    MyEngine::Vector4 startColor_;
    MyEngine::Vector4 endColor_;
    MyEngine::Vector4 fireColor_;

    MyEngine::Vector3 velocity_ = { 0.0f, 1.0f, 0.0f };

    std::mt19937 randomEngine_;
};
