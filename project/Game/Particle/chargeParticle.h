#pragma once
#include "../../Engine/base/Math.h"
#include <random>
#include <vector>

class chargeParticle {
public:
    // 初期化
    void Initialize();

    // 生成
    void NewParticle(const Transform& emitterTransform);

    // 毎フレーム更新
    void Update();

    // 描画
    void Draw();

public:
    void SetStartColor(const Vector4& color) { StartColor = color; }
    void SetEndColor(const Vector4& color) { EndColor = color; }

private:
    // ステータス設定。
    Vector4 StartColor;
    Vector4 EndColor;

    std::mt19937 randomEngine;
};
