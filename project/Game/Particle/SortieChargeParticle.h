#pragma once
#include "../../Engine/base/Math.h"
#include <random>
#include <vector>

class SortieChargeParticle {
public:
    // 初期化
    void Initialize();

    // 生成
    void NewParticle(const MyEngine::Vector3& targetPos);

public:
    void SetStartColor(const MyEngine::Vector4 color) { startColor_ = color; }
    void SetEndColor(const MyEngine::Vector4 color) { endColor_ = color; }

private:
    // ステータス設定。
    MyEngine::Vector4 startColor_ = { 1.0f, 0.7f, 0.3f, 0.8f }; // 高輝度オレンジ
    MyEngine::Vector4 endColor_ = { 1.0f, 0.7f, 0.3f, 0.0f }; // フェードアウト赤

   std::mt19937 randomEngine_;
    uint32_t maxCount_ = 5;
};
