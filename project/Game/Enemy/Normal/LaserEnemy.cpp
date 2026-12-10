#define NOMINMAX
#include "LaserEnemy.h"

#include <algorithm>

#include "../../../Engine/3d/CameraManager.h"
#include "../../../Engine/3d/Model.h"
#include "../../../Engine/3d/ModelManager.h"
#include "../../../Engine/scene/SceneManager.h"
#include "../../OnCollison/CollisionManager.h"
#include "../Bullet/EnemyHomingBullet.h"
#include "../Bullet/LaserBeamBullet.h"
#include "../Bullet/TargetBullet.h"

using namespace MyEngine;
void LaserEnemy::Initialize(const Vector3& pos)
{
    ModelManager::GetInstance()->LoadModel("baseEnemy/TestEnemy.obj");

    fromPointObject3d_ = std::make_unique<Object3d>();
    fromPointObject3d_->Initialize();
    toStopObject3d_ = std::make_unique<Object3d>();
    toStopObject3d_->Initialize();

    laserModel_ = std::make_unique<Model>();
    laserModel_->Initialize("resources/baseEnemy", "TestEnemy.obj");
    fromPointObject3d_->SetModel(laserModel_.get());
    toStopObject3d_->SetModel(laserModel_.get());

    fromPointTransform_.scale = { 1.0f, 1.0f, 1.0f };
    fromPointTransform_.rotate = { 0.0f, 0.0f, 0.0f };
    fromPointTransform_.translate = pos;

    toStopTransform_.scale = { 1.0f, 1.0f, 1.0f };
    toStopTransform_.rotate = { 0.0f, 0.0f, 0.0f };
    toStopTransform_.translate = pos;

    fromIsAvile_ = true; // 存在しているか
    fromIsDead_ = false; // 死んでいるか

    toIsAvile_ = true; // 存在しているか
    toIsDead_ = false; // 死んでいるか

    allIsAvile_ = true; // 両方存在しているか
    allIsDead_ = false; // 両方死んでいるか

    fromScoreClaimed_ = false;
    toScoreClaimed_ = false;
    pendingDefeatCount_ = 0;

    ResetPrevPosition(fromPointTransform_.translate);
}

void LaserEnemy::Update()
{
    camera_ = CameraManager::GetInstance()->GetActiveCamera();
    UpdatePrevPosition(fromPointTransform_.translate);

    if (fromPointTransform_.translate.z <= camera_->GetTranslate().z && toStopTransform_.translate.z <= camera_->GetTranslate().z) {
        allIsAvile_ = false;
    }

    BulletUpdate();

    fromPointObject3d_->SetTranslate(fromPointTransform_.translate);
    fromPointObject3d_->SetRotate(fromPointTransform_.rotate);
    fromPointObject3d_->Update();

    toStopObject3d_->SetTranslate(toStopTransform_.translate);
    toStopObject3d_->SetRotate(toStopTransform_.rotate);
    toStopObject3d_->Update();
}

void LaserEnemy::UpdatePause()
{
    UpdatePauseBullet();
}

void LaserEnemy::Draw()
{
    if (fromIsAvile_) {
        fromPointObject3d_->Draw();
    }
    if (toIsAvile_) {
        toStopObject3d_->Draw();
    }

    DrawBullets();
}

AllAABB LaserEnemy::GetAllAABB() const
{
    // OBBからAABBに移行する場合この敵自体を削除推奨。(又は直線のみのレーザービームにする)

    AllAABB compound;

    AABB whole;
    if (fromPointTransform_.translate.x <= toStopTransform_.translate.x) {
        whole.min.x = fromPointTransform_.translate.x;
        whole.max.x = toStopTransform_.translate.x;
    } else {
        whole.max.x = fromPointTransform_.translate.x;
        whole.min.x = toStopTransform_.translate.x;
    }
    if (fromPointTransform_.translate.y <= toStopTransform_.translate.y) {
        whole.min.y = fromPointTransform_.translate.y;
        whole.max.y = toStopTransform_.translate.y;
    } else {
        whole.max.y = fromPointTransform_.translate.y;
        whole.min.y = toStopTransform_.translate.y;
    }
    if (fromPointTransform_.translate.z <= toStopTransform_.translate.z) {
        whole.min.z = fromPointTransform_.translate.z;
        whole.max.z = toStopTransform_.translate.z;
    } else {
        whole.max.z = fromPointTransform_.translate.z;
        whole.min.z = toStopTransform_.translate.z;
    }
    compound.wholeBox = whole;
    AABB box;
    box.min.x = fromPointTransform_.translate.x - size_;
    box.min.x = fromPointTransform_.translate.x - size_;
    box.min.y = fromPointTransform_.translate.y - size_;
    box.min.y = fromPointTransform_.translate.y - size_;
    box.min.z = fromPointTransform_.translate.z - size_;
    box.min.z = fromPointTransform_.translate.z - size_;

    AABB box2;
    box2.min.x = toStopTransform_.translate.x - size_;
    box2.min.x = toStopTransform_.translate.x - size_;
    box2.min.y = toStopTransform_.translate.y - size_;
    box2.min.y = toStopTransform_.translate.y - size_;
    box2.min.z = toStopTransform_.translate.z - size_;
    box2.min.z = toStopTransform_.translate.z - size_;

    compound.dividBoxes.push_back(box);
    compound.dividBoxes.push_back(box2);

    return compound;
}

AllOBB LaserEnemy::GetAllOBB() const
{
    AllOBB compound;

    if (fromIsAvile_) {
        OBB startOBB;
        startOBB.center = fromPointTransform_.translate;
        startOBB.orientations[0] = { 1.0f, 0.0f, 0.0f };
        startOBB.orientations[1] = { 0.0f, 1.0f, 0.0f };
        startOBB.orientations[2] = { 0.0f, 0.0f, 1.0f };
        startOBB.size = { size_, size_, size_ };
        compound.dividBoxes.push_back(startOBB);
    }

    if (toIsAvile_) {
        OBB endOBB;
        endOBB.center = toStopTransform_.translate;
        endOBB.orientations[0] = { 1.0f, 0.0f, 0.0f };
        endOBB.orientations[1] = { 0.0f, 1.0f, 0.0f };
        endOBB.orientations[2] = { 0.0f, 0.0f, 1.0f };
        endOBB.size = { size_, size_, size_ };
        compound.dividBoxes.push_back(endOBB);
    }

    // 全体範囲 (wholeBox) の計算
    Vector3 center = {
        (fromPointTransform_.translate.x + toStopTransform_.translate.x) * 0.5f,
        (fromPointTransform_.translate.y + toStopTransform_.translate.y) * 0.5f,
        (fromPointTransform_.translate.z + toStopTransform_.translate.z) * 0.5f
    };

    compound.wholeBox.center = center;
    compound.wholeBox.orientations[0] = { 1.0f, 0.0f, 0.0f };
    compound.wholeBox.orientations[1] = { 0.0f, 1.0f, 0.0f };
    compound.wholeBox.orientations[2] = { 0.0f, 0.0f, 1.0f };
    compound.wholeBox.size = {
        std::abs(fromPointTransform_.translate.x - center.x) + size_,
        std::abs(fromPointTransform_.translate.y - center.y) + size_,
        std::abs(fromPointTransform_.translate.z - center.z) + size_
    };

    return compound;
}

void LaserEnemy::OnCollision(Collider* other)
{

    // 当たったもの次第で分岐
    if (other->GetCollisionGroup() == CollisionGroup::kPlayerBullet) {
        // p弾型で変数を入れヒット済みかをチェックする
        auto* bullet = static_cast<PlayerBullet*>(other);
        if (bullet->HasHit(this)) {
            return;
        }

        // ダメージ処理
        PartsDamage(other);

    } else if (other->GetCollisionGroup() == CollisionGroup::kPlayer) {
        // ダメージ処理なし
    }
}

std::vector<Vector3> LaserEnemy::GetTargetPositions()
{
    std::vector<Vector3> positions;
    if (!allIsAvile_) {
        // 万が一のエラー対策
        positions.push_back(fromPointTransform_.translate);
    }

    if (fromIsAvile_) {
        positions.push_back(fromPointTransform_.translate);
    }
    if (toIsAvile_) {
        positions.push_back(toStopTransform_.translate);
    }

    return positions;
}

int LaserEnemy::ConsumeDefeatCount()
{
    int count = pendingDefeatCount_;
    pendingDefeatCount_ = 0;
    return count;
}

void LaserEnemy::BulletUpdate()
{
    if (fromIsAvile_ && toIsAvile_) {
        // 両方生きているならレーザビーム発射
        if (IsBulletEmpty()) {
            auto laser = std::make_unique<LaserBeamBullet>();
            laser->Initialize(fromPointTransform_.translate, { 0, 0, 0 });
            laser->SetPositions(fromPointTransform_.translate, toStopTransform_.translate);
            AddBullet(std::move(laser));
        }
    } else {
        // 片方死んだらレーザビームを消してただの弾にする(1度きりの実行)
        if (!isLaserCleared_) {
            RemoveBulletsIf([](const BaseEnemyBullet* bullet) {
                return dynamic_cast<const LaserBeamBullet*>(bullet) != nullptr;
            });
            isLaserCleared_ = true;
        }

        // 既存の弾発射ロジック
        interval_ -= SceneManager::GetInstance()->GetDeltaTime();
        if (interval_ <= 0.0f) {
            Transform BulletTransform;
            if (fromIsAvile_) {
                BulletTransform = fromPointTransform_;
            } else if (toIsAvile_) {
                BulletTransform = toStopTransform_;
            } else {
                return;
            }
            std::unique_ptr<TargetBullet> newBulletEnemy = std::make_unique<TargetBullet>();
            newBulletEnemy->Initialize(BulletTransform.translate, BulletTransform.rotate);
            newBulletEnemy->SetTargetPosition(player_->GetTranslate());

            AddBullet(std::move(newBulletEnemy));
            interval_ = maxInterval_;
        }
    }

    float currentDeltaTime = SceneManager::GetInstance()->GetDeltaTime();

    // 更新、削除
    if (player_) {
        UpdateBullets(currentDeltaTime, player_->GetTranslate());
    }
}

void LaserEnemy::PartsDamage(Collider* other)
{
    int damage = other->GetDamage();
    ColliderShape otherShape = other->GetColliderShape();

    auto isHitPart = [&](const OBB& partOBB) -> bool {
        if (otherShape == ColliderShape::kSphere) {
            return CollisionManager::CheckSphereOBB(other->GetSphere(), partOBB);
        } else {
            AllOBB otherAllOBB = other->GetAllOBB();
            for (const auto& otherBox : otherAllOBB.dividBoxes) {
                if (CollisionManager::CheckOBB(partOBB, otherBox)) {
                    return true;
                }
            }
            return false;
        }
    };

    // 始点パーツの判定
    if (fromIsAvile_) {
        OBB startOBB { fromPointTransform_.translate, { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } }, { size_, size_, size_ } };
        if (isHitPart(startOBB)) {
            starthealth_ = std::max(0, starthealth_ - damage);
        }
    }

    // 終点パーツの判定
    if (toIsAvile_) {
        OBB endOBB { toStopTransform_.translate, { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } }, { size_, size_, size_ } };
        if (isHitPart(endOBB)) {
            lasthealth_ = std::max(0, lasthealth_ - damage);
        }
    }

    if (starthealth_ <= 0) {
        fromIsDead_ = true;
        fromIsAvile_ = false;
        if (!fromScoreClaimed_) {
            fromScoreClaimed_ = true;
            ++pendingDefeatCount_;
        }
    }
    if (lasthealth_ <= 0) {
        toIsDead_ = true;
        toIsAvile_ = false;
        if (!toScoreClaimed_) {
            toScoreClaimed_ = true;
            ++pendingDefeatCount_;
        }
    }
    if (toIsDead_ && fromIsDead_) {
        allIsDead_ = true;
        allIsAvile_ = false;
    }
}