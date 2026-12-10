#pragma once
#include "../../Engine/base/Math.h"
#include <random>
#include <vector>

class ChargeParticle {
public:
    // 初期化
    void Initialize();

    // 生成
    void NewParticle(const MyEngine::Transform& emitterTransform);

    // 毎フレーム更新
    void Update();

    // 描画
    void Draw();

public:
    void SetStartColor(const MyEngine::Vector4& color) { startColor_ = color; }
    void SetEndColor(const MyEngine::Vector4& color) { endColor_ = color; }

private:
    // ステータス設定。
    MyEngine::Vector4 startColor_;
    MyEngine::Vector4 endColor_;

    std::mt19937 randomEngine_;
};
