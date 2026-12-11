#pragma once
#include "../../base/Math.h"
#include "../base/BaseScene.h"
#include <memory>

class Player;
class LaserParticle;
class HitParticle;
class TitleFloating;
class TitleUI;
class GalaxyParticle;
class Meteorite;
class Skydome;
class SceneTransition;

namespace MyEngine {
class Model;
class Object3d;
class Sprite;
class TitleScene : public BaseScene {
public:
    TitleScene();
    ~TitleScene();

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
    float sceneChangeTimer_ = 2.0f;
    bool isChange_ = false;
    bool titleSceneTransition_ = false;
    float sceneTransitionTimer_ = 1.0f;
    MyEngine::Vector3 cameraPos_ = { 0.0f, 0.0f, 0.0f };

    float particleTimer_ = 0.0f;

    // 3dモデル
    std::unique_ptr<Skydome> skydome_;
    std::unique_ptr<TitleUI> titleUI_;
    std::unique_ptr<SceneTransition> transition_;
    std::unique_ptr<GalaxyParticle> galaxyParticle_;
    std::unique_ptr<TitleFloating> titleFloating_;
    std::unique_ptr<Meteorite> meteorite_;
};
}