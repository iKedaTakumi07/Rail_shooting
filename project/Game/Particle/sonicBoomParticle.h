#pragma once
#include "../../Engine/base/Math.h"
#include <random>
#include <vector>

class sonicBoomParticle {
public:
    // 初期化
    void Initialize();

    // 生成
    void NewParticle(const MyEngine::Vector3& emitterTransformA, const MyEngine::Vector3& emitterTransformB) const;

public:
    void SetStartColor(const MyEngine::Vector4 color) { StartColor = color; }
    void SetEndColor(const MyEngine::Vector4 color) { EndColor = color; }

private:
    // ステータス設定。
    MyEngine::Vector4 StartColor;
    MyEngine::Vector4 EndColor;

    MyEngine::Vector3 EndScale = { 10.0f, 10.0f, 10.0f };
};
