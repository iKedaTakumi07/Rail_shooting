#include "LaserBeamBullet.h"
#include <cmath>

#include "../../../Engine/3d/Camera.h"
#include "../../../Engine/3d/CameraManager.h"
#include "../../../Engine/3d/ModelManager.h"
#include "../../../Engine/3d/Object3d.h"
#include "../../../Engine/audio/SoundManager.h"
#include "../../../Engine/base/Math.h"
#include "../../../Engine/base/TextureManager.h"
#include "../../../Engine/io/Input.h"

#include "../../Particle/LaserParticle.h"
#include "../../Player/MainBody/Player.h"

using namespace MyEngine;
LaserBeamBullet::LaserBeamBullet() = default;

LaserBeamBullet::~LaserBeamBullet()
{
    // 弾破棄時に自動解約
    LightManager::GetInstance()->UnregisterPointLight(&pointLight_);
}

void LaserBeamBullet::Initialize(const Vector3& pos, const Vector3& rotation)
{
    SoundManager::GetInstance()->Play("enemyLaser", 0.1f);

    TextureManager::GetInstance()->LoadTexture("resources/test/uvChecker.png");
    TextureManager::GetInstance()->FlushUploads();
    ModelManager::GetInstance()->LoadModel("test/enemytest.obj");

    // 座標セット
    transform_.translate = pos;
    transform_.rotate = rotation;
    transform_.scale = { laserRadius_, laserRadius_, 1.0f };

    enemyLaserParticle_ = std::make_unique<EnemyLaserParticle>();
    enemyLaserParticle_->Initialize();
    enemyLaserParticle_->SetStartColor(Vector4(1.0f, 0.2f, 0.2f, 1.0f));
    enemyLaserParticle_->SetEndColor(Vector4(1.0f, 0.2f, 0.2f, 0.0f));

    isDead_ = false;

    // 光源セット
    pointLight_.color = Vector4(1.0f, 0.2f, 0.2f, 1.0f);
    pointLight_.position = transform_.translate;
    pointLight_.intensity = 2.5f;
    pointLight_.radius = 5.0f;
    pointLight_.decay = 1.0f;
    pointLight_.active = 1;

    // LightManager に登録
    LightManager::GetInstance()->RegisterPointLight(&pointLight_);
}

void LaserBeamBullet::Update(float deltaTime)
{

    if (isDead_) {
        return;
    }

    if (maxLifeTime_ > 0.0f) {
        lifeTimer_ += deltaTime;
        if (lifeTimer_ >= maxLifeTime_) {
            isDead_ = true;
            return;
        }
    }

    transform_.translate = {
        (fromPos_.x + toPos_.x) * 0.5f,
        (fromPos_.y + toPos_.y) * 0.5f,
        (fromPos_.z + toPos_.z) * 0.5f
    };

    Vector3 dir = { toPos_.x - fromPos_.x, toPos_.y - fromPos_.y, toPos_.z - fromPos_.z };
    float length = std::sqrt(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);

    if (length != 0.0f) {
        dir.x /= length;
        dir.y /= length;
        dir.z /= length;

        transform_.rotate.y = std::atan2(dir.x, dir.z);
        transform_.rotate.x = std::atan2(-dir.y, std::sqrt(dir.x * dir.x + dir.z * dir.z));
    }

    enemyLaserParticle_->NewParticle(fromPos_, toPos_, transform_);

    transform_.scale = {
        laserRadius_,
        laserRadius_,
        length * 0.5f
    };

    pointLight_.position = transform_.translate;
}

void LaserBeamBullet::UpdatePause()
{
    enemyLaserParticle_->NewParticle(fromPos_, toPos_, transform_);
}

void LaserBeamBullet::Draw()
{
}

AllAABB LaserBeamBullet::GetAllAABB() const
{
    return AllAABB();
}

AllOBB LaserBeamBullet::GetAllOBB() const
{
    AllOBB allObb;
    OBB obb;

    obb.center = transform_.translate;

    Vector3 dir = { std::sin(transform_.rotate.y) * std::cos(transform_.rotate.x),
        -std::sin(transform_.rotate.x),
        std::cos(transform_.rotate.y) * std::cos(transform_.rotate.x) };

    Vector3 up = { 0.0f, 1.0f, 0.0f };
    if (std::abs(dir.y) == 1.0f) {
        up = { 1.0f, 0.0f, 0.0f };
    }

    Vector3 right = { up.y * dir.z - up.z * dir.y, up.z * dir.x - up.x * dir.z, up.x * dir.y - up.y * dir.x };
    float rLen = std::sqrt(right.x * right.x + right.y * right.y + right.z * right.z);

    if (rLen != 0.0f) {
        right.x /= rLen;
        right.y /= rLen;
        right.z /= rLen;
    }

    Vector3 trueUp = { dir.y * right.z - dir.z * right.y, dir.z * right.x - dir.x * right.z, dir.x * right.y - dir.y * right.x };

    obb.orientations[0] = right;
    obb.orientations[1] = trueUp;
    obb.orientations[2] = dir;

    float length = std::sqrtf(std::powf(toPos_.x - fromPos_.x, 2) + std::powf(toPos_.y - fromPos_.y, 2) + std::powf(toPos_.z - fromPos_.z, 2));
    obb.size = { laserRadius_, laserRadius_, length * 0.5f };

    allObb.wholeBox = obb;
    allObb.dividBoxes.push_back(obb);

    return allObb;
}

void LaserBeamBullet::OnCollision(Collider* other)
{ // 当たったもの次第で分岐
    // 抹消予定なし
    if (other->GetCollisionGroup() == CollisionGroup::kPlayerBullet) {
    } else if (other->GetCollisionGroup() == CollisionGroup::kPlayer) {
    } else if (other->GetCollisionGroup() == CollisionGroup::kStageObject) {
    }
}

void LaserBeamBullet::SetPositions(const Vector3& start, const Vector3& end)
{
    fromPos_ = start;
    toPos_ = end;
}
