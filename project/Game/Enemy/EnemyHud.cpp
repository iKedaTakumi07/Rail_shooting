#include "EnemyHud.h"
#include "../../../Engine/2d/Sprite.h"
#include "../../../Engine/3d/Camera.h"
#include "../../../Engine/base/WinApp.h"
#include "../Enemy/base/BaseBossEnemy.h"
#include "../Enemy/base/BaseEnemy.h"
#include <algorithm>
#include <cmath>

using namespace MyEngine;

void EnemyHud::Initialize()
{
    // ボス用UIの初期化
    bossMaxHpUI_ = std::make_unique<Sprite>();
    bossMaxHpUI_->Initialize("resources/EnemyUI/bossHpTank.png");
    bossMaxHpUI_->SetPosition(Vector2(5.0f, 200.0f));

    bossHpUI_ = std::make_unique<Sprite>();
    bossHpUI_->Initialize("resources/EnemyUI/bossHpBar.png");
    bossHpUI_->SetPosition(Vector2(5.0f, 200.0f));

    bossWarning_ = std::make_unique<Sprite>();
    bossWarning_->Initialize("resources/EnemyUI/WARNING.png");
    bossWarning_->SetPosition(Vector2(0.0f, 0.0f));

    // よく使う分だけ事前確保（例: 16個）
    markerSprites_.reserve(16);
    hasActiveBoss_ = false;
    showBossWarning_ = false;
    activeMarkerCount_ = 0;
}

void EnemyHud::Update(const std::vector<std::unique_ptr<BaseEnemy>>& enemies, Camera* camera)
{
    activeMarkerCount_ = 0;
    hasActiveBoss_ = false;
    showBossWarning_ = false;

    if (!camera) {
        return;
    }

    for (const auto& enemy : enemies) {
        if (!enemy || !enemy->GetIsAvile() || enemy->GetIsDead()) {
            continue;
        }

        // 1. ボスUIの更新（BaseBossEnemy 派生なら HUD を同期）
        if (auto* boss = dynamic_cast<BaseBossEnemy*>(enemy.get())) {
            hasActiveBoss_ = true;
            float hpRate = std::clamp(boss->GetHpRate(), 0.0f, 1.0f);
            bossHpUI_->SetGaugeRateTop(hpRate);
            bossMaxHpUI_->Update();
            bossHpUI_->Update();
            bossWarning_->Update();
            showBossWarning_ = boss->IsAppearing();
        }

        // 2. ダメージ有効箇所 / 頭上に逆三角形マーカーを配置
        const auto targetPositions = enemy->GetTargetPositions();
        for (const auto& worldPos : targetPositions) {
            Vector3 markerWorldPos = { worldPos.x, worldPos.y + kMarkerOffsetY, worldPos.z };
            Vector2 screenPos { };
            if (!WorldToScreen(markerWorldPos, camera, screenPos)) {
                continue; // カメラ背面なら描画しない
            }

            Sprite* marker = AcquireMarkerSprite(activeMarkerCount_++);
            marker->SetPosition(screenPos);
            marker->Update();
        }
    }
}

void EnemyHud::Draw()
{
    // 逆三角形マーカー描画
    for (size_t i = 0; i < activeMarkerCount_; ++i) {
        if (markerSprites_[i]) {
            markerSprites_[i]->Draw();
        }
    }

    // ボス用UI描画
    if (hasActiveBoss_) {
        bossMaxHpUI_->Draw();
        bossHpUI_->Draw();
        if (showBossWarning_) {
            bossWarning_->Draw();
        }
    }
}

bool EnemyHud::WorldToScreen(const Vector3& worldPos, Camera* camera, Vector2& outScreenPos) const
{
    const Matrix4x4& vp = camera->GetViewProjectionMatrix();
    float w = worldPos.x * vp.m[0][3] + worldPos.y * vp.m[1][3] + worldPos.z * vp.m[2][3] + vp.m[3][3];
    if (w <= 0.001f) {
        return false; // カメラ背面・クリッピング面付近
    }

    float ndcX = (worldPos.x * vp.m[0][0] + worldPos.y * vp.m[1][0] + worldPos.z * vp.m[2][0] + vp.m[3][0]) / w;
    float ndcY = (worldPos.x * vp.m[0][1] + worldPos.y * vp.m[1][1] + worldPos.z * vp.m[2][1] + vp.m[3][1]) / w;

    // NDC [-1, 1] -> スクリーン座標 [0, width/height]
    outScreenPos.x = (ndcX * 0.5f + 0.5f) * static_cast<float>(WinApp::kClientWidth);
    outScreenPos.y = (-ndcY * 0.5f + 0.5f) * static_cast<float>(WinApp::kClientHeight);
    return true;
}

Sprite* EnemyHud::AcquireMarkerSprite(size_t index)
{
    if (index >= markerSprites_.size()) {
        auto sprite = std::make_unique<Sprite>();

        sprite->Initialize("resources/UI/Game/EnemyHighLighting.png");
        sprite->SetAnchorPoint(Vector2(0.5f, 1.0f)); // 先端（下端中央）を基準にする
        sprite->SetSize(Vector2(kMarkerSize, kMarkerSize));
        markerSprites_.push_back(std::move(sprite));
    }
    return markerSprites_[index].get();
}