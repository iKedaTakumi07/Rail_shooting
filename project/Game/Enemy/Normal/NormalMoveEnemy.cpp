#include "NormalMoveEnemy.h"

#include "../../../Engine/3d/CameraManager.h"
#include "../../../Engine/3d/Model.h"
#include "../../../Engine/3d/ModelManager.h"

#include "../../../Engine/base/TextureManager.h"
#include "../../Player/MainBody/Player.h"

#include "../../../Engine/scene/SceneManager.h"
#include "../Bullet/EnemyHomingBullet.h"
#include "../Bullet/TargetBullet.h"

using namespace MyEngine;
void NormalMoveEnemy::Initialize(const Vector3& pos)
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

    transform_.scale = { 1.0f, 1.0f, 1.0f };
    transform_.rotate = { 0.0f, 0.0f, 0.0f };
    transform_.translate = pos;

    ResetPrevPosition(transform_.translate);
}

void NormalMoveEnemy::Update()
{

    float deltaTime = SceneManager::GetInstance()->GetDeltaTime();
    camera_ = CameraManager::GetInstance()->GetActiveCamera();
    UpdatePrevPosition(transform_.translate);

    Vector3 velocity = { move_.x * deltaTime, move_.y * deltaTime, move_.z * deltaTime };

    if (transform_.translate.z - RanAwayOffset_ <= camera_->GetTranslate().z) {
        // カメラに近いので逃走を開始する
        isRanAway_ = true;
    }

    BulletUpdate();
    if (isRanAway_) {
        WithdrawalUpdate();
        return;
    }

    transform_.translate.x += velocity.x;
    transform_.translate.y += velocity.y;
    transform_.translate.z += velocity.z;

    if (transform_.translate.x + velocity.x >= basePos_.x + maxBaseMove_ || transform_.translate.x + velocity.x <= basePos_.x - maxBaseMove_) {
        move_.x = -move_.x;
    }
    if (transform_.translate.y + velocity.y >= basePos_.y + maxBaseMove_ || transform_.translate.y + velocity.y <= basePos_.y - maxBaseMove_) {
        move_.y = -move_.y;
    }
    if (transform_.translate.z + velocity.z >= basePos_.z + maxBaseMove_ || transform_.translate.z + velocity.z <= basePos_.z - maxBaseMove_) {
        move_.z = -move_.z;
    }

    object3d_->SetTranslate(transform_.translate);
    object3d_->SetRotate(transform_.rotate);
    object3d_->Update();
}

void NormalMoveEnemy::UpdatePause()
{
    UpdatePauseBullet();
}

void NormalMoveEnemy::Draw()
{
    object3d_->Draw();

    DrawBullets();
}

AllAABB NormalMoveEnemy::GetAllAABB() const
{
    AABB aabb;
    aabb.min = { transform_.translate.x - size_, transform_.translate.y - size_, transform_.translate.z - size_ };
    aabb.max = { transform_.translate.x + size_, transform_.translate.y + size_, transform_.translate.z + size_ };

    AllAABB compound;
    compound.wholeBox = aabb;
    compound.dividBoxes.push_back(aabb); // 単一コライダーでも配列に1つ入れることで共通化
    return compound;
}

AllOBB NormalMoveEnemy::GetAllOBB() const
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

void NormalMoveEnemy::OnCollision(Collider* other)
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
        health_ -= 1;

        if (health_ <= 0) {
            isAvile_ = false; // 死亡演出作ったならそっちに移行
            isDead_ = true; // 死亡演出トリガー用
        }
    }
}

void NormalMoveEnemy::BulletUpdate()
{
    interval_ -= SceneManager::GetInstance()->GetDeltaTime();

    if (interval_ <= 0.0f) {
        // 弾の生成
        if (useBullet_ == 0) {
            std::unique_ptr<TargetBullet> newBulletEnemy = std::make_unique<TargetBullet>();
            newBulletEnemy->Initialize(transform_.translate, transform_.rotate);
            newBulletEnemy->SetTargetPosition(player_->GetTranslate());

            AddBullet(std::move(newBulletEnemy));
            interval_ = kMaxInterval;
        } else if (useBullet_ == 1) {
            std::unique_ptr<EnemyHomingBullet> newBulletEnemy = std::make_unique<EnemyHomingBullet>();
            newBulletEnemy->Initialize(transform_.translate, transform_.rotate);
            newBulletEnemy->SetTargetPosition(player_->GetTranslate());

            AddBullet(std::move(newBulletEnemy));
            interval_ = kMaxInterval;
        }
    }

    float currentDeltaTime = SceneManager::GetInstance()->GetDeltaTime();
    // 更新処理,削除
    if (player_) {
        UpdateBullets(currentDeltaTime, player_->GetTranslate());
    }
}

void NormalMoveEnemy::WithdrawalUpdate()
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
