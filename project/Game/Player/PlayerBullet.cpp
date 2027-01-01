#include "PlayerBullet.h"

#include "../../Engine/3d/Camera.h"
#include "../../Engine/3d/ModelManager.h"
#include "../../Engine/3d/Object3d.h"
#include "../../Engine/audio/SoundManager.h"
#include "../../Engine/base/Math.h"
#include "../../Engine/base/TextureManager.h"
#include "../../Engine/io/Input.h"
#include "../Enemy/EnemyManager.h"
#include "../Enemy/base/BaseEnemy.h"
#include "../stage/StageObjectManager.h"

#include "../Particle/ChargeParticle.h"
#include "../Particle/LaserParticle.h"

using namespace MyEngine;

PlayerBullet::PlayerBullet() = default;
PlayerBullet::~PlayerBullet()
{
    LightManager::GetInstance()->UnregisterPointLight(&pointLight_);
}

void PlayerBullet::Initialize(MyEngine::Camera* camera, const MyEngine::Vector3& position, const MyEngine::Vector3& rotation)
{
    SoundManager::GetInstance()->Play("playerBullet");

    // 座標セット
    transform_.translate = position;
    transform_.rotate = rotation;
    transform_.scale = { 1.0f, 1.0f, 1.0f };

    speed_ = normalSpeed_;
    deathTimer_ = normalDeathTimer_;

    velocity_.x = std::sin(transform_.rotate.y) * std::cos(transform_.rotate.x) * speed_;
    velocity_.y = -std::sin(transform_.rotate.x) * speed_;
    velocity_.z = std::cos(transform_.rotate.y) * std::cos(transform_.rotate.x) * speed_;

    // 進行方向ベクトルからモデルの向きを計算
    transform_.rotate.y = std::atan2(velocity_.x, velocity_.z);
    float hypotXZ = std::hypot(velocity_.x, velocity_.z);
    transform_.rotate.x = std::atan2(-velocity_.y, hypotXZ);
    transform_.rotate.z = rotation.z;

    Vector3 renderRotate = transform_.rotate;
    renderRotate.x *= -1.0f;

    // トレイルエフェクト
    laserParticle_ = std::make_unique<LaserParticle>();
    laserParticle_->Initialize();
    laserParticle_->SetAuraStartColor(Vector4(0.2f, 1.0f, 0.2f, 0.35f));
    laserParticle_->SetAuraEndColor(Vector4(0.2f, 1.0f, 0.2f, 0.0f));
    laserParticle_->SetCoreStartColor(Vector4(0.8f, 1.0f, 0.8f, 0.9f));
    laserParticle_->SetCoreEndColor(Vector4(0.2f, 1.0f, 0.2f, 0.0f));

    // PointLight登録
    pointLight_.color = Vector4(0.2f, 1.0f, 0.2f, 1.0f);
    pointLight_.position = transform_.translate;
    pointLight_.intensity = 2.0f;
    pointLight_.radius = 3.0f;
    pointLight_.decay = 1.0f;
    pointLight_.active = 1;

    LightManager::GetInstance()->RegisterPointLight(&pointLight_);

    // チャージショット用のパーティクル
    chargeParticle_ = std::make_unique<ChargeParticle>();
    chargeParticle_->Initialize();

    shockWaveParticle_ = std::make_unique<ShockWaveParticle>();
    shockWaveParticle_->Initialize();

    ResetPrevPosition(transform_.translate);
}

void PlayerBullet::Update(float deltaTime)
{
    pretransform_ = transform_;
    UpdatePrevPosition(transform_.translate);

    if (isShockWave_) {
        ShockwaveUpdate(deltaTime);
        return;
    }

    // ターゲット種別ごとのホーミング更新
    if (targetId_ != 0) {
        if (isObjectTarget_) {
            ObjectMoveUpdate(deltaTime);
        } else {
            EnemyMoveUpdate(deltaTime);
        }
    }

    // 弾の移動（ホーミングが切れた後は直前の velocity_ のまま直進する）
    transform_.translate.x += velocity_.x * deltaTime;
    transform_.translate.y += velocity_.y * deltaTime;
    transform_.translate.z += velocity_.z * deltaTime;

    deathTimer_ -= deltaTime;
    if (deathTimer_ <= 0.0f) {
        isDead_ = true;
    }

    // 弾の向きを速度ベクトルに合わせる
    Vector3 rotate;
    rotate.y = std::atan2(velocity_.x, velocity_.z);
    float hypotXZ = std::hypot(velocity_.x, velocity_.z);
    rotate.x = std::atan2(-velocity_.y, hypotXZ);
    rotate.z = 0.0f;
    transform_.rotate = rotate;

    pointLight_.position = transform_.translate;

    laserParticle_->NewParticle(transform_);
    laserParticle_->NewParticle(pretransform_);
}

void PlayerBullet::UpdatePause()
{
    if (isShockWave_ || isDead_) {
        return;
    }
    if (laserParticle_) {
        laserParticle_->NewParticle(transform_);
        laserParticle_->NewParticle(pretransform_);
    }
}

void PlayerBullet::EnemyMoveUpdate(float deltaTime)
{
    if (!enemyManager_) {
        targetId_ = 0;
        return;
    }

    BaseEnemy* target = enemyManager_->GetEnemyById(targetId_);
    if (!target || !target->GetIsAvile()) {
        targetId_ = 0;
        return;
    }

    std::vector<Vector3> targetPositions = target->GetTargetPositions();
    if (targetPositions.empty()) {
        targetId_ = 0;
        return;
    }

    Vector3 targetPos = targetPositions[0];
    if (targetIndex_ >= 0 && targetIndex_ < static_cast<int>(targetPositions.size())) {
        targetPos = targetPositions[targetIndex_];
    }

    ApplyHomingToTarget(targetPos, deltaTime);
}

void PlayerBullet::ObjectMoveUpdate(float deltaTime)
{
    if (!stageObjectManager_) {
        targetId_ = 0;
        return;
    }

    auto posOpt = stageObjectManager_->GetPositionById(targetId_, "breakObject");
    if (!posOpt.has_value()) {
        targetId_ = 0;
        return;
    }

    ApplyHomingToTarget(posOpt.value(), deltaTime);
}

void PlayerBullet::Draw()
{
    if (laserParticle_) {
        laserParticle_->NewParticle(transform_);
        laserParticle_->NewParticle(pretransform_);
    }
}

void PlayerBullet::ApplyHomingToTarget(const MyEngine::Vector3& targetPos, float deltaTime)
{ // 弾がターゲットより奥（+Z側）へ進んだ場合はホーミングを切る
    if (transform_.translate.z > targetPos.z) {
        targetId_ = 0;
        return;
    }

    // ターゲットへの方向ベクトル
    Vector3 toTarget = {
        targetPos.x - transform_.translate.x,
        targetPos.y - transform_.translate.y,
        targetPos.z - transform_.translate.z
    };

    float dist = std::sqrt(toTarget.x * toTarget.x + toTarget.y * toTarget.y + toTarget.z * toTarget.z);
    if (dist > 0.0f) {
        toTarget.x /= dist;
        toTarget.y /= dist;
        toTarget.z /= dist;
    }

    // 現在の速度ベクトルを正規化
    Vector3 currentDir = velocity_;
    float currentSpeed = std::sqrt(currentDir.x * currentDir.x + currentDir.y * currentDir.y + currentDir.z * currentDir.z);
    if (currentSpeed > 0.0f) {
        currentDir.x /= currentSpeed;
        currentDir.y /= currentSpeed;
        currentDir.z /= currentSpeed;
    }

    // 進行方向に対してターゲットが真横〜後方（内積 <= 0）に入った場合も通過とみなしてホーミングを切る
    float forwardDot = currentDir.x * toTarget.x + currentDir.y * toTarget.y + currentDir.z * toTarget.z;
    if (forwardDot <= 0.0f) {
        targetId_ = 0;
        return;
    }

    // フレームレート非依存で追尾強度を上昇させる
    if (homingStrength_ < 1.0f) {
        constexpr float kHomingUpPerSec = 0.5f;
        homingStrength_ = std::min(1.0f, homingStrength_ + kHomingUpPerSec * deltaTime);
    }

    // 現在の進行方向とターゲット方向を線形補間(Lerp)して曲げる
    currentDir.x = std::lerp(currentDir.x, toTarget.x, homingStrength_);
    currentDir.y = std::lerp(currentDir.y, toTarget.y, homingStrength_);
    currentDir.z = std::lerp(currentDir.z, toTarget.z, homingStrength_);

    // 再度正規化して速度を掛け直す
    float newDirLen = std::sqrt(currentDir.x * currentDir.x + currentDir.y * currentDir.y + currentDir.z * currentDir.z);
    if (newDirLen > 0.0f) {
        velocity_.x = (currentDir.x / newDirLen) * speed_;
        velocity_.y = (currentDir.y / newDirLen) * speed_;
        velocity_.z = (currentDir.z / newDirLen) * speed_;
    }
}

AllAABB PlayerBullet::GetAllAABB() const
{
    AABB aabb;
    aabb.min = { transform_.translate.x - size_, transform_.translate.y - size_, transform_.translate.z - size_ };
    aabb.max = { transform_.translate.x + size_, transform_.translate.y + size_, transform_.translate.z + size_ };

    AllAABB compound;
    compound.wholeBox = aabb;
    compound.dividBoxes.push_back(aabb); // 単一コライダーでも配列に1つ入れることで共通化
    return compound;
}

AllOBB PlayerBullet::GetAllOBB() const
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

void PlayerBullet::OnCollision(Collider* other)
{
    // 重複ヒットチェック（衝撃波含む）
    if (!other || hitColliders_.contains(other)) {
        return;
    }

    // 当たったもの次第で分岐
    if (other->GetCollisionGroup() == CollisionGroup::kEnemy) {
        // ヒットした対象を記録
        pendingHitColliders_.insert(other);

        if (isChargeBullet_ && !isShockWave_) {
            // チャージショットなら巻き込みを発生
            pendingImpact_ = true;
        } else if (!isShockWave_) {
            // 通常はそのまま消滅
            isDead_ = true;
        }
    } else if (other->GetCollisionGroup() == CollisionGroup::kStageObject) {
        hitColliders_.insert(other); // 判定のジャマ―なのでリスト入り
        // 弾削除
        isDead_ = true;
    }
}

void PlayerBullet::PostCollisionUpdate()
{
    if (!pendingHitColliders_.empty()) {
        hitColliders_.insert(pendingHitColliders_.begin(), pendingHitColliders_.end());
        pendingHitColliders_.clear();
    }

    if (pendingImpact_) {
        pendingImpact_ = false;
        SpawnImpact();
    }
}

int32_t PlayerBullet::GetDamage() const
{
    if (isChargeBullet_) {
        return chageDameg_;
    }

    return dameg_;
}

void PlayerBullet::SpawnImpact()
{
    if (shockWaveParticle_) {
        shockWaveParticle_->Emit(transform_.translate);
    }

    isShockWave_ = true;
    velocity_ = { 0.0f, 0.0f, 0.0f };
    radius_ = 1.0f;
}

void PlayerBullet::ShockwaveUpdate(float deltaTime)
{
    shockwaveTimer_ -= deltaTime;

    // 衝撃波の半径を徐々に拡大する（広範攻撃判定）

    radius_ += kExpandSpeed * deltaTime;

    // 寿命到達で完全消滅
    if (shockwaveTimer_ <= 0.0f) {
        isShockWaveDead_ = true;
        isDead_ = true;
    }
}

void PlayerBullet::UpdateVelocity()
{
    velocity_.x = std::sin(transform_.rotate.y) * std::cos(transform_.rotate.x) * speed_;
    velocity_.y = -std::sin(transform_.rotate.x) * speed_;
    velocity_.z = std::cos(transform_.rotate.y) * std::cos(transform_.rotate.x) * speed_;
}
