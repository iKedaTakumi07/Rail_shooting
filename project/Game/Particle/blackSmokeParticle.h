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
    void SetStartColor(const MyEngine::Vector4& color) { StartColor = color; }
    void SetEndColor(const MyEngine::Vector4& color) { EndColor = color; }

private:
    // ステータス設定。
    MyEngine::Vector4 StartColor;
    MyEngine::Vector4 EndColor;
    MyEngine::Vector4 fireColor;

    MyEngine::Vector3 Velocity = { 0.0f, 1.0f, 0.0f };

    std::mt19937 randomEngine;
};
