#pragma once
#include "../../../Engine/base/Math.h"
#include <memory>
#include <vector>

class BaseEnemy;
class BaseBossEnemy;

namespace MyEngine {
class Sprite;
class Camera;
}

class EnemyHud {
public:
    void Initialize();
    void Update(const std::vector<std::unique_ptr<BaseEnemy>>& enemies, MyEngine::Camera* camera);
    void Draw();

private:
    // 3Dワールド座標 -> 2Dスクリーン座標変換（背面の場合は false）
    bool WorldToScreen(const MyEngine::Vector3& worldPos, MyEngine::Camera* camera, MyEngine::Vector2& outScreenPos) const;

    // プールから逆三角形スプライトを取得（不足時は自動拡張）
    MyEngine::Sprite* AcquireMarkerSprite(size_t index);

private:
    // 逆三角形マーカー（プール管理で毎フレームのnew/deleteを回避）
    std::vector<std::unique_ptr<MyEngine::Sprite>> markerSprites_;
    size_t activeMarkerCount_ = 0;

    // 頭上・弱点へのオフセット
    static constexpr float kMarkerOffsetY = 1.8f;
    static constexpr float kMarkerSize = 24.0f;

    // ボス用UI（FourEyesBoss から移管）
    std::unique_ptr<MyEngine::Sprite> bossMaxHpUI_;
    std::unique_ptr<MyEngine::Sprite> bossHpUI_;
    std::unique_ptr<MyEngine::Sprite> bossWarning_;
    bool hasActiveBoss_ = false;
    bool showBossWarning_ = false;
};