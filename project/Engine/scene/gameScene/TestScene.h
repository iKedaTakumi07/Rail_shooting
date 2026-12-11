#pragma once
#include "../base/BaseScene.h"
#include <memory>

#include "../../2d/Sprite.h"
#include "../../3d/CPUParticle/ParticleEmitter.h"
#include "../../audio/Sound.h"
class Player;

class LaserParticle;
class HitParticle;

namespace MyEngine {
class Model;
class Object3d;
class Skybox;
class skydome;
class TestScene : public BaseScene {
public:
    TestScene();
    ~TestScene();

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
    // 3dモデル
    std::unique_ptr<Model> model_;
    std::unique_ptr<Object3d> object3d_;

    std::unique_ptr<Model> model2_;
    std::unique_ptr<Object3d> object3d2_;

    std::unique_ptr<Skeleton> skeleton2_;

    std::unique_ptr<Skybox> skydox_;

    std::unique_ptr<ParticleEmitter> particleEmitter2_;

    std::unique_ptr<ParticleEmitter> particleEmitter4_;

    std::unique_ptr<LaserParticle> laserTest_;
    std::unique_ptr<HitParticle> hitParticle_;
    float testTimer_ = 0.0f;

    size_t testGpuEmitterHandle_ = 0;

    Vector3 gravity_ = { 0.0f, -9.8f, 0.0f };
    Vector3 acceleration_ = { 0.0f, 2.0f, 0.0f };
    float airResistance_ = 0.1f;
    float emitTimer_ = 2.0f;
    bool autoEmit_ = true;
    int emitCount_ = 32;

    Vector3 testEmitterPos_ = { 0.0f, 1.0f, 0.0f };
    Vector4 testStartColor_ = { 1.0f, 0.0f, 0.0f, 1.0f };
    Vector4 testEndColor_ = { 1.0f, 0.0f, 0.0f, 0.0f };
    Vector3 testMinScale_ = { 0.2f, 0.2f, 0.2f };
    Vector3 testMaxScale_ = { 0.8f, 0.8f, 0.8f };
};
}