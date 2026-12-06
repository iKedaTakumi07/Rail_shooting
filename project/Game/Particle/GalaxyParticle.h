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

    // 毎フレーム更新
    void Update();

    // 描画
    void Draw();

public:
    void SetStartColor(const MyEngine::Vector4 color) { StartColor = color; }
    void SetEndColor(const MyEngine::Vector4 color) { EndColor = color; }

    void SetMaxPos(const MyEngine::Vector3 pos) { randomPos.max = pos; };
    void SetMinPos(const MyEngine::Vector3 pos) { randomPos.min = pos; };

private:
    // ステータス設定。
    MyEngine::Vector4 StartColor;
    MyEngine::Vector4 EndColor;
    MyEngine::AABB randomPos;
    MyEngine::Vector3 EndScale = { 0.1f, 0.1f, 1.0f };

    std::mt19937 randomEngine;
};
