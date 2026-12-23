#define NOMINMAX

#include "FourEyesBoss.h"
#include "../../../Engine/2d/Sprite.h"
#include "../../../Engine/3d/CameraManager.h"
#include "../../../Engine/3d/Model.h"
#include "../../../Engine/3d/ModelManager.h"
#include "../../../Engine/3d/Object3d.h"
#include "../../../Engine/base/TextureManager.h"
#include "../../../Engine/scene/SceneManager.h"
#include "../../Collision/CollisionManager.h"
#include "../../Player/MainBody/Player.h"
#include "../Bullet/EnemyHomingBullet.h"
#include "../Bullet/LaserBeamBullet.h"
#include "../Bullet/TargetBullet.h"
#include <algorithm>
#include <memory>

FourEyesBoss::FourEyesBoss() = default;
FourEyesBoss::~FourEyesBoss() = default;

using namespace MyEngine;
void FourEyesBoss::Initialize(const Vector3& pos)
{
    // スポーン位置を中心座標としてセット
    centerPos_ = pos;
    deadPos_ = pos;

    std::random_device seedGenerator;
    randomEngine_ = std::mt19937(seedGenerator());

    ModelManager::GetInstance()->LoadModel("baseEnemy/bossEnemy.obj");
    ModelManager::GetInstance()->LoadModel("baseEnemy/bossEnemyGun.obj");

    mainBodyModel_ = std::make_unique<Model>();
    mainBodyModel_->Initialize("resources/baseEnemy", "bossEnemy.obj");

    gunModel_ = std::make_unique<Model>();
    gunModel_->Initialize("resources/baseEnemy", "bossEnemyGun.obj");

    gunBrokenModel_ = std::make_unique<Model>();
    gunBrokenModel_->Initialize("resources/baseEnemy", "bossEnemyGun.obj");
    gunBrokenModel_->SetTextureFilePath("resources/baseEnemy/bossEnemyBrokenGun.png");

    // 本体
    mainBodyObject_ = std::make_unique<Object3d>();
    mainBodyObject_->Initialize();
    mainBodyObject_->SetModel(mainBodyModel_.get());
    // model->SetEvnTexturefilePath(skydox->GetTextureFilePath()); // 反射が必要なら

    // 銃
    for (auto& gunObj : gunObjects_) {
        gunObj = std::make_unique<Object3d>();
        gunObj->Initialize();
        gunObj->SetModel(gunModel_.get());
    }

    isAvile_ = true;
    isDead_ = false;

    transform_.scale = { 1.0f, 1.0f, 1.0f };
    transform_.rotate = { 0.0f, 0.0f, 0.0f };
    transform_.translate = centerPos_;

    bossMaxHpUI_ = std::make_unique<Sprite>();
    bossMaxHpUI_->Initialize("resources/EnemyUI/bossHpTank.png");
    bossMaxHpUI_->SetPosition(Vector2(5.0f, 200.0f));

    bossHpUI_ = std::make_unique<Sprite>();
    bossHpUI_->Initialize("resources/EnemyUI/bossHpBar.png");
    bossHpUI_->SetPosition(Vector2(5.0f, 200.0f));

    bossWarning_ = std::make_unique<Sprite>();
    bossWarning_->Initialize("resources/EnemyUI/WARNING.png");
    bossWarning_->SetPosition(Vector2(0.0f, 0.0f));

    parts_[0] = { { 0.0f, -6.0f, 3.0f }, { -1.5f, -7.5f, -3.0f }, { +1.5f, -4.5f, +1.5f }, 200 }; // 下 (Bottom)
    parts_[1] = { { 0.0f, 6.0f, 3.0f }, { -1.5f, +4.5f, -3.0f }, { +1.5f, +7.5f, +1.5f }, 200 }; // 上 (Top)
    parts_[2] = { { -6.0f, 0.0f, -3.0f }, { -7.5f, -1.5f, -3.0f }, { -4.5f, +1.5f, +1.5f }, 200 }; // 右 (Right)
    parts_[3] = { { 6.0f, 0.0f, -3.0f }, { +4.5f, -1.5f, -3.0f }, { +7.5f, +1.5f, +1.5f }, 200 }; // 左 (Left)

    ResetPrevPosition(transform_.translate);

    hasTriggeredHalfHpSpecial_ = false;
    currentSpecialState_ = nullptr;
    isStaggeredFiring_ = false;

    isCoreExposed_ = false;
    coreHp_ = 1;
}

void FourEyesBoss::Update()
{
    float deltaTime = SceneManager::GetInstance()->GetDeltaTime();
    camera_ = CameraManager::GetInstance()->GetActiveCamera();
    UpdatePrevPosition(transform_.translate);

    if (isAppearing_) {
        // 出現演出中は演出ロジックのみを更新（攻撃は行わない）
        UpdateAppearance(deltaTime);
        return;
    }
    if (isDeathProdiction_) {
        UpdateDeathProduction(deltaTime);
        return;
    }

    float hpRate = GetHpRate();
    if (!isCoreExposed_ && !hasTriggeredHalfHpSpecial_ && hpRate <= 0.5f) {
        hasTriggeredHalfHpSpecial_ = true;
        ChangeSpecialState(std::make_unique<BossReturnToCenterState>());
        isStaggeredFiring_ = false; // 通常時差攻撃を中断
    }

    // 特殊フェーズ処理
    if (currentSpecialState_) {
        UpdateSpecialAttack(deltaTime);
        UIUpdate();
        UpdateGun();
        mainBodyObject_->Update();
        UpdateGunObjects();
        return;
    }

    // 発射処理
    MoveUpdate();
    FireFourWayBullets();
    UIUpdate();
    UpdateGun();

    mainBodyObject_->Update();
    UpdateGunObjects();
}

void FourEyesBoss::UpdatePause()
{
    UpdatePauseBullet();
}

void FourEyesBoss::Draw()
{
    mainBodyObject_->Draw();

    for (size_t i = 0; i < gunObjects_.size(); ++i) {
        gunObjects_[i]->Draw();
    }

    DrawBullets();
}

void FourEyesBoss::SpriteDraw()
{
    bossMaxHpUI_->Draw();
    bossHpUI_->Draw();

    if (isAppearing_) {
        const float kBlinkInterval = 0.1f; // 点滅周期
        if (std::fmod(appearanceTimer_, kBlinkInterval * 2.0f) > kBlinkInterval) {
            bossWarning_->Draw();
        }
    }
}

void FourEyesBoss::SetHp(uint32_t num)
{
    currentHp_ = num;
    maxHp_ = currentHp_;
    int partsHp = currentHp_ / 4;
    for (auto& part : parts_) {
        part.hp = partsHp;
    }
}

AllAABB FourEyesBoss::GetAllAABB() const
{
    AllAABB compound;

    AABB whole;
    whole.min = { transform_.translate.x - 7.5f, transform_.translate.y - 7.5f, transform_.translate.z - 3.0f };
    whole.max = { transform_.translate.x + 7.5f, transform_.translate.y + 7.5f, transform_.translate.z + 1.5f };
    compound.wholeBox = whole;

    // 死にかけなら中心部の判定を提出
    if (isCoreExposed_) {
        AABB coreBox;
        coreBox.min = { transform_.translate.x - kCoreHalfSize.x,
            transform_.translate.y - kCoreHalfSize.y,
            transform_.translate.z - kCoreHalfSize.z };
        coreBox.max = { transform_.translate.x + kCoreHalfSize.x,
            transform_.translate.y + kCoreHalfSize.y,
            transform_.translate.z + kCoreHalfSize.z };
        compound.dividBoxes.push_back(coreBox);
        return compound;
    }

    for (const auto& part : parts_) {
        if (part.hp > 0) {
            AABB box;
            box.min = { transform_.translate.x + part.aabbMinOffset.x,
                transform_.translate.y + part.aabbMinOffset.y,
                transform_.translate.z + part.aabbMinOffset.z };
            box.max = { transform_.translate.x + part.aabbMaxOffset.x,
                transform_.translate.y + part.aabbMaxOffset.y,
                transform_.translate.z + part.aabbMaxOffset.z };
            compound.dividBoxes.push_back(box);
        }
    }

    return compound;
}

AllOBB FourEyesBoss::GetAllOBB() const
{
    AllOBB compound;

    // 方向ベクトル
    Matrix4x4 rotX = MakeRotateXMatrix(transform_.rotate.x);
    Matrix4x4 rotY = MakeRotateYMatrix(transform_.rotate.y);
    Matrix4x4 rotZ = MakeRotateZMatrix(transform_.rotate.z);
    Matrix4x4 rotMat = Multiply(rotX, Multiply(rotY, rotZ));

    // 各軸
    Vector3 orientations[3] = {
        Normalize({ rotMat.m[0][0], rotMat.m[0][1], rotMat.m[0][2] }),
        Normalize({ rotMat.m[1][0], rotMat.m[1][1], rotMat.m[1][2] }),
        Normalize({ rotMat.m[2][0], rotMat.m[2][1], rotMat.m[2][2] })
    };

    // 瀕死なら中心部の座標提出
    if (isCoreExposed_) {
        OBB coreOBB;
        coreOBB.center = transform_.translate;
        coreOBB.orientations[0] = orientations[0];
        coreOBB.orientations[1] = orientations[1];
        coreOBB.orientations[2] = orientations[2];
        coreOBB.size = {
            kCoreHalfSize.x * transform_.scale.x,
            kCoreHalfSize.y * transform_.scale.y,
            kCoreHalfSize.z * transform_.scale.z
        };
        compound.dividBoxes.push_back(coreOBB);
        return compound;
    }

    // 全体のサイズ
    Vector3 wholeMin = { -7.5f, -7.5f, -3.0f };
    Vector3 wholeMax = { 7.5f, 7.5f, 1.5f };

    // スケールを考慮したローカル中心とサイズ
    Vector3 wholeLocalCenter = {
        (wholeMin.x + wholeMax.x) / 2.0f * transform_.scale.x,
        (wholeMin.y + wholeMax.y) / 2.0f * transform_.scale.y,
        (wholeMin.z + wholeMax.z) / 2.0f * transform_.scale.z
    };
    Vector3 wholeHalfSize = {
        (wholeMax.x - wholeMin.x) / 2.0f * transform_.scale.x,
        (wholeMax.y - wholeMin.y) / 2.0f * transform_.scale.y,
        (wholeMax.z - wholeMin.z) / 2.0f * transform_.scale.z
    };

    // 中心位置
    Vector3 wholeWorldCenter = {
        transform_.translate.x + (wholeLocalCenter.x * rotMat.m[0][0] + wholeLocalCenter.y * rotMat.m[1][0] + wholeLocalCenter.z * rotMat.m[2][0]),
        transform_.translate.y + (wholeLocalCenter.x * rotMat.m[0][1] + wholeLocalCenter.y * rotMat.m[1][1] + wholeLocalCenter.z * rotMat.m[2][1]),
        transform_.translate.z + (wholeLocalCenter.x * rotMat.m[0][2] + wholeLocalCenter.y * rotMat.m[1][2] + wholeLocalCenter.z * rotMat.m[2][2])
    };

    compound.wholeBox.center = wholeWorldCenter;
    compound.wholeBox.orientations[0] = orientations[0];
    compound.wholeBox.orientations[1] = orientations[1];
    compound.wholeBox.orientations[2] = orientations[2];
    compound.wholeBox.size = wholeHalfSize;

    // 部位ごとの当たり判定
    for (const auto& part : parts_) {
        if (part.hp > 0) {
            // ローカルの中心点とサイズを計算
            Vector3 localCenter = {
                (part.aabbMinOffset.x + part.aabbMaxOffset.x) / 2.0f * transform_.scale.x,
                (part.aabbMinOffset.y + part.aabbMaxOffset.y) / 2.0f * transform_.scale.y,
                (part.aabbMinOffset.z + part.aabbMaxOffset.z) / 2.0f * transform_.scale.z
            };
            Vector3 halfSize = {
                (part.aabbMaxOffset.x - part.aabbMinOffset.x) / 2.0f * transform_.scale.x,
                (part.aabbMaxOffset.y - part.aabbMinOffset.y) / 2.0f * transform_.scale.y,
                (part.aabbMaxOffset.z - part.aabbMinOffset.z) / 2.0f * transform_.scale.z
            };

            // ワールド座標の中心位置への変換
            Vector3 worldCenter = {
                transform_.translate.x + (localCenter.x * rotMat.m[0][0] + localCenter.y * rotMat.m[1][0] + localCenter.z * rotMat.m[2][0]),
                transform_.translate.y + (localCenter.x * rotMat.m[0][1] + localCenter.y * rotMat.m[1][1] + localCenter.z * rotMat.m[2][1]),
                transform_.translate.z + (localCenter.x * rotMat.m[0][2] + localCenter.y * rotMat.m[1][2] + localCenter.z * rotMat.m[2][2])
            };

            OBB box;
            box.center = worldCenter;
            box.orientations[0] = orientations[0];
            box.orientations[1] = orientations[1];
            box.orientations[2] = orientations[2];
            box.size = halfSize;

            compound.dividBoxes.push_back(box);
        }
    }

    return compound;
}

std::vector<Vector3> FourEyesBoss::GetTargetPositions()
{
    std::vector<Vector3> positions;

    if (isCoreExposed_) {
        positions.push_back(transform_.translate);
        return positions;
    }

    // 生きている発射位置のみロック対象
    for (const auto& part : parts_) {
        if (part.hp > 0) {
            positions.push_back({ transform_.translate.x + part.muzzleOffset.x,
                transform_.translate.y + part.muzzleOffset.y,
                transform_.translate.z + part.muzzleOffset.z });
        }
    }
    return positions;
}

void FourEyesBoss::OnCollision(Collider* other)
{
    // 当たったもの次第で分岐
    if (isDeathProdiction_) {
        return;
    }

    if (other->GetCollisionGroup() == CollisionGroup::kPlayerBullet) {
        auto* bullet = static_cast<PlayerBullet*>(other);
        if (bullet->HasHit(this)) {
            return;
        }

        const int damage = other->GetDamage();

        if (isCoreExposed_) {
            // コア露出中はコアに直接ダメージを与えてとどめを刺す
            coreHp_ -= damage;
            currentHp_ = std::max(0, coreHp_);
            if (coreHp_ <= 0) {
                StartDeathProduction();
                isDead_ = true;
            }
            return;
        }

        // 通常時：部位にダメージを適用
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

void FourEyesBoss::StartAppearance()
{
    isAppearing_ = true;
    appearanceTimer_ = 0.0f;

    transform_.translate = centerPos_;
    transform_.translate.y = centerPos_.y + kStartOffsetY;
    transform_.rotate.y = kStartRotateY;

    mainBodyObject_->SetTranslate(transform_.translate);
    mainBodyObject_->SetRotate(transform_.rotate);
    UpdateGunObjects();
}

void FourEyesBoss::UpdateAppearance(float deltaTime)
{
    appearanceTimer_ += deltaTime;

    float t = appearanceTimer_ / kAppearanceDuration;
    t = std::clamp(t, 0.0f, 1.0f);

    float easeT = 1 - (1 - t) * (1 - t);

    float currentOffsetY = kStartOffsetY * (1.0f - easeT);
    transform_.translate.y = centerPos_.y + currentOffsetY;

    transform_.rotate.y = kStartRotateY * (1.0f - easeT);

    Vector3 camPos = CameraManager::GetInstance()->GetActiveCamera()->GetTranslate();
    transform_.translate.y = camPos.y + currentOffsetY;
    transform_.translate.z = camPos.z + offsetPosZ;

    UIUpdate();
    mainBodyObject_->SetTranslate(transform_.translate);
    mainBodyObject_->SetRotate(transform_.rotate);
    mainBodyObject_->Update();
    UpdateGunObjects();

    if (appearanceTimer_ >= kAppearanceDuration) {
        isAppearing_ = false; // 演出終了
    }
}

void FourEyesBoss::StartDeathProduction()
{
    isDeathProdiction_ = true;
    isDeadMoveCompletion_ = false;
    deadPos_ = transform_.translate;
    deathTimer_ = 0.0f;
    currentSpecialState_.reset();
}

void FourEyesBoss::UpdateDeathProduction(float deltaTime)
{
    deathTimer_ += deltaTime;
    if (deathTimer_ >= kdeathTimer_) {
        isAvile_ = false;
        return;
    }

    if (!isDeadMoveCompletion_) {
        float t = (deathTimer_ + 4.0f) / kdeathTimer_;
        t = std::clamp(t, 0.0f, 1.0f);
        if (t >= 1.0f) {
            isDeadMoveCompletion_ = true;
        }

        transform_.translate.y = std::lerp(deadPos_.y, centerPos_.y, t);

    } else {
        // 死亡時間までパーティクルとscaleいじいじ
        float scaleTimer = deathTimer_ - (kdeathTimer_ * 0.5f);

        const float kFrequency = 19.0f;
        const float kAmplitude = 0.3f;

        // 1.0 を中心に 0.7 ～ 1.3 の範囲で拡大縮小
        float scaleFactor = 1.0f + std::sin(scaleTimer * kFrequency) * kAmplitude;
        transform_.scale = { scaleFactor, scaleFactor, scaleFactor };
    }

    Vector3 pos = CameraManager::GetInstance()->GetActiveCamera()->GetTranslate();
    pos.z = pos.z + offsetPosZ;
    transform_.translate.z = pos.z;

    UpdateGun();
    mainBodyObject_->SetScale(transform_.scale);
    mainBodyObject_->SetTranslate(transform_.translate);
    mainBodyObject_->SetRotate(transform_.rotate);
    mainBodyObject_->Update();
    UpdateGunObjects();
}

void FourEyesBoss::ChangeSpecialState(std::unique_ptr<IBossSpecialState> nextState)
{
    if (currentSpecialState_) {
        currentSpecialState_->Exit(*this);
    }
    currentSpecialState_ = std::move(nextState);
    if (currentSpecialState_) {
        currentSpecialState_->Enter(*this);
    }
}

void FourEyesBoss::OnSpecialAttackFinished()
{
    if (currentSpecialState_) {
        currentSpecialState_->Exit(*this);
        currentSpecialState_.reset();
    }
    interval_ = GetCurrentAttackInterval(); // タイマーリセット
    moveTimer_ = 0.0f;
    ResetPrevPosition(transform_.translate);
}

Vector3 FourEyesBoss::GetSpecialTargetCenter() const
{
    Vector3 camPos = camera_ ? camera_->GetTranslate() : Vector3 { centerPos_.x, centerPos_.y, transform_.translate.z - offsetPosZ };
    return { centerPos_.x, camPos.y, camPos.z + offsetPosZ };
}

void FourEyesBoss::SetSpecialPosition(const Vector3& pos)
{
    transform_.translate = pos;
    if (mainBodyObject_) {
        mainBodyObject_->SetTranslate(transform_.translate);
    }
}

void FourEyesBoss::FireMinigunFromNextPart(size_t& partIndex)
{
    for (size_t i = 0; i < parts_.size(); ++i) {
        size_t targetIdx = (partIndex + i) % parts_.size();

        if (parts_[targetIdx].hp > 0) {
            const auto& part = parts_[targetIdx];

            auto bullet = std::make_unique<TargetBullet>();
            Vector3 pos = {
                transform_.translate.x + part.muzzleOffset.x,
                transform_.translate.y + part.muzzleOffset.y,
                transform_.translate.z + part.muzzleOffset.z
            };
            bullet->Initialize(pos, transform_.rotate);
            if (player_) {
                bullet->SetTargetPosition(player_->GetTranslate());
            }
            AddBullet(std::move(bullet));

            partIndex = (targetIdx + 1) % parts_.size();
            break; // 1発発射したらループを抜ける
        }
    }
}

void FourEyesBoss::FireFourWayBullets()
{
    float currentDeltaTime = SceneManager::GetInstance()->GetDeltaTime();

    // 時差発射（2発目）のタイマー監視
    if (isStaggeredFiring_) {
        staggeredTimer_ -= currentDeltaTime;
        if (staggeredTimer_ <= 0.0f) {
            for (size_t idx : pendingPartIndices_) {
                if (idx < parts_.size() && parts_[idx].hp > 0) {
                    auto bullet = std::make_unique<EnemyHomingBullet>();
                    Vector3 pos = {
                        transform_.translate.x + parts_[idx].muzzleOffset.x,
                        transform_.translate.y + parts_[idx].muzzleOffset.y,
                        transform_.translate.z + parts_[idx].muzzleOffset.z
                    };
                    bullet->Initialize(pos, transform_.rotate);
                    if (player_) {
                        bullet->SetTargetPosition(player_->GetTranslate());
                    }
                    AddBullet(std::move(bullet));
                }
            }
            isStaggeredFiring_ = false;
            pendingPartIndices_.clear();
        }
    }

    interval_ -= currentDeltaTime;
    if (interval_ <= 0.0f) {
        float hpRate = GetHpRate();

        // 選択可能なモードを判定
        // モード0: 4発同時, モード1: 時差発射(2発->0.5s->2発), モード2: HP75%以下レーザー
        int maxMode = (hpRate <= 0.75f) ? 3 : 2;
        std::uniform_int_distribution<int> dist(0, maxMode);

        int selectedMode = dist(randomEngine_);

        if (selectedMode == 0) {
            // モード0: 全生存パーツから同時発射
            for (const auto& part : parts_) {
                if (part.hp <= 0)
                    continue;

                auto bullet = std::make_unique<EnemyHomingBullet>();
                Vector3 pos = {
                    transform_.translate.x + part.muzzleOffset.x,
                    transform_.translate.y + part.muzzleOffset.y,
                    transform_.translate.z + part.muzzleOffset.z
                };
                bullet->Initialize(pos, transform_.rotate);
                if (player_) {
                    bullet->SetTargetPosition(player_->GetTranslate());
                }
                AddBullet(std::move(bullet));
            }
        } else if (selectedMode == 1) {
            // モード1: 時差発射（前半2部位発射0.5s後残り発射）
            ExecuteStaggeredFire();
        } else if (selectedMode == 2) {
            // モード2: 固定レーザー発射
            ExecuteLaserFire();
        }

        interval_ = GetCurrentAttackInterval();
    }

    if (player_) {
        UpdateBullets(currentDeltaTime, player_->GetTranslate());
    }
}

void FourEyesBoss::MoveUpdate()
{
    float deltaTime = SceneManager::GetInstance()->GetDeltaTime();

    moveTimer_ += deltaTime * kMoveSpeed;

    Vector3 camPos = camera_ ? camera_->GetTranslate() : Vector3 { 0.0f, centerPos_.y, transform_.translate.z - offsetPosZ };

    transform_.translate.x = centerPos_.x + kAmplitudeX * std::sin(moveTimer_);
    transform_.translate.y = camPos.y + kAmplitudeY * std::sin(moveTimer_ * 2.0f);
    transform_.translate.z = camPos.z + offsetPosZ;

    mainBodyObject_->SetTranslate(transform_.translate);
    mainBodyObject_->SetRotate(transform_.rotate);
}

void FourEyesBoss::UIUpdate()
{
    float hpRate = static_cast<float>(currentHp_) / static_cast<float>(maxHp_);
    hpRate = std::clamp(hpRate, 0.0f, 1.0f);

    bossHpUI_->SetGaugeRateTop(hpRate);

    bossMaxHpUI_->Update();
    bossHpUI_->Update();
    bossWarning_->Update();
}

void FourEyesBoss::PartsDamage(Collider* other)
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

        bool hit = false;
        for (const auto& otherBox : otherAllOBB.dividBoxes) {
            if (CollisionManager::CheckOBB(partOBB, otherBox)) {
                part.hp = std::max(0, part.hp - damage);
                hit = true;
                break;
            }
        }
        if (hit) {
            // 貫通弾でない場合は1部位に当たった時点で破断
            break;
        }
    }
}

void FourEyesBoss::UpdateSpecialAttack(float deltaTime)
{
    if (currentSpecialState_) {
        currentSpecialState_->Update(*this, deltaTime);
    }

    if (player_) {
        UpdateBullets(deltaTime, player_->GetTranslate());
    }
}

void FourEyesBoss::ExecuteStaggeredFire()
{
    std::vector<size_t> activeIndices;
    for (size_t i = 0; i < parts_.size(); ++i) {
        if (parts_[i].hp > 0) {
            activeIndices.push_back(i);
        }
    }

    if (activeIndices.empty())
        return;

    // 前半（最大2個）を直ちに発射
    size_t firstCount = (std::min)(static_cast<size_t>(2), activeIndices.size());
    for (size_t i = 0; i < firstCount; ++i) {
        size_t idx = activeIndices[i];
        auto bullet = std::make_unique<EnemyHomingBullet>();
        Vector3 pos = {
            transform_.translate.x + parts_[idx].muzzleOffset.x,
            transform_.translate.y + parts_[idx].muzzleOffset.y,
            transform_.translate.z + parts_[idx].muzzleOffset.z
        };
        bullet->Initialize(pos, transform_.rotate);
        if (player_) {
            bullet->SetTargetPosition(player_->GetTranslate());
        }
        AddBullet(std::move(bullet));
    }

    // 残りのインデックスを保持して0.5秒後に発射予約
    pendingPartIndices_.clear();
    for (size_t i = firstCount; i < activeIndices.size(); ++i) {
        pendingPartIndices_.push_back(activeIndices[i]);
    }

    if (!pendingPartIndices_.empty()) {
        isStaggeredFiring_ = true;
        staggeredTimer_ = 0.5f; // 間隔0.5秒
    }
}

void FourEyesBoss::ExecuteLaserFire()
{
    std::vector<Vector3> activePositions;
    for (const auto& part : parts_) {
        if (part.hp > 0) {
            activePositions.push_back({ transform_.translate.x + part.muzzleOffset.x,
                transform_.translate.y + part.muzzleOffset.y,
                transform_.translate.z + part.muzzleOffset.z });
        }
    }

    // レーザーを張るには最低2点が必要
    if (activePositions.size() < 2) {
        // 2点未満の場合は通常の同時発射へフォールバック
        for (const auto& pos : activePositions) {
            auto bullet = std::make_unique<EnemyHomingBullet>();
            bullet->Initialize(pos, transform_.rotate);
            if (player_)
                bullet->SetTargetPosition(player_->GetTranslate());
            AddBullet(std::move(bullet));
        }
        return;
    }

    // 生存位置から2つを選択
    size_t idxA = 0;
    size_t idxB = 1;
    if (activePositions.size() > 2) {
        std::uniform_int_distribution<size_t> dist(0, activePositions.size() - 1);
        idxA = dist(randomEngine_);
        do {
            idxB = dist(randomEngine_);
        } while (idxA == idxB);
    }

    auto laser = std::make_unique<LaserBeamBullet>();
    laser->Initialize(activePositions[idxA], { 0.0f, 0.0f, 0.0f });
    laser->SetPositions(activePositions[idxA], activePositions[idxB]);
    AddBullet(std::move(laser));
}

Vector3 FourEyesBoss::GetPartMuzzleWorldPos(size_t partIndex) const
{
    if (partIndex >= parts_.size()) {
        return transform_.translate;
    }

    const Vector3& offset = parts_[partIndex].muzzleOffset;
    Vector3 scaledOffset = {
        offset.x * transform_.scale.x,
        offset.y * transform_.scale.y,
        offset.z * transform_.scale.z
    };

    Matrix4x4 rotX = MakeRotateXMatrix(transform_.rotate.x);
    Matrix4x4 rotY = MakeRotateYMatrix(transform_.rotate.y);
    Matrix4x4 rotZ = MakeRotateZMatrix(transform_.rotate.z);
    Matrix4x4 rotMat = Multiply(rotX, Multiply(rotY, rotZ));

    return {
        transform_.translate.x + (scaledOffset.x * rotMat.m[0][0] + scaledOffset.y * rotMat.m[1][0] + scaledOffset.z * rotMat.m[2][0]),
        transform_.translate.y + (scaledOffset.x * rotMat.m[0][1] + scaledOffset.y * rotMat.m[1][1] + scaledOffset.z * rotMat.m[2][1]),
        transform_.translate.z + (scaledOffset.x * rotMat.m[0][2] + scaledOffset.y * rotMat.m[1][2] + scaledOffset.z * rotMat.m[2][2])
    };
}

void FourEyesBoss::UpdateGunObjects()
{
    for (size_t i = 0; i < gunObjects_.size(); ++i) {
        if (!gunObjects_[i]) {
            continue;
        }
        gunObjects_[i]->SetScale(transform_.scale);
        gunObjects_[i]->SetRotate(transform_.rotate);
        gunObjects_[i]->SetTranslate(GetPartMuzzleWorldPos(i));
        gunObjects_[i]->Update();
    }
}

void FourEyesBoss::UpdateGun()
{
    for (size_t i = 0; i < gunObjects_.size(); ++i) {
        if (!parts_[i].isBroken && parts_[i].hp <= 0) {
            parts_[i].isBroken = true;
            if (gunObjects_[i] && gunBrokenModel_) {
                gunObjects_[i]->SetModel(gunBrokenModel_.get());
            }
        }
    }
}

bool FourEyesBoss::AreAllPartsBroken() const
{
    for (const auto& part : parts_) {
        if (part.hp > 0) {
            return false;
        }
    }
    return true;
}

void FourEyesBoss::EnterCoreExposedPhase()
{
    if (isCoreExposed_) {
        return;
    }
    isCoreExposed_ = true;
    isStaggeredFiring_ = false;
    pendingPartIndices_.clear();
    currentHp_ = coreHp_; // HPゲージをとどめ用HPに同期（お好みで maxHp_ 基準に調整可）
    ChangeSpecialState(std::make_unique<BossCoreExposedState>());
}

float FourEyesBoss::GetCurrentAttackInterval()
{
    float currentInterval = (GetHpRate() <= 0.5f) ? kLowHpInterval : kMaxInterval;
    return currentInterval;
}
