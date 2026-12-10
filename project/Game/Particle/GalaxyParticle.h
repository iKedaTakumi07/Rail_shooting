#pragma once
#include "../../Engine/base/Math.h"
#include <random>
#include <vector>

class GalaxyParticle {
public:
    // 初期化
    void Initialize();

    // 生成
    void NewParticle();

public:
    void SetStartColor(const MyEngine::Vector4 color) { startColor_ = color; }
    void SetEndColor(const MyEngine::Vector4 color) { endColor_ = color; }

    void SetMaxPos(const MyEngine::Vector3 pos) { randomPos_.max = pos; };
    void SetMinPos(const MyEngine::Vector3 pos) { randomPos_.min = pos; };

private:
    // ステータス設定。
    MyEngine::Vector4 startColor_;
    MyEngine::Vector4 endColor_;
    MyEngine::AABB randomPos_;
    MyEngine::Vector3 endScale_ = { 0.1f, 0.1f, 1.0f };

    std::mt19937 randomEngine_;
};
