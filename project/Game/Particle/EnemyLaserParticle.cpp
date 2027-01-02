#include "EnemyLaserParticle.h"

#include "../../Engine/3d/GPUParticleManager.h"
#include "../../Engine/base/Math.h"
#include <cmath>
#include <numbers>

using namespace MyEngine;

void EnemyLaserParticle::Initialize()
{
    auto* gpuParticle = GPUParticleManager::GetInstance();

    // 1. 中心部（白）の円柱グループ作成
    gpuParticle->CreateParticleGroup(
        "enemyLaserCore",
        "resources/powerUnitLaser.png",
        ParticleMeshType::kCylinder,
        BlendMode::kBlendModeAdd,
        coreColor_,
        false);

    // 2. 外側（赤）の円柱グループ作成
    gpuParticle->CreateParticleGroup(
        "enemyLaserOuter",
        "resources/powerUnitLaser.png",
        ParticleMeshType::kCylinder,
        BlendMode::kBlendModeAdd,
        outerColor_, false);

    // コア用エミッター追加（重力・加速度・空気抵抗は0）
    coreEmitterIndex_ = gpuParticle->AddEmitter(
        "enemyLaserCore",
        { 0.0f, 0.0f, 0.0f },
        0.0f, // 発生半径
        1, // 1回の射出数
        0.016f, // 射出間隔
        0.1f, // 寿命
        { 0.0f, 0.0f, 0.0f },
        { 0.0f, 0.0f, 0.0f },
        0.0f);
    gpuParticle->SetEmitterAutoEmit(coreEmitterIndex_, false);
    gpuParticle->SetEmitterSpeedRange(coreEmitterIndex_, 0.0f, 0.0f, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f });

    // 外側用エミッター追加
    outerEmitterIndex_ = gpuParticle->AddEmitter(
        "enemyLaserOuter",
        { 0.0f, 0.0f, 0.0f },
        0.0f,
        1,
        0.016f,
        0.1f,
        { 0.0f, 0.0f, 0.0f },
        { 0.0f, 0.0f, 0.0f },
        0.0f);
    gpuParticle->SetEmitterAutoEmit(outerEmitterIndex_, false);
    gpuParticle->SetEmitterSpeedRange(outerEmitterIndex_, 0.0f, 0.0f, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f });
}

void EnemyLaserParticle::NewParticle(
    const Vector3& emitterTransformA,
    const Vector3& emitterTransformB,
    const Transform& bulletTransform) const
{
    Vector3 dir = {
        emitterTransformB.x - emitterTransformA.x,
        emitterTransformB.y - emitterTransformA.y,
        emitterTransformB.z - emitterTransformA.z,
    };
    float length = std::sqrt(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
    if (length == 0.0f) {
        return;
    }

    dir.x /= length;
    dir.y /= length;
    dir.z /= length;

    (void)bulletTransform;

    // CylinderMesh(device, 32, 1.0f, 1.0f, 3.0f) は底面 y=0、上面 y=3.0f のため 3.0f で割る
    const float cylinderBaseHeight = 3.0f;
    const float scaleLength = length / cylinderBaseHeight;

    // Y軸(+Y)基準の円柱を dir 方向へ向ける回転角
    float rotateY = std::atan2(dir.x, dir.z);
    float horizontalLen = std::sqrt(dir.x * dir.x + dir.z * dir.z);
    float rotateX = std::atan2(horizontalLen, dir.y);
    Vector3 rot = { rotateX, rotateY, 0.0f };

    auto* gpuParticle = GPUParticleManager::GetInstance();

    // --- 中心部（白）: 細めの円柱 ---
    const float coreRadius = 0.15f;
    Vector3 coreScale = { coreRadius, scaleLength, coreRadius };

    gpuParticle->SetEmitterPosition(coreEmitterIndex_, emitterTransformA);
    gpuParticle->SetEmitterScaleRange(coreEmitterIndex_, coreScale, coreScale, coreScale, coreScale);
    if (auto* coreData = gpuParticle->GetEmitterData(coreEmitterIndex_)) {
        coreData->minStartRotation = rot;
        coreData->maxStartRotation = rot;
        coreData->minEndRotation = rot;
        coreData->maxEndRotation = rot;
        coreData->minStartColor = coreColor_;
        coreData->maxStartColor = coreColor_;
        coreData->minEndColor = { coreColor_.x, coreColor_.y, coreColor_.z, 0.0f };
        coreData->maxEndColor = { coreColor_.x, coreColor_.y, coreColor_.z, 0.0f };
    }
    gpuParticle->TriggerOneShot(coreEmitterIndex_, 1);

    // --- 外側（赤）: 太めの円柱 ---
    const float outerRadius = 0.45f;
    Vector3 outerScale = { outerRadius, scaleLength, outerRadius };

    gpuParticle->SetEmitterPosition(outerEmitterIndex_, emitterTransformA);
    gpuParticle->SetEmitterScaleRange(outerEmitterIndex_, outerScale, outerScale, outerScale, outerScale);
    if (auto* outerData = gpuParticle->GetEmitterData(outerEmitterIndex_)) {
        outerData->minStartRotation = rot;
        outerData->maxStartRotation = rot;
        outerData->minEndRotation = rot;
        outerData->maxEndRotation = rot;
        outerData->minStartColor = outerColor_;
        outerData->maxStartColor = outerColor_;
        outerData->minEndColor = { outerColor_.x, outerColor_.y, outerColor_.z, 0.0f };
        outerData->maxEndColor = { outerColor_.x, outerColor_.y, outerColor_.z, 0.0f };
    }
    gpuParticle->TriggerOneShot(outerEmitterIndex_, 1);
}

void EnemyLaserParticle::Update()
{
}

void EnemyLaserParticle::Draw()
{
    // GPUParticleManager::Draw() で全体描画されるため空
}