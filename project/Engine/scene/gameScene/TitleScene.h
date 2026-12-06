#pragma once
#include "../base/BaseScene.h"
#include <memory>

#include "../../2d/Sprite.h"
#include "../../3d/CPUParticle/ParticleEmitter.h"
#include "../../audio/Sound.h"
class Player;

class LaserParticle;
class HitParticle;
class TitleFloating;
class TitleUI;
class GalaxyParticle;
namespace MyEngine {
class Model;
class Object3d;
class SceneTransition;
class Sprite;
class skydome;
class Meteorite;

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
    float SceneChangeTimer = 2.0f;
    bool isChange = false;
    bool titleSceneTransition_ = false;
    float sceneTransitionTimer_ = 1.0f;
    Vector3 CameraPos = { 0.0f, 0.0f, 0.0f };

    float particleTimer_ = 0.0f;

    // 3dモデル
    std::unique_ptr<skydome> skydome_;
    std::unique_ptr<TitleUI> titleUI_;
    std::unique_ptr<SceneTransition> Transition_;
    std::unique_ptr<GalaxyParticle> galaxyParticle_;
    std::unique_ptr<TitleFloating> TitleFloating_;
    std::unique_ptr<Meteorite> meteorite_;
};
}