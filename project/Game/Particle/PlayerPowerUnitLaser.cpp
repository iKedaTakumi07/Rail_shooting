#include "PlayerPowerUnitLaser.h"
#include "../../Engine/3d/CPUParticle/CPUParticleManager.h"
#include "../../Engine/base/Math.h"

using namespace MyEngine;
void PlayerPowerUnitLaser::Initialize()
{
    // 事前に読み込ませるため多分?
    CPUParticleManager::GetInstance()->CreateParticleGroup("PowerUintLaser", "resources/powerUnitLaser.png", ParticleMeshType::kHalfCone, BlendMode::kBlendModeAdd);
    CPUParticleManager::GetInstance()->CreateParticleGroup("PowerUintLasercircle", "resources/circle2.png", ParticleMeshType::kPlane, BlendMode::kBlendModeAdd);

    // ランダムエンジン初期化
    std::random_device seedGenerator;
    randomEngine_ = std::mt19937(seedGenerator());

    startColor_ = Vector4(1.0f, 1.0f, 1.0f, 1.0f);
    endColor_ = Vector4(1.0f, 1.0f, 1.0f, 0.0f);
}

void PlayerPowerUnitLaser::NewParticle(const Vector3& prePos, const Transform& emitterTransform, const Vector3& localPos)
{
    EmitterParam laserfireParam;

    auto randomFloat = [&](float min, float max) {
        std::uniform_real_distribution<float> dist(min, max);
        return dist(randomEngine_);
    };

    Matrix4x4 rotX = MakeRotateXMatrix(emitterTransform.rotate.x);
    Matrix4x4 rotY = MakeRotateYMatrix(emitterTransform.rotate.y);
    Matrix4x4 rotZ = MakeRotateZMatrix(emitterTransform.rotate.z);
    Matrix4x4 rotMat = Multiply(rotX, Multiply(rotY, rotZ));

    Vector3 worldAxisX = Normalize({ rotMat.m[0][0], rotMat.m[0][1], rotMat.m[0][2] });
    Vector3 worldAxisY = Normalize({ rotMat.m[1][0], rotMat.m[1][1], rotMat.m[1][2] });
    Vector3 worldAxisZ = Normalize({ rotMat.m[2][0], rotMat.m[2][1], rotMat.m[2][2] });

    Vector3 localOffset = {
        localPos.x * emitterTransform.scale.x,
        localPos.y * emitterTransform.scale.y,
        localPos.z * emitterTransform.scale.z
    };

    Vector3 worldOffset = {
        localOffset.x * worldAxisX.x + localOffset.y * worldAxisY.x + localOffset.z * worldAxisZ.x,
        localOffset.x * worldAxisX.y + localOffset.y * worldAxisY.y + localOffset.z * worldAxisZ.y,
        localOffset.x * worldAxisX.z + localOffset.y * worldAxisY.z + localOffset.z * worldAxisZ.z
    };

    Transform emitTransform = emitterTransform;
    emitTransform.translate += worldOffset;

    Vector3 moveDir = {
        emitterTransform.translate.x - prePos.x,
        emitterTransform.translate.y - prePos.y,
        emitterTransform.translate.z - prePos.z,
    };

    float rawLength = std::sqrt(moveDir.x * moveDir.x + moveDir.y * moveDir.y + moveDir.z * moveDir.z);
    Vector3 exhaustDir;

    if (rawLength > 0.001f) {
        exhaustDir = { -moveDir.x / rawLength, -moveDir.y / rawLength, -moveDir.z / rawLength };
    } else {

        exhaustDir = { -worldAxisZ.x, -worldAxisZ.y, -worldAxisZ.z };
    }

    float length = std::clamp(rawLength, 0.1f, 1.2f);

    float targetRotateY = std::atan2(exhaustDir.x, exhaustDir.z);
    float targetRotateX = std::atan2(-exhaustDir.y, std::sqrt(exhaustDir.x * exhaustDir.x + exhaustDir.z * exhaustDir.z));
    float targetRotateZ = 0.0f;

    float cosX = std::cos(targetRotateX);
    float sinX = std::sin(targetRotateX);
    float cosY = std::cos(targetRotateY);
    float sinY = std::sin(targetRotateY);

    Transform targetTransform = emitTransform;
    targetTransform.rotate = { targetRotateX, targetRotateY, targetRotateZ };

    float outerRadius = 0.24f;
    targetTransform.scale = { outerRadius, outerRadius, length };

    laserfireParam.SetRotate(targetTransform.rotate);
    laserfireParam.SetScale(targetTransform.scale);
    laserfireParam.SetEndScale({ outerRadius * 0.4f, outerRadius * 0.4f, length });

    laserfireParam.SetStartColor(Vector4(1.0f, 1.0f, 1.0f, 0.3f));
    laserfireParam.SetEndColor(Vector4(1.0f, 1.0f, 1.0f, 0.0f));
    laserfireParam.SetVelocity({ 0.0f, 0.0f, 0.0f });
    laserfireParam.SetLifeTime(0.01f);

    CPUParticleManager::GetInstance()->Emit("PowerUintLaser", targetTransform, 1, laserfireParam);

    float innerRadius = 0.12f;
    targetTransform.scale = { innerRadius, innerRadius, length };

    laserfireParam.SetRotate(targetTransform.rotate);
    laserfireParam.SetScale(targetTransform.scale);
    laserfireParam.SetEndScale({ innerRadius * 0.2f, innerRadius * 0.2f, length });
    laserfireParam.SetStartColor(Vector4(1.0f, 0.5f, 0.0f, 0.9f));
    laserfireParam.SetEndColor(Vector4(1.0f, 0.1f, 0.0f, 0.0f));
    laserfireParam.SetVelocity({ 0.0f, 0.0f, 0.0f });
    laserfireParam.SetLifeTime(0.01f);

    CPUParticleManager::GetInstance()->Emit("PowerUintLaser", targetTransform, 1, laserfireParam);

    laserfireParam.SetRotate(emitterTransform.rotate);
    laserfireParam.SetScale({ 0.03f, 0.03f, 0.03f });
    laserfireParam.SetEndScale({ 0.005f, 0.005f, 0.005f });
    laserfireParam.SetLifeTime(0.3f);
    laserfireParam.SetVelocity({ -(worldAxisX.x + randomFloat(-0.2f, 0.2f)), -(worldAxisY.y + randomFloat(-0.2f, 0.2f)), -(worldAxisZ.z + randomFloat(-0.2f, 0.2f)) });

    Vector3 circleEmitPos = emitTransform.translate;
    circleEmitPos.x += randomFloat(-0.05f, 0.05f);
    circleEmitPos.y += randomFloat(-0.05f, 0.05f);
    circleEmitPos.z += randomFloat(-0.05f, 0.05f);

    Transform circleTransform = emitterTransform;
    circleTransform.translate = circleEmitPos;

    CPUParticleManager::GetInstance()->Emit("PowerUintLasercircle", circleTransform, 5, laserfireParam);
}
