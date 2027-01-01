#define NOMINMAX

#include "ArmBoss.h"
#include "../../../Engine/2d/Sprite.h"
#include "../../../Engine/3d/CameraManager.h"
#include "../../../Engine/3d/Model.h"
#include "../../../Engine/3d/ModelManager.h"
#include "../../../Engine/3d/Object3d.h"
#include "../../../Engine/audio/SoundManager.h"
#include "../../../Engine/base/TextureManager.h"
#include "../../../Engine/io/Input.h"
#include "../../../Engine/scene/SceneManager.h"
#include "../../Collision/CollisionManager.h"
#include "../../Player/MainBody/Player.h"
#include "../Bullet/EnemyHomingBullet.h"
#include "../Bullet/LaserBeamBullet.h"
#include "../Bullet/TargetBullet.h"
#include <algorithm>
#include <memory>

ArmBoss::ArmBoss() = default;
ArmBoss::~ArmBoss() = default;

using namespace MyEngine;

void ArmBoss::Initialize(const MyEngine::Vector3& pos)
{ // スポーン位置を中心座標としてセット
    centerPos_ = pos;
    deadPos_ = pos;

    std::random_device seedGenerator;
    randomEngine_ = std::mt19937(seedGenerator());

    ModelManager::GetInstance()->LoadModel("baseEnemy/ArmBossMain.obj");
    ModelManager::GetInstance()->LoadModel("baseEnemy/ArmBossArm.obj");

    mainBodyModel_ = std::make_unique<Model>();
    mainBodyModel_->Initialize("resources/baseEnemy", "ArmBossMain.obj");

    armModel_ = std::make_unique<Model>();
    armModel_->Initialize("resources/baseEnemy", "ArmBossArm.obj");

    // 破壊モデルorエフェクトのため使わないカモ目
    /*armBrokenModel_ = std::make_unique<Model>();
    armBrokenModel_->Initialize("resources/baseEnemy", "bossEnemyGun.obj");
    armBrokenModel_->SetTextureFilePath("resources/baseEnemy/bossEnemyBrokenGun.png");*/

    // 本体
    mainBodyObject_ = std::make_unique<Object3d>();
    mainBodyObject_->Initialize();
    mainBodyObject_->SetModel(mainBodyModel_.get());

    // 腕
    for (auto& gunObj : armObjects_) {
        gunObj = std::make_unique<Object3d>();
        gunObj->Initialize();
        gunObj->SetModel(armModel_.get());
    }

    isAvile_ = true;
    isDead_ = false;
    isCoreExposed_ = false;
    coreHp_ = 1;
    currentState_.reset();

    transform_.scale = { 1.0f, 1.0f, 1.0f };
    transform_.rotate = { 0.0f, 0.0f, 0.0f };
    transform_.translate = centerPos_;

    int partHp = static_cast<int>(maxHp_ / parts_.size());

    parts_[kPartRightArm] = { { -6.0f, 0.0f, -3.0f }, { }, { 1.5f, 1.5f, 2.25f }, partHp, false, false };
    parts_[kPartLeftArm] = { { 6.0f, 0.0f, -3.0f }, { }, { 1.5f, 1.5f, 2.25f }, partHp, false, false };
    parts_[kPartHead] = { kBulletOffset, { }, kCoreHalfSize, partHp, false, false };

    ResetPrevPosition(transform_.translate);

    // パーティクルエフェクト
    blackSmokeParticle_ = std::make_unique<BlackSmokeParticle>();
    blackSmokeParticle_->Initialize();
}

void ArmBoss::Update()
{

    float deltaTime = SceneManager::GetInstance()->GetDeltaTime();
    camera_ = CameraManager::GetInstance()->GetActiveCamera();
    UpdatePrevPosition(transform_.translate);

    if (isAppearing_) {
        UpdateAppearance(deltaTime);
        return;
    }
    if (isDeathProdiction_) {
        UpdateDeathProduction(deltaTime);
        return;
    }

    if (showWarning_) {
        warningBlinkTimer_ += deltaTime;
    }

    if (currentState_) {
        if (currentState_->ShouldMoveBody()) {
            MoveUpdate(deltaTime);
        }
        currentState_->Update(*this, deltaTime);
        UpdateBurstFire(deltaTime);
        if (player_) {
            UpdateBullets(deltaTime, player_->GetTranslate());
        }
        mainBodyObject_->Update();
        UpdateArmObjects();
        return;
    }

    MoveUpdate(deltaTime);
    UpdateBurstFire(deltaTime);
    UpdateActionLottery(deltaTime);

    if (player_) {
        UpdateBullets(deltaTime, player_->GetTranslate());
    }

    mainBodyObject_->Update();
    UpdateArmObjects();
}

void ArmBoss::UpdatePause()
{
    UpdatePauseBullet();
}

void ArmBoss::Draw()
{
    mainBodyObject_->Draw();
    for (auto& armObj : armObjects_) {

        if (armObj) {
            armObj->Draw();
        }
    }
    DrawBullets();
}

void ArmBoss::SpriteDraw()
{
    // 後でhudに移籍
    if (showWarning_ && warningSprite_) {
        // 0.1秒周期で点滅表示
        if (static_cast<int>(warningBlinkTimer_ * 10.0f) % 2 == 0) {
            warningSprite_->Draw();
        }
    }
}

void ArmBoss::SetHp(uint32_t num)
{
    currentHp_ = num;
    maxHp_ = currentHp_;
    int partHp = static_cast<int>(currentHp_ / parts_.size());
    for (auto& part : parts_) {
        part.hp = partHp;
        part.isBroken = false;
    }
}

MyEngine::AllAABB ArmBoss::GetAllAABB() const
{
    AllAABB compound;

    AABB whole;
    whole.min = { transform_.translate.x - 8.0f, transform_.translate.y - 4.0f, transform_.translate.z - 4.0f };
    whole.max = { transform_.translate.x + 8.0f, transform_.translate.y + 4.0f, transform_.translate.z + 3.0f };
    compound.wholeBox = whole;

    if (isCoreExposed_) {
        Vector3 corePos = GetHeadBulletWorldPos();
        AABB coreBox;
        coreBox.min = { corePos.x - kCoreHalfSize.x, corePos.y - kCoreHalfSize.y, corePos.z - kCoreHalfSize.z };
        coreBox.max = { corePos.x + kCoreHalfSize.x, corePos.y + kCoreHalfSize.y, corePos.z + kCoreHalfSize.z };
        compound.dividBoxes.push_back(coreBox);
        return compound;
    }

    // 各パーツ
    for (const auto& part : parts_) {
        if (part.hp > 0) {
            AABB box;
            Vector3 half = {
                part.halfSize.x * part.transform.scale.x,
                part.halfSize.y * part.transform.scale.y,
                part.halfSize.z * part.transform.scale.z
            };
            box.min = { part.transform.translate.x - half.x, part.transform.translate.y - half.y, part.transform.translate.z - half.z };
            box.max = { part.transform.translate.x + half.x, part.transform.translate.y + half.y, part.transform.translate.z + half.z };
            compound.dividBoxes.push_back(box);
        }
    }

    return compound;
}

MyEngine::AllOBB ArmBoss::GetAllOBB() const
{
    AllOBB compound;

    Matrix4x4 rotMat = Multiply(MakeRotateXMatrix(transform_.rotate.x),
        Multiply(MakeRotateYMatrix(transform_.rotate.y), MakeRotateZMatrix(transform_.rotate.z)));

    Vector3 orientations[3] = {
        Normalize({ rotMat.m[0][0], rotMat.m[0][1], rotMat.m[0][2] }),
        Normalize({ rotMat.m[1][0], rotMat.m[1][1], rotMat.m[1][2] }),
        Normalize({ rotMat.m[2][0], rotMat.m[2][1], rotMat.m[2][2] })
    };

    if (isCoreExposed_) {
        OBB coreOBB;
        coreOBB.center = GetHeadBulletWorldPos();
        coreOBB.orientations[0] = orientations[0];
        coreOBB.orientations[1] = orientations[1];
        coreOBB.orientations[2] = orientations[2];
        coreOBB.size = kCoreHalfSize;
        compound.wholeBox = coreOBB;
        compound.dividBoxes.push_back(coreOBB);
        return compound;
    }

    compound.wholeBox.center = transform_.translate;
    compound.wholeBox.orientations[0] = orientations[0];
    compound.wholeBox.orientations[1] = orientations[1];
    compound.wholeBox.orientations[2] = orientations[2];
    compound.wholeBox.size = { 8.0f, 4.0f, 4.0f };

    // 各パーツ
    for (const auto& part : parts_) {
        if (part.hp > 0 && !part.isBroken) {
            OBB box;
            box.center = part.transform.translate;
            box.orientations[0] = orientations[0];
            box.orientations[1] = orientations[1];
            box.orientations[2] = orientations[2];
            box.size = {
                part.halfSize.x * part.transform.scale.x,
                part.halfSize.y * part.transform.scale.y,
                part.halfSize.z * part.transform.scale.z
            };
            compound.dividBoxes.push_back(box);
        }
    }

    return compound;
}

std::vector<MyEngine::Vector3> ArmBoss::GetTargetPositions()
{
    std::vector<Vector3> positions;
    if (isCoreExposed_) {
        positions.push_back(GetHeadBulletWorldPos());
        return positions;
    }
    for (const auto& part : parts_) {
        if (part.hp > 0) {
            positions.push_back(part.transform.translate);
        }
    }
    return positions;
}

void ArmBoss::OnCollision(Collider* other)
{
    if (isDeathProdiction_) {
        return;
    }

    if (other->GetCollisionGroup() == CollisionGroup::kPlayerBullet) {
        auto* bullet = static_cast<PlayerBullet*>(other);
        if (bullet->HasHit(this)) {
            return;
        }
        int damage = other->GetDamage();

        SoundManager::GetInstance()->Play("enemyDead");

        if (isCoreExposed_) {
            coreHp_ -= damage;
            currentHp_ = std::max(0, coreHp_);
            if (coreHp_ <= 0) {
                StartDeathProduction();
                isDead_ = true;
            }
            return;
        }

        PartsDamage(other);
        currentHp_ = std::max(1, currentHp_ - damage);
        if (AreAllPartsBroken()) {
            EnterCoreExposedPhase();
        }
    } else if (other->GetCollisionGroup() == CollisionGroup::kPlayer) {
        if (isCoreExposed_) {
            coreHp_ -= 1;
            currentHp_ = std::max(0, coreHp_);
            if (coreHp_ <= 0) {
                StartDeathProduction();
                isDead_ = true;
            }
        }
    }
}

void ArmBoss::StartAppearance()
{
    isAppearing_ = true;
    appearanceTimer_ = 0.0f;
    transform_.translate = centerPos_;
    transform_.translate.y = centerPos_.y + kStartOffsetY;
    transform_.rotate.y = kStartRotateY;
    mainBodyObject_->SetTranslate(transform_.translate);
    mainBodyObject_->SetRotate(transform_.rotate);
    UpdateArmObjects();
}

void ArmBoss::UpdateAppearance(float deltaTime)
{
    appearanceTimer_ += deltaTime;
    float t = std::clamp(appearanceTimer_ / kAppearanceDuration, 0.0f, 1.0f);
    float easeT = 1.0f - (1.0f - t) * (1.0f - t);

    float currentOffsetY = kStartOffsetY * (1.0f - easeT);
    transform_.rotate.y = kStartRotateY * (1.0f - easeT);

    Vector3 camPos = CameraManager::GetInstance()->GetActiveCamera()->GetTranslate();
    transform_.translate.y = camPos.y + currentOffsetY;
    transform_.translate.z = camPos.z + offsetPosZ;

    mainBodyObject_->SetTranslate(transform_.translate);
    mainBodyObject_->SetRotate(transform_.rotate);
    mainBodyObject_->Update();
    UpdateArmObjects();

    if (appearanceTimer_ >= kAppearanceDuration) {
        isAppearing_ = false;
    }
}

void ArmBoss::StartDeathProduction()
{
    isDeathProdiction_ = true;
    isDeadMoveCompletion_ = false;
    deadPos_ = transform_.translate;
    deathTimer_ = 0.0f;
    showWarning_ = false;
    currentState_.reset();
}

void ArmBoss::UpdateDeathProduction(float deltaTime)
{
    deathTimer_ += deltaTime;
    if (deathTimer_ >= kdeathTimer_) {
        SoundManager::GetInstance()->Play("bossDead",0.5f);
        isAvile_ = false;
        return;
    }

    if (!isDeadMoveCompletion_) {
        float t = std::clamp((deathTimer_ + 4.0f) / kdeathTimer_, 0.0f, 1.0f);
        if (t >= 1.0f) {
            isDeadMoveCompletion_ = true;
        }
        transform_.translate.y = std::lerp(deadPos_.y, centerPos_.y, t);
    } else {
        float scaleTimer = deathTimer_ - (kdeathTimer_ * 0.5f);
        float scaleFactor = 1.0f + std::sin(scaleTimer * 19.0f) * 0.3f;
        transform_.scale = { scaleFactor, scaleFactor, scaleFactor };
    }

    Vector3 pos = CameraManager::GetInstance()->GetActiveCamera()->GetTranslate();
    transform_.translate.z = pos.z + offsetPosZ;

    mainBodyObject_->SetScale(transform_.scale);
    mainBodyObject_->SetTranslate(transform_.translate);
    mainBodyObject_->SetRotate(transform_.rotate);
    mainBodyObject_->Update();
    UpdateArmObjects();
}

void ArmBoss::ChangeState(std::unique_ptr<IArmBossState> nextState)
{
    if (currentState_) {
        currentState_->Exit(*this);
    }
    currentState_ = std::move(nextState);
    if (currentState_) {
        currentState_->Enter(*this);
    }
}

void ArmBoss::OnStateFinished()
{
    if (currentState_) {
        currentState_->Exit(*this);
        currentState_.reset();
    }
    interval_ = (GetHpRate() <= 0.5f) ? kLowHpInterval : kMaxInterval;
    ResetPrevPosition(transform_.translate);
}

Vector3 ArmBoss::GetSpecialTargetCenter() const
{
    Vector3 camPos = camera_ ? camera_->GetTranslate() : Vector3 { centerPos_.x, centerPos_.y, transform_.translate.z - offsetPosZ };
    return { centerPos_.x, camPos.y, camPos.z + offsetPosZ };
}

void ArmBoss::SetSpecialPosition(const Vector3& pos)
{
    transform_.translate = pos;
    if (mainBodyObject_) {
        mainBodyObject_->SetTranslate(transform_.translate);
    }
}

Vector3 ArmBoss::GetPlayerWorldPos() const
{
    return player_ ? player_->GetTranslate() : transform_.translate;
}

size_t ArmBoss::PickRandomPartIndex()
{
    // "0"or "1" のみ選択
    std::uniform_int_distribution<size_t> dist(kPartRightArm, kPartLeftArm);
    return dist(randomEngine_);
}

void ArmBoss::SetSidePunchWarning(bool active, bool fromLeft, float worldY)
{
    showWarning_ = active;
    warningFromLeft_ = fromLeft;
    warningWorldY_ = worldY;
    warningBlinkTimer_ = 0.0f;

    if (active && warningSprite_) {
        // 画面左右端の座標をプロジェクトの解像度（1280x720想定）に合わせて設定
        float x = fromLeft ? 80.0f : WinApp::kClientWidth;
        float y = WinApp::kClientHeight / 2.0f; // 必要に応じて worldY をスクリーンYへ投影変換
        warningSprite_->SetPosition({ x, y });
    }
}

void ArmBoss::MoveUpdate(float deltaTime)
{
    moveTimer_ += deltaTime * kMoveSpeed;
    Vector3 camPos = camera_ ? camera_->GetTranslate() : Vector3 { 0.0f, centerPos_.y, transform_.translate.z - offsetPosZ };

    // ステージ1用：左右移動
    transform_.translate.x = centerPos_.x + kAmplitudeX * std::sin(moveTimer_);
    transform_.translate.y = camPos.y;
    transform_.translate.z = camPos.z + offsetPosZ;

    mainBodyObject_->SetTranslate(transform_.translate);
    mainBodyObject_->SetRotate(transform_.rotate);
}

void ArmBoss::UpdateActionLottery(float deltaTime)
{
    interval_ -= deltaTime;
    if (interval_ > 0.0f) {
        return;
    }

    float hpRate = GetHpRate();
    // 0: 片手パンチ, 1: 時差パンチ, 2: 頭から3連射, 3: (HP50%以下)画面横パンチ
    std::vector<int> candidates;
    candidates.push_back(0); // 片手パンチ（破壊済みも低速で可）
    candidates.push_back(1); // 時差パンチ（破壊済みも低速で可）
    if (CanHeadFire()) {
        candidates.push_back(2); // 頭から3連射
    }
    if (hpRate <= 0.5f) {
        candidates.push_back(3); // 画面横パンチ
    }
    std::uniform_int_distribution<size_t> dist(0, candidates.size() - 1);
    int mode = candidates[dist(randomEngine_)];

    if (mode == 0) {
        ChangeState(std::make_unique<ArmPunchState>());
    } else if (mode == 1) {
        ChangeState(std::make_unique<ArmStaggeredPunchState>());
    } else if (mode == 2) {
        isBurstFiring_ = true;
        burstRemaining_ = 3;
        burstIntervalTimer_ = 0.0f;
    } else if (mode == 3) {
        ChangeState(std::make_unique<ArmSidePunchState>());
    }

    interval_ = (hpRate <= 0.5f) ? kLowHpInterval : kMaxInterval;
}

void ArmBoss::UpdateBurstFire(float deltaTime)
{
    if (!isBurstFiring_) {
        return;
    }
    burstIntervalTimer_ -= deltaTime;
    if (burstIntervalTimer_ <= 0.0f) {
        auto bullet = std::make_unique<EnemyHomingBullet>();
        bullet->Initialize(GetHeadBulletWorldPos(), transform_.rotate);
        if (player_) {
            bullet->SetTargetPosition(player_->GetTranslate());
        }
        AddBullet(std::move(bullet));

        burstRemaining_--;
        burstIntervalTimer_ = kBurstInterval;
        if (burstRemaining_ <= 0) {
            isBurstFiring_ = false;
        }
    }
}

void ArmBoss::PartsDamage(Collider* other)
{
    AllOBB otherAllOBB = other->GetAllOBB();
    AllOBB myAllOBB = GetAllOBB();
    int damage = other->GetDamage();

    size_t obbIndex = 0;
    for (auto& part : parts_) {
        if (part.hp <= 0)
            continue;
        if (obbIndex >= myAllOBB.dividBoxes.size())
            break;
        const OBB& partOBB = myAllOBB.dividBoxes[obbIndex++];

        for (const auto& otherBox : otherAllOBB.dividBoxes) {
            if (CollisionManager::CheckOBB(partOBB, otherBox)) {
                part.hp = std::max(0, part.hp - damage);
                if (part.hp <= 0) {
                    part.isBroken = true;
                }
                return;
            }
        }
    }
}

bool ArmBoss::AreAllPartsBroken() const
{
    for (const auto& part : parts_) {
        if (part.hp > 0) {
            return false;
        }
    }
    return true;
}

void ArmBoss::EnterCoreExposedPhase()
{
    if (isCoreExposed_) {
        return;
    }
    isCoreExposed_ = true;
    isBurstFiring_ = false;
    currentHp_ = coreHp_;
    ChangeState(std::make_unique<ArmCoreExposedState>());
}

Vector3 ArmBoss::GetPartMuzzleWorldPos(size_t partIndex) const
{
    if (partIndex >= parts_.size()) {
        return transform_.translate;
    }
    const Vector3& offset = parts_[partIndex].baseLocalOffset;
    return {
        transform_.translate.x + offset.x * transform_.scale.x,
        transform_.translate.y + offset.y * transform_.scale.y,
        transform_.translate.z + offset.z * transform_.scale.z
    };
}

Vector3 ArmBoss::GetHeadBulletWorldPos() const
{
    return {
        transform_.translate.x + kBulletOffset.x * transform_.scale.x,
        transform_.translate.y + kBulletOffset.y * transform_.scale.y,
        transform_.translate.z + kBulletOffset.z * transform_.scale.z
    };
}

void ArmBoss::UpdateArmObjects()
{
    // 腕
    for (size_t i = 0; i < armObjects_.size(); ++i) {
        if (!armObjects_[i]) {
            continue;
        }
        if (!parts_[i].isDetached) {
            parts_[i].transform.scale = transform_.scale;
            parts_[i].transform.rotate = transform_.rotate;
            parts_[i].transform.translate = GetPartMuzzleWorldPos(i);
        }
        armObjects_[i]->SetScale(parts_[i].transform.scale);
        armObjects_[i]->SetRotate(parts_[i].transform.rotate);
        armObjects_[i]->SetTranslate(parts_[i].transform.translate);
        armObjects_[i]->Update();

        if (IsPartBroken(i) && blackSmokeParticle_) {
            blackSmokeParticle_->NewParticle(parts_[i].transform);
        }
    }

    // アタマ
    parts_[kPartHead].transform.scale = transform_.scale;
    parts_[kPartHead].transform.rotate = transform_.rotate;
    parts_[kPartHead].transform.translate = GetHeadBulletWorldPos();
    if (IsPartBroken(kPartHead) && blackSmokeParticle_) {
        blackSmokeParticle_->NewParticle(parts_[kPartHead].transform);
    }
}