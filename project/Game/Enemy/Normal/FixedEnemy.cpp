#include "FixedEnemy.h"

#include "../../../Engine/3d/CameraManager.h"
#include "../../../Engine/3d/Model.h"
#include "../../../Engine/3d/ModelManager.h"

#include "../../../Engine/base/TextureManager.h"

#include "../../../Engine/scene/SceneManager.h"

#include "../Bullet/EnemyHomingBullet.h"
#include "../Bullet/TargetBullet.h"

using namespace MyEngine;

void FixedEnemy::Initialize(const Vector3& pos)
{
    ModelManager::GetInstance()->LoadModel("baseEnemy/FixedEnemy.obj");

    fixedEnemyObject3d_ = std::make_unique<Object3d>();
    fixedEnemyObject3d_->Initialize();

    isAvile_ = true;
    isDead_ = false;

    fixedEnemyModel_ = std::make_unique<Model>();
    fixedEnemyModel_->Initialize("resources/baseEnemy", "FixedEnemy.obj");
    fixedEnemyObject3d_->SetModel(fixedEnemyModel_.get());

    transform_.scale = { 1.0f, 1.0f, 1.0f };
    transform_.rotate = { 0.0f, 0.0f, 0.0f };
    transform_.translate = pos;
    ResetPrevPosition(transform_.translate);
}

void FixedEnemy::Update()
{
    camera_ = CameraManager::GetInstance()->GetActiveCamera();
    UpdatePrevPosition(transform_.translate);
    if (transform_.translate.z <= camera_->GetTranslate().z) {
        // カメラの真後ろにいるので消去
        isAvile_ = false;
    }

    BulletUpdate();

    fixedEnemyObject3d_->SetTranslate(transform_.translate);
    fixedEnemyObject3d_->SetRotate(transform_.rotate);
    fixedEnemyObject3d_->Update();
}

void FixedEnemy::UpdatePause()
{
    UpdatePauseBullet();
}

void FixedEnemy::Draw()
{
    fixedEnemyObject3d_->Draw();

    DrawBullets();
}

AllAABB FixedEnemy::GetAllAABB() const
{
    AABB aabb;
    aabb.min = { transform_.translate.x - size_, transform_.translate.y - size_, transform_.translate.z - size_ };
    aabb.max = { transform_.translate.x + size_, transform_.translate.y + size_, transform_.translate.z + size_ };

    AllAABB compound;
    compound.wholeBox = aabb;
    compound.dividBoxes.push_back(aabb); // 単一コライダーでも配列に1つ入れることで共通化
    return compound;
}

AllOBB FixedEnemy::GetAllOBB() const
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

void FixedEnemy::OnCollision(Collider* other)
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

void FixedEnemy::BulletUpdate()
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

    // 更新処理
    if (player_) {
        UpdateBullets(currentDeltaTime, player_->GetTranslate());
    }
}

void FixedEnemy::WithdrawalUpdate()
{
}
