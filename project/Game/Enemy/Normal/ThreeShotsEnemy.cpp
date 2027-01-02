#include "ThreeShotsEnemy.h"
#include "../../../Engine/3d/Camera.h"
#include "../../../Engine/3d/CameraManager.h"
#include "../../../Engine/3d/Model.h"
#include "../../../Engine/3d/ModelManager.h"
#include "../../../Engine/base/TextureManager.h"
#include "../../../Engine/scene/SceneManager.h"

#include "../Bullet/EnemyHomingBullet.h"
#include "../Bullet/TargetBullet.h"

using namespace MyEngine;
void ThreeShotsEnemy::Initialize(const Vector3& pos)
{
    ModelManager::GetInstance()->LoadModel("baseEnemy/TestEnemy.obj");

    object3d_ = std::make_unique<Object3d>();
    object3d_->Initialize();

    isAvile_ = true;
    isDead_ = false;

    model_ = std::make_unique<Model>();
    model_->Initialize("resources/baseEnemy", "TestEnemy.obj");
    // model->SetEvnTexturefilePath(skydox->GetTextureFilePath()); // 反射が必要なら
    object3d_->SetModel(model_.get());

    transform_.translate = pos;
    transform_.scale = { 1.0f, 1.0f, 1.0f };
    transform_.rotate = { 0.0f, 0.0f, 0.0f };

    ResetPrevPosition(transform_.translate);
}

void ThreeShotsEnemy::Update()
{
    float deltaTime = SceneManager::GetInstance()->GetDeltaTime();
    camera_ = CameraManager::GetInstance()->GetActiveCamera();
    UpdatePrevPosition(transform_.translate);

    if (transform_.translate.z - ranAwayOffset_ <= camera_->GetTranslate().z) {
        isRanAway_ = true;
    }

    BulletUpdate();
    if (isRanAway_) {
        WithdrawalUpdate();
        return;
    }

    // ウェイポイント移動
    UpdateWaypointMove(deltaTime);

    if (player_) {
        transform_.rotate = CalcLookAtRotate(transform_.translate, player_->GetTranslate(), true);
    }

    object3d_->SetTranslate(transform_.translate);
    object3d_->SetRotate(transform_.rotate);
    object3d_->Update();
}

void ThreeShotsEnemy::UpdatePause()
{
    UpdatePauseBullet();
}

void ThreeShotsEnemy::Draw()
{
    object3d_->Draw();

    DrawBullets();
}

AllAABB ThreeShotsEnemy::GetAllAABB() const
{
    AABB aabb;
    aabb.min = { transform_.translate.x - size_, transform_.translate.y - size_, transform_.translate.z - size_ };
    aabb.max = { transform_.translate.x + size_, transform_.translate.y + size_, transform_.translate.z + size_ };

    AllAABB compound;
    compound.wholeBox = aabb;
    compound.dividBoxes.push_back(aabb); // 単一コライダーでも配列に1つ入れることで共通化
    return compound;
}

AllOBB ThreeShotsEnemy::GetAllOBB() const
{
    OBB obb;
    obb.center = transform_.translate;

    Matrix4x4 rotX = MakeRotateXMatrix(transform_.rotate.x);
    Matrix4x4 rotY = MakeRotateYMatrix(transform_.rotate.y);
    Matrix4x4 rotZ = MakeRotateZMatrix(transform_.rotate.z);
    Matrix4x4 rotYX = Multiply(rotY, rotX);
    Matrix4x4 rotMat = Multiply(rotYX, rotZ);

    obb.orientations[0] = Normalize({ rotMat.m[0][0], rotMat.m[0][1], rotMat.m[0][2] });
    obb.orientations[1] = Normalize({ rotMat.m[1][0], rotMat.m[1][1], rotMat.m[1][2] });
    obb.orientations[2] = Normalize({ rotMat.m[2][0], rotMat.m[2][1], rotMat.m[2][2] });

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

void ThreeShotsEnemy::OnCollision(Collider* other)
{
    // 当たったもの次第で分岐
    if (other->GetCollisionGroup() == CollisionGroup::kPlayerBullet) {
        // p弾型で変数を入れヒット済みかをチェックする
        auto* bullet = static_cast<PlayerBullet*>(other);
        if (bullet->HasHit(this)) {
            return;
        }

        // ダメージ処理
        health_ -= other->GetDamage();

        if (health_ <= 0) {
            isAvile_ = false; // 死亡演出作ったならそっちに移行
            isDead_ = true; // 死亡演出トリガー用
        }
    } else if (other->GetCollisionGroup() == CollisionGroup::kPlayer) {
        // お互いダメージ処理
    }
}

void ThreeShotsEnemy::SetWaypoints(const std::vector<EnemyWaypoint>& waypoints)
{
    waypoints_.clear();
    EnemyWaypoint start;
    start.pos = transform_.translate;
    start.moveDuration = 0.0f;
    start.stayDuration = 0.0f;
    waypoints_.push_back(start);

    for (const auto& wp : waypoints) {
        waypoints_.push_back(wp);
    }

    currentSegment_ = 0;
    moveTimer_ = 0.0f;
    stayTimer_ = 0.0f;
    isStaying_ = false;
}

void ThreeShotsEnemy::BulletUpdate()
{
    float deltaTime = SceneManager::GetInstance()->GetDeltaTime();

    if (burstRemaining_ > 0) {
        burstTimer_ -= deltaTime;
        if (burstTimer_ <= 0.0f) {
            int muzzleIdx = 3 - burstRemaining_; // 0 -> 1 -> 2 の順で発射
            Vector3 pos = {
                transform_.translate.x + muzzleOffsets_[muzzleIdx].x,
                transform_.translate.y + muzzleOffsets_[muzzleIdx].y,
                transform_.translate.z + muzzleOffsets_[muzzleIdx].z
            };

            if (useBullet_ == 1) {
                std::unique_ptr<EnemyHomingBullet> newBulletEnemy = std::make_unique<EnemyHomingBullet>();
                newBulletEnemy->Initialize(pos, transform_.rotate);
                newBulletEnemy->SetTargetPosition(player_->GetTranslate());
                AddBullet(std::move(newBulletEnemy));
            } else {
                std::unique_ptr<TargetBullet> newBulletEnemy = std::make_unique<TargetBullet>();
                newBulletEnemy->Initialize(pos, transform_.rotate);
                newBulletEnemy->SetTargetPosition(player_->GetTranslate());
                AddBullet(std::move(newBulletEnemy));
            }

            burstRemaining_--;
            if (burstRemaining_ > 0) {
                burstTimer_ = kBurstInterval;
            } else {
                interval_ = kMaxInterval;
            }
        }
    } else {
        interval_ -= deltaTime;
        if (interval_ <= 0.0f) {
            burstRemaining_ = 3;
            burstTimer_ = 0.0f;
        }
    }

    if (player_) {
        UpdateBullets(deltaTime, player_->GetTranslate());
    }
}

void ThreeShotsEnemy::UpdateWaypointMove(float deltaTime)
{
    if (waypoints_.size() < 2 || currentSegment_ + 1 >= waypoints_.size()) {
        return;
    }

    if (isStaying_) {
        stayTimer_ -= deltaTime;
        if (stayTimer_ <= 0.0f) {
            isStaying_ = false;
            moveTimer_ = 0.0f;
            currentSegment_++;
        }
        return;
    }

    const EnemyWaypoint& target = waypoints_[currentSegment_ + 1];
    float duration = (target.moveDuration > 0.0001f) ? target.moveDuration : 0.0001f;

    moveTimer_ += deltaTime;
    float t = std::clamp(moveTimer_ / duration, 0.0f, 1.0f);

    const Vector3& p1 = waypoints_[currentSegment_].pos;
    const Vector3& p2 = target.pos;
    const Vector3& p0 = (currentSegment_ == 0) ? p1 : waypoints_[currentSegment_ - 1].pos;
    const Vector3& p3 = (currentSegment_ + 2 < waypoints_.size()) ? waypoints_[currentSegment_ + 2].pos : p2;

    transform_.translate = CatmullRom(p0, p1, p2, p3, t);

    if (t >= 1.0f) {
        transform_.translate = p2;
        if (target.stayDuration > 0.0f) {
            isStaying_ = true;
            stayTimer_ = target.stayDuration;
        } else {
            moveTimer_ = 0.0f;
            currentSegment_++;
        }
    }
}

void ThreeShotsEnemy::WithdrawalUpdate()
{
    float DeltaTime = SceneManager::GetInstance()->GetDeltaTime();
    // 逃げる
    const float AwaySpeedX = 15.0f;
    const float AwaySpeedY = 30.0f;

    if (transform_.translate.x <= 0.0f) {
        transform_.translate.x -= AwaySpeedX * DeltaTime;
    } else {
        transform_.translate.x += AwaySpeedX * DeltaTime;
    }
    transform_.translate.y += AwaySpeedY * DeltaTime;

    if (transform_.translate.y >= 40.0f) {
        isAvile_ = false;
    }

    object3d_->SetTranslate(transform_.translate);
    object3d_->SetRotate(transform_.rotate);
    object3d_->Update();
}
