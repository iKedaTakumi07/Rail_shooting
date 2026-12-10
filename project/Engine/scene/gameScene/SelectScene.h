#pragma once
#include "../../2d/Sprite.h"
#include "../base/BaseScene.h"
#include <memory>
class SceneTransition;
class Skydome;
class StageSelectUI;
class SelectUIObject;
class GalaxyParticle;

namespace MyEngine {
class SelectScene : public BaseScene {
public:
    SelectScene();
    ~SelectScene();

public:
    // 初期化
    void Initialize() override;

    // 終了
    void Finalize() override;

    // 毎フレーム更新
    void Update() override;

    // 描画
    void Draw() override;

private:
    bool selectStop_ = false;
    bool gameChange_ = false;
    float gameChangeTimer_ = 0.5f;
    const float kGameChangeTimer_ = 0.5f;

    // UI(スプライト)

    std::unique_ptr<Skydome> skydome_;
    std::unique_ptr<StageSelectUI> stageSelectUI_;
    std::unique_ptr<SelectUIObject> selectUIObject_;
    std::unique_ptr<GalaxyParticle> galaxyParticle_;

    bool isTitile_ = false; // タイトルバック
    float titleChangeTimer_ = 1.0f;
    float particleTimer_ = 0.0f;
};
}