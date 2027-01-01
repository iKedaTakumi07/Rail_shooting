#include "TargetBullet.h"

#include "../../../Engine/3d/Camera.h"
#include "../../../Engine/3d/ModelManager.h"
#include "../../../Engine/3d/Object3d.h"
#include "../../../Engine/audio/SoundManager.h"
#include "../../../Engine/base/Math.h"
#include "../../../Engine/base/TextureManager.h"
#include "../../../Engine/io/Input.h"

#include "../../Particle/LaserParticle.h"

using namespace MyEngine;
TargetBullet::TargetBullet() = default;

TargetBullet::~TargetBullet()
{
    // 弾破棄時に自動解約
    LightManager::GetInstance()->UnregisterPointLight(&pointLight_);
}
void TargetBullet::Initialize(const Vector3& pos, const Vector3& rotation)
{
    SoundManager::GetInstance()->Play("enemyBullet", 0.1f);

    TextureManager::GetInstance()->LoadTexture("resources/test/uvChecker.png");
    TextureManager::GetInstance()->FlushUploads();
    ModelManager::GetInstance()->LoadModel("test/test.obj");

    // 座標セット
    transform_.translate = pos;
    transform_.rotate = rotation;

    laserParticle_ = std::make_unique<LaserParticle>();
    laserParticle_->Initialize();
    laserParticle_->SetAuraStartColor(Vector4(1.0f, 0.2f, 0.2f, 0.5f));
    laserParticle_->SetAuraEndColor(Vector4(1.0f, 0.2f, 0.2f, 0.0f));
    laserParticle_->SetCoreStartColor(Vector4(1.0f, 1.0f, 1.0f, 0.9f));
    laserParticle_->SetCoreEndColor(Vector4(1.0f, 1.0f, 1.0f, 0.0f));

    // 光源セット
    pointLight_.color = Vector4(1.0f, 0.2f, 0.2f, 1.0f);
    pointLight_.position = transform_.translate;
    pointLight_.intensity = 2.5f;
    pointLight_.radius = 5.0f;
    pointLight_.decay = 1.0f;
    pointLight_.active = 1;

    // LightManagerに登録
    LightManager::GetInstance()->RegisterPointLight(&pointLight_);

    ResetPrevPosition(transform_.translate);
}

void TargetBullet::Update(float deltaTime)
{
    UpdatePrevPosition(transform_.translate);
    MoveUpdate();

    deathTimer_ -= deltaTime;
    if (deathTimer_ <= 0.0f) {
        isDead_ = true;
    }
    particleTimer_ += deltaTime;

    pointLight_.position = transform_.translate;
}

void TargetBullet::UpdatePause()
{
    laserParticle_->NewParticle(transform_);
}

void TargetBullet::Draw()
{

    if (particleTimer_ >= kParticleInterval) {
        // リセット
        particleTimer_ = 0.0f;
        laserParticle_->NewParticle(transform_);
    }
}

AllAABB TargetBullet::GetAllAABB() const
{
    AABB aabb;
    aabb.min = { transform_.translate.x - size_, transform_.translate.y - size_, transform_.translate.z - size_ };
    aabb.max = { transform_.translate.x + size_, transform_.translate.y + size_, transform_.translate.z + size_ };

    AllAABB compound;
    compound.wholeBox = aabb;
    compound.dividBoxes.push_back(aabb); // 単一コライダーでも配列に1つ入れることで共通化
    return compound;
}

AllOBB TargetBullet::GetAllOBB() const
{
    OBB obb;
    obb.center = transform_.translate;

    Vector3 forward = velocity_;
    float sqLength = Dot(forward, forward);

    if (sqLength == 0.0f) {
        forward = { 0.0f, 0.0f, 1.0f };
    } else {
        forward = Normalize(forward);
    }

    Vector3 up = { 0.0f, 1.0f, 0.0f };
    if (std::abs(forward.y) == 1.0f) {
        up = { 0.0f, 0.0f, 1.0f };
    }

    Vector3 right = Normalize(Cross(up, forward));
    Vector3 localUp = Cross(forward, right);

    obb.orientations[0] = right; // ローカル X 軸
    obb.orientations[1] = localUp; // ローカル Y 軸
    obb.orientations[2] = forward; // ローカル Z 軸

    obb.size = {
        size_ * transform_.scale.x,
        size_ * transform_.scale.y,
        size_ * transform_.scale.z
    };

    AllOBB compound;
    compound.wholeBox = obb;
    compound.dividBoxes.push_back(obb);
    return compound;
}

void TargetBullet::OnCollision(Collider* other)
{
    // 当たったもの次第で分岐
    if (other->GetCollisionGroup() == CollisionGroup::kPlayerBullet) {
        // お互い抹消
        isDead_ = true;
    } else if (other->GetCollisionGroup() == CollisionGroup::kPlayer) {
        // 弾削除
        isDead_ = true;
    } else if (other->GetCollisionGroup() == CollisionGroup::kStageObject) {
        // 弾削除
        isDead_ = true;
    }
}

void TargetBullet::SetTargetPosition(const Vector3& Pos)
{
    // 狙う場所を設定
    targetPos_ = Pos;

    // ターゲットへのベクトル ＝ 目的地の座標 － 現在の座標
    Vector3 direction;
    direction.x = targetPos_.x - transform_.translate.x;
    direction.y = targetPos_.y - transform_.translate.y;
    direction.z = targetPos_.z - transform_.translate.z;

    // directionを「長さが1のベクトル（正規化ベクトル）」にする
    direction = Normalize(direction);
    if (direction.z > 0.0f) {
        direction.z = 0.0f; // 後ろの攻撃を除外
    }

    velocity_ = { 0.0f, 0.0f, 0.0f };

    // 加速度の「大きさ」を決め、それにターゲットの方向を掛け合わせる
    acceleration_ = direction * accelerationScalar_;
}

void TargetBullet::MoveUpdate()
{
    // 弾の移動
    velocity_ += acceleration_;

    float currentSpeed = sqrtf(velocity_.x * velocity_.x + velocity_.y * velocity_.y + velocity_.z * velocity_.z);

    // 弾の速さが最高速度を超えていたら、最高速度に制限する
    float totalMaxSpeed = kMaxSpeed; // 合計の限界値を出す
    if (currentSpeed >= totalMaxSpeed) {
        // 現在の進行方向（長さ1）を計算し、それに最高速度を掛ける
        Vector3 currentDir = Normalize(velocity_);
        velocity_ = currentDir * totalMaxSpeed;
    }

    transform_.translate += velocity_;

    RotateUpdate();
}

void TargetBullet::RotateUpdate()
{
    Vector3 rotate;
    rotate.y = atan2(velocity_.x, velocity_.z);
    // 横軸方向の長さを求める
    float hypotXZ = std::hypot(velocity_.x, velocity_.z);
    rotate.x = atan2(-velocity_.y, hypotXZ);
    rotate.z = 0.0f;
    transform_.rotate = rotate;
}
