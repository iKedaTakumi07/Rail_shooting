#pragma once
#include "../../Engine/base/Math.h"
#include <random>
#include <vector>

class PlayerPowerUnitLaser {
public:
    // 初期化
    void Initialize();

    // 生成
    void NewParticle(const MyEngine::Vector3& prePos, const MyEngine::Transform& emitterTransform, const MyEngine::Vector3& localPos);

public:
    void SetStartColor(MyEngine::Vector4 color) { startColor_ = color; }
    void SetEndColor(MyEngine::Vector4 color) { endColor_ = color; }

private:
    // ステータス設定。
    MyEngine::Vector4 startColor_;
    MyEngine::Vector4 endColor_;
    MyEngine::Vector3 endScale_ = { 1.0f, 0.1f, 0.1f };

    std::mt19937 randomEngine_;
};