#define NOMINMAX

#include "Player.h"
#include "../../../Engine/3d/CameraManager.h"
#include "../../../Engine/3d/ModelManager.h"
#include "../../../Engine/3d/Object3d.h"
#include "../../../Engine/audio/SoundManager.h"
#include "../../../Engine/base/Math.h"
#include "../../../Engine/io/Input.h"
#include "../../../Engine/scene/SceneManager.h"
#include "../../Enemy/EnemyManager.h"
#include "../../Enemy/base/BaseEnemy.h"
#include "../../Enemy/base/BaseEnemyBullet.h"
#include "../../Loader/PlayerStatusLoader.h"
#include "../../stage/StageObjectManager.h"
#include "../PlayerBullet.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <numbers>
#include <utility>

using namespace MyEngine;
void Player::Initialize()
{
    ModelManager::GetInstance()->LoadModel("player/Player.obj");

    camera_ = CameraManager::GetInstance()->GetActiveCamera();

    playerObject3d_ = std::make_unique<Object3d>();
    playerObject3d_->Initialize();

    playerModel_ = std::make_unique<Model>();
    playerModel_->Initialize("resources/player", "Player.obj");
    playerObject3d_->SetModel(playerModel_.get());
    playerObject3d_->SetScale(basetransform_.scale);

    playerPowerUnitLaser_ = std::make_unique<PlayerPowerUnitLaser>();
    playerPowerUnitLaser_->Initialize();

    blackSmokeParticle_ = std::make_unique<BlackSmokeParticle>();
    blackSmokeParticle_->Initialize();

    explosionParticle_ = std::make_unique<ExplosionParticle>();
    explosionParticle_->Initialize();

    ResetPrevPosition(basetransform_.translate);

    ChangeState(std::make_unique<PlayerIntroState>());

    statusLoader_ = std::make_unique<PlayerStatusLoader>("resources/json/playerStatus.json");
    statusLoader_->Load();
    status_ = statusLoader_->GetStatus();
    hp_ = status_.maxHp;
}

void Player::ChangeState(std::unique_ptr<IPlayerState> nextState)
{
    if (currentState_) {
        currentState_->Exit(*this);
    }
    currentState_ = std::move(nextState);
    if (currentState_) {
        currentState_->Enter(*this);
    }
}

void Player::SetIsClear(bool num)
{
    if (num) {
        ChangeState(std::make_unique<PlayerClearState>());
    }
}

void Player::Update()
{
    float deltaTime = SceneManager::GetInstance()->GetDeltaTime();
    camera_ = CameraManager::GetInstance()->GetActiveCamera();
    UpdatePrevPosition(basetransform_.translate);

    if (currentState_) {
        currentState_->Update(*this, deltaTime);
    }
}

void Player::UpdateIntro(float progress)
{
    camera_ = CameraManager::GetInstance()->GetActiveCamera();
    if (auto* introState = dynamic_cast<PlayerIntroState*>(currentState_.get())) {
        introState->UpdateWithProgress(*this, progress);
    }
}

void Player::UpdateClear()
{
    float deltaTime = SceneManager::GetInstance()->GetDeltaTime();
    if (currentState_) {
        currentState_->Update(*this, deltaTime);
    }
}

void Player::UpdatePause()
{
    camera_ = CameraManager::GetInstance()->GetActiveCamera();

    for (auto& bullet : playerBullets_) {
        bullet->UpdatePause();
    }

    if (playerPowerUnitLaser_) {
        playerPowerUnitLaser_->NewParticle(prePos_, transform_, status_.powerUnitPos);
    }
}

void Player::Draw()
{
    if (!currentState_ || currentState_->ShouldDrawModel()) {
        playerObject3d_->Draw();
    }

    for (auto& bullet_ : playerBullets_) {
        bullet_->Draw();
    }
}

void Player::DrawImgui()
{
    if (!statusLoader_) {
        return;
    }

    if (statusLoader_->DrawImGui()) {
        int prevMaxHp = status_.maxHp;
        status_ = statusLoader_->GetStatus();

        if (status_.maxHp != prevMaxHp) {
            hp_ = status_.maxHp;
        }
    }
}

AllAABB Player::GetAllAABB() const
{
    AABB box;
    box.min = { basetransform_.translate.x - status_.colliderRadius, basetransform_.translate.y - status_.colliderRadius, basetransform_.translate.z - status_.colliderRadius };
    box.max = { basetransform_.translate.x + status_.colliderRadius, basetransform_.translate.y + status_.colliderRadius, basetransform_.translate.z + status_.colliderRadius };

    AllAABB compound;
    compound.wholeBox = box;
    compound.dividBoxes.push_back(box); // 単一コライダーでも配列に1つ入れることで共通化
    return compound;
}

void Player::OnCollision(Collider* other)
{
    if (currentState_) {
        currentState_->OnCollision(*this, other);
    }
}

void Player::UpdateInvincibleBlink(float remainingTime)
{
    const float kBlinkInterval = 0.1f; // 点滅周期
    if (std::fmod(remainingTime, kBlinkInterval * 2.0f) > kBlinkInterval) {
        playerModel_->SetMaterialColor(Vector4(1.0f, 1.0f, 1.0f, 0.5f));
    } else {
        playerModel_->SetMaterialColor(Vector4(1.0f, 1.0f, 1.0f, 1.0f));
    }
}

void Player::ResetMaterialColor()
{
    if (playerModel_) {
        playerModel_->SetMaterialColor(Vector4(1.0f, 1.0f, 1.0f, 1.0f));
    }
}

void Player::ExecuteIntroStep(float progress)
{
    prePos_ = basetransform_.translate;

    float deltaTime = SceneManager::GetInstance()->GetDeltaTime();
    idleTimer_ += deltaTime;

    basetransform_.translate = railBasePos_;

    constexpr float kIntroStartProgress = 0.2f;
    constexpr float kIntroEndProgress = 0.4f;
    constexpr float kCameraBehindOffsetZ = -30.0f;

    float zOffset = 0.0f;
    if (progress < kIntroStartProgress) {
        zOffset = kCameraBehindOffsetZ;
    } else if (progress < kIntroEndProgress) {
        float subProgress = (progress - kIntroStartProgress) / (kIntroEndProgress - kIntroStartProgress);
        subProgress = std::clamp(subProgress, 0.0f, 1.0f);
        float easeT = 1.0f - std::pow(1.0f - subProgress, 3.0f);
        zOffset = kCameraBehindOffsetZ * (1.0f - easeT);
    }

    basetransform_.translate.z += zOffset;

    HoverUpdate(0.0f);

    playerPowerUnitLaser_->NewParticle(prePos_, transform_, status_.powerUnitPos);

    playerObject3d_->SetTranslate(transform_.translate);
    playerObject3d_->SetRotate(transform_.rotate);
    playerObject3d_->Update();
}

void Player::ExecuteActiveControlStep(float deltaTime)
{
    (void)deltaTime;
    MoveUpdate();
    BulletUpdate();
}

void Player::ExecuteCommonAliveStep(float deltaTime)
{
    (void)deltaTime;
    playerPowerUnitLaser_->NewParticle(prePos_, transform_, status_.powerUnitPos);

    playerObject3d_->SetTranslate(transform_.translate);
    playerObject3d_->SetRotate(transform_.rotate);

    playerObject3d_->Update();
    playerObject3d_->DrawImGui("Player");
}

void Player::ExecuteClearStep(float deltaTime)
{
    idleTimer_ += deltaTime;

    basetransform_.translate.z += 40.0f * deltaTime;
    basetransform_.translate.y += 15.0f * deltaTime;

    HoverUpdate(0.0f);

    // クリア中は新規発射せず既存の弾のみ更新
    for (auto& bullet_ : playerBullets_) {
        bullet_->Update(deltaTime);
    }
    std::erase_if(playerBullets_, [](const std::unique_ptr<PlayerBullet>& bullet) {
        return bullet->IsDead();
    });

    transform_.rotate = { 0.0f, 0.0f, 0.0f };

    playerObject3d_->SetTranslate(transform_.translate);
    playerObject3d_->SetRotate(transform_.rotate);
    playerObject3d_->Update();
}

void Player::HandleActiveCollision(Collider* other)
{
    if (other->GetCollisionGroup() == CollisionGroup::kEnemyBullet || other->GetCollisionGroup() == CollisionGroup::kEnemy) {

        // ローリング中に被弾(無効化)した場合、即時チャージ権利を付与してダメージ無効
        if (isRolling_) {
            if (!hasInstantCharge_) {
                hasInstantCharge_ = true;
                // 残像代わりのパーティクル
            }
            return;
        }

        SoundManager::GetInstance()->Play("enemyDead");

        // チュートリアルでないなら、ダメージを入れる
        if (!isTutorialMode_) {
            hp_ -= other->GetDamage();
            if (hp_ <= 0) {
                ChangeState(std::make_unique<PlayerDeadState>());
                return;
            }
        }

        ChangeState(std::make_unique<PlayerInvincibleState>());
    } else if (other->GetCollisionGroup() == CollisionGroup::kStageObject) {
        SoundManager::GetInstance()->Play("enemyDead");

        // チュートリアルでないなら、ダメージを入れる
        if (!isTutorialMode_) {
            hp_ -= other->GetDamage();
            if (hp_ <= 0) {
                isSpeedChange_ = false;
                speedChangeDir_ = 0;
                ChangeState(std::make_unique<PlayerExplosionState>());
                return;
            }
        }

        ColliderUpdate(other);
        ChangeState(std::make_unique<PlayerInvincibleState>());
    }
}

void Player::DeadInitialize()
{
    explosionTimer_ = kExplosionTimer;
    isSpeedChange_ = false;

    deadAngularVelocity_.x = 3.0f;
    deadAngularVelocity_.y = 2.0f;
    deadAngularVelocity_.z = 5.0f;

    velocity_.z = status_.characterSpeed * 0.8f;
    velocity_.y = 0.0f;
}

bool Player::UpdateDeadStep(float deltaTime)
{
    explosionTimer_ -= deltaTime;
    if (explosionTimer_ <= 0.0f) {
        return true; // 爆発ステートへ遷移する合図
    }

    constexpr float kGravity = 15.0f;
    velocity_.y -= kGravity * deltaTime;

    localPos_.x += (lastDir_.x * status_.acceleration + velocity_.x) * 0.5f;
    localPos_.y += velocity_.y * deltaTime;

    basetransform_.translate.x = railBasePos_.x + localPos_.x;
    basetransform_.translate.y = railBasePos_.y + localPos_.y;
    basetransform_.translate.z = railBasePos_.z + localPos_.z;

    basetransform_.rotate.x += deadAngularVelocity_.x * deltaTime;
    basetransform_.rotate.y += deadAngularVelocity_.y * deltaTime;
    basetransform_.rotate.z += deadAngularVelocity_.z * deltaTime;

    transform_.translate = basetransform_.translate;
    transform_.rotate = basetransform_.rotate;

    blackSmokeParticle_->NewParticle(basetransform_);

    for (auto& bullet : playerBullets_) {
        bullet->Update(deltaTime);
    }
    std::erase_if(playerBullets_, [](const std::unique_ptr<PlayerBullet>& bullet) {
        return bullet->IsDead();
    });

    return false;
}

void Player::SpeedChangeInitialize()
{
    isSpeedChange_ = true;
    speedChangeTimer_ = status_.speedChangeTimer;
}

void Player::SpeedChangeUpdate()
{
    float deltaTime = SceneManager::GetInstance()->GetDeltaTime();

    // ブースト入力中なら
    if (isSpeedChange_) {
        speedChangeTimer_ -= deltaTime;
        if (speedChangeTimer_ <= 0.0f) {
            isSpeedChange_ = false;
            // 最後まで使い切ったのならフルのクールタイム
            speedChangeCoolTimer_ = status_.speedChangeCoolTimer;
        }
    } else {
        // ブースト未入力なら
        if (speedChangeCoolTimer_ > 0.0f) {
            speedChangeCoolTimer_ -= deltaTime;
            if (speedChangeCoolTimer_ < 0.0f) {
                speedChangeCoolTimer_ = 0.0f;
            }
        }

        // 最後まで使用していない場合
        // 残り時間分短縮
        if (speedChangeTimer_ > 0.0f) {
            speedChangeCoolTimer_ = status_.speedChangeCoolTimer - speedChangeTimer_;
            speedChangeTimer_ = 0.0f;
        }
    }
}

void Player::SpeedChangeInput(Vector3& inputDir)
{
    // 'I' or 'K' でブースト/ブレーキ
    // 片方入力中の時もう片方の入力を受け付けないか確認->NS2スタフォ
    bool pushBoost = Input::GetInstance()->PushKey(DIK_I) || Input::GetInstance()->PushButton(XINPUT_GAMEPAD_A);
    bool pushBrake = Input::GetInstance()->PushKey(DIK_K) || Input::GetInstance()->PushButton(XINPUT_GAMEPAD_B);

    bool hasInput = (pushBoost != pushBrake);

    if (hasInput) {
        if (!isSpeedChangeSE_) {
            SoundManager::GetInstance()->Play("playerBoost");
            isSpeedChangeSE_ = true;
        }

        if (!isSpeedChange_) {
            // クールタイム完了済みなら発動開始
            if (speedChangeCoolTimer_ <= 0.0f) {
                SpeedChangeInitialize();
                speedChangeDir_ = pushBoost ? 1 : -1;
            }
        }

        // 発動中（ゲージ残量あり）であればZ軸方向へ入力を反映し続ける
        if (isSpeedChange_) {
            speedChangeDir_ = pushBoost ? 1 : -1;
            inputDir.z += pushBoost ? 1.0f : -1.0f;
        }
    } else {
        SoundManager::GetInstance()->Stop("playerBoost");
        isSpeedChangeSE_ = false;

        // 途中でボタンを離した場合は即座に解除し、使用した時間分のクールタイムのみ課す
        if (isSpeedChange_) {
            isSpeedChange_ = false;
            speedChangeDir_ = 0;
            float usedTime = status_.speedChangeTimer - speedChangeTimer_;
            speedChangeCoolTimer_ = std::clamp(usedTime, 0.0f, status_.speedChangeCoolTimer);
            speedChangeTimer_ = 0.0f;
        }
    }

    SpeedChangeUpdate();
}

void Player::MoveUpdate()
{
    prePos_ = transform_.translate;
    float deltaTime = SceneManager::GetInstance()->GetDeltaTime();
    idleTimer_ += deltaTime;

    Vector3 inputDir = { 0, 0, 0 };

    // 押した方向でベクトル変更
    if (Input::GetInstance()->PushKey(DIK_A)) {
        inputDir.x -= 1.0f;
    }
    if (Input::GetInstance()->PushKey(DIK_D)) {
        inputDir.x += 1.0f;
    }
    if (Input::GetInstance()->PushKey(DIK_W)) {
        inputDir.y += 1.0f;
    }
    if (Input::GetInstance()->PushKey(DIK_S)) {
        inputDir.y -= 1.0f;
    }

    // ブースト/ブレーキ入力
    SpeedChangeInput(inputDir);

#ifdef USE_IMGUI
    // チートコード(一発即発状態にする)
    if (Input::GetInstance()->PushKey(DIK_X)) {
        hp_ = 100;
    }
#endif // DEBUG

    // コントローラー
    if (Input::GetInstance()->IsControllerConnected()) {
        Vector2 leftStick = Input::GetInstance()->GetLeftStick();
        inputDir.x += leftStick.x;
        inputDir.y += leftStick.y;
    }

    // 正規化
    float length = std::sqrt(inputDir.x * inputDir.x + inputDir.y * inputDir.y);
    if (length > 1.0f) {
        inputDir.x /= length;
        inputDir.y /= length;
        length = 1.0f;
    }

    lastDir_ = inputDir;

    // J/L又はLB/RBで高速旋回
    bool isLB = Input::GetInstance()->PushKey(DIK_J) || Input::GetInstance()->PushButton(XINPUT_GAMEPAD_LEFT_SHOULDER);
    bool isRB = Input::GetInstance()->PushKey(DIK_L) || Input::GetInstance()->PushButton(XINPUT_GAMEPAD_RIGHT_SHOULDER);
    bool isShift = (isLB != isRB);

    // 傾けたときの乗算をなくす(導入するとしても左に傾けるなら左旋回限定に変更)
    float currentAccel = status_.acceleration; // 加速度
    float currentMaxSpeed = status_.characterSpeed; // 速度

    // 指定方向に加速
    velocity_.x += inputDir.x * currentAccel;
    velocity_.y += inputDir.y * currentAccel;

    // 摩擦による減速
    velocity_.x *= status_.friction;
    velocity_.y *= status_.friction;

    // 最高速の制限
    float speed = velocity_.x * velocity_.x + velocity_.y * velocity_.y;
    if (speed > currentMaxSpeed * currentMaxSpeed) {
        float currentSpeed = std::sqrt(speed);
        velocity_.x = (velocity_.x / currentSpeed) * currentMaxSpeed;
        velocity_.y = (velocity_.y / currentSpeed) * currentMaxSpeed;
    }

    // 計算結果を代入
    localPos_.x += velocity_.x;
    localPos_.y += velocity_.y;
    // オーバーしていたら戻す
    localPos_.x = std::clamp(localPos_.x, -moveLimitX_, moveLimitX_);
    localPos_.y = std::clamp(localPos_.y, -moveLimitY_, moveLimitY_);

    // レール座標を加算
    basetransform_.translate.x = railBasePos_.x + localPos_.x;
    basetransform_.translate.y = railBasePos_.y + localPos_.y;
    basetransform_.translate.z = railBasePos_.z;

    RotateUpdate(isLB, isRB, isShift, deltaTime, length);
    RollingUpdate();
}

void Player::RotateUpdate(bool isLB, bool isRB, bool isShift, float deltaTime, float length)
{
    // ローリング時の挙動
    if (isRolling_) {
        float lerpSpeed = 12.0f;
        float t = 1.0f - std::exp(-lerpSpeed * deltaTime);
        basetransform_.rotate.x += (0.0f - basetransform_.rotate.x) * t;
        basetransform_.rotate.y += (0.0f - basetransform_.rotate.y) * t;
        basetransform_.rotate.z += (0.0f - basetransform_.rotate.z) * t;
        transform_.translate = basetransform_.translate;
        return;
    }

    float maxTheoreticalSpeed = status_.acceleration / (1.0f - status_.friction);

    // 機体の回転量
    float ratioX = std::clamp(velocity_.x / maxTheoreticalSpeed, -1.0f, 1.0f);
    float ratioY = std::clamp(velocity_.y / maxTheoreticalSpeed, -1.0f, 1.0f);

    float rollRatio = ratioX;
    if (isLB && !isRB) {
        rollRatio = -1.0f; // 左傾き
    } else if (isRB && !isLB) {
        rollRatio = 1.0f; // 右傾き
    }

    float targetPitchX = -ratioY * status_.maxPitchAngle; // Pitch (X軸回転 : 上下)
    float targetYawY = 0.0f; // Yaw   (Y軸回転 : 左右)
    float targetRollZ = 0.0f; // Roll  (Z軸回転 : ロール(傾き))

    // シフト(J/L または LB/RB)を押している場合ロールを90°傾ける
    if (isShift) {
        targetYawY = (rollRatio * status_.maxYawAngle) * status_.shiftYawFactor;
        targetRollZ = -rollRatio * status_.maxRollShift;
    } else {
        targetYawY = rollRatio * status_.maxYawAngle;
        targetRollZ = -rollRatio * status_.maxRollNormal;
    }

    Vector3 targetRotateXYZ = ConvertZXYToXYZ(targetRollZ, targetPitchX, targetYawY);

    // 補間処理 (フレームレート非依存)
    float lerpSpeed = 8.0f;
    float t = 1.0f - std::exp(-lerpSpeed * deltaTime);

    basetransform_.rotate.x += (targetRotateXYZ.x - basetransform_.rotate.x) * t;
    basetransform_.rotate.y += (targetRotateXYZ.y - basetransform_.rotate.y) * t;
    basetransform_.rotate.z += (targetRotateXYZ.z - basetransform_.rotate.z) * t;

    // 揺れの計算(操作していない時のみ)
    HoverUpdate(length);
}

void Player::HoverUpdate(float length)
{
    if (length != 0.0f) {
        // 移動中は揺れを適用せず、ベースの座標・回転をそのまま適用
        transform_.translate = basetransform_.translate;
        transform_.rotate = basetransform_.rotate;
        return;
    }

    // 揺れを含む座標系
    float hoverY = std::sin(idleTimer_ * status_.hoverSpeed) * status_.hoverAmount;
    transform_.translate = basetransform_.translate;
    transform_.translate.y += hoverY;

    // 揺れ込みの回転角
    float swayZ = std::sin(idleTimer_ * status_.swaySpeed) * status_.swayAmountZ;
    float swayX = std::cos(idleTimer_ * status_.swaySpeed * 0.7f) * status_.swayAmountX;

    transform_.rotate.z = basetransform_.rotate.z + swayZ;
    transform_.rotate.x = basetransform_.rotate.x + swayX;

    transform_.rotate.y = basetransform_.rotate.y;
}

void Player::SearchBreakObjectLockon(const MyEngine::Vector3& forwardDir, float& maxDot, uint32_t& outId, int& outIndex, LockonTargetType& outType) const
{
    if (stageObjectManager_ == nullptr) {
        return;
    }

    for (const auto& obj : stageObjectManager_->GetstageObjects()) {
        uint32_t id = obj->GetId();
        // IDとクラス名("breakObject")から座標を取得。breakObject以外や死亡済みならcontinue
        auto posOpt = stageObjectManager_->GetPositionById(id, "breakObject");
        if (!posOpt.has_value()) {
            continue;
        }

        Vector3 targetPos = posOpt.value();
        Vector3 toObj = {
            targetPos.x - basetransform_.translate.x,
            targetPos.y - basetransform_.translate.y,
            targetPos.z - basetransform_.translate.z
        };

        float dist = std::sqrt(toObj.x * toObj.x + toObj.y * toObj.y + toObj.z * toObj.z);
        if (dist > status_.chargeReticleDist || dist <= 0.0f) {
            continue;
        }

        toObj.x /= dist;
        toObj.y /= dist;
        toObj.z /= dist;

        float dot = forwardDir.x * toObj.x + forwardDir.y * toObj.y + forwardDir.z * toObj.z;
        if (dot > maxDot) {
            maxDot = dot;
            outId = id;
            outIndex = 0;
            outType = LockonTargetType::kBreakObject;
        }
    }
}

void Player::SearchEnemyLockon(const MyEngine::Vector3& forwardDir, float& maxDot, uint32_t& outId, int& outIndex, LockonTargetType& outType) const
{
    if (enemyManager_ == nullptr) {
        return;
    }

    for (const auto& enemy : enemyManager_->GetEnemyes()) {
        if (!enemy->GetIsAvile()) {
            continue; // 死んでいるやつはスルー
        }

        std::vector<Vector3> targetPositions = enemy->GetTargetPositions();
        for (int i = 0; i < static_cast<int>(targetPositions.size()); ++i) {
            Vector3 toEnemy = {
                targetPositions[i].x - basetransform_.translate.x,
                targetPositions[i].y - basetransform_.translate.y,
                targetPositions[i].z - basetransform_.translate.z
            };

            float dist = std::sqrt(toEnemy.x * toEnemy.x + toEnemy.y * toEnemy.y + toEnemy.z * toEnemy.z);
            if (dist > status_.chargeReticleDist || dist <= 0.0f) {
                continue;
            }

            toEnemy.x /= dist;
            toEnemy.y /= dist;
            toEnemy.z /= dist;

            // 内積で近い敵を探す
            float dot = forwardDir.x * toEnemy.x + forwardDir.y * toEnemy.y + forwardDir.z * toEnemy.z;
            if (dot > maxDot) {
                maxDot = dot;
                outId = enemy->GetId();
                outIndex = i; // 対象のパーツ番号を保存
                outType = LockonTargetType::kEnemy;
            }
        }
    }
}

void Player::BulletUpdate()
{
    float deltaTime = SceneManager::GetInstance()->GetDeltaTime();

    // 前方ベクトル
    Vector3 forwardDir = GetForwardDirection(basetransform_.rotate);

    // ベクトルの正規化
    float len = std::sqrt(forwardDir.x * forwardDir.x + forwardDir.y * forwardDir.y + forwardDir.z * forwardDir.z);
    if (len > 0.0f) {
        forwardDir.x /= len;
        forwardDir.y /= len;
        forwardDir.z /= len;
    }

    bool isChargePushed = Input::GetInstance()->PushKey(DIK_SPACE) || (Input::GetInstance()->GetRightTrigger() > kTriggerThreshold);
    bool isJustReleased = (!isChargePushed && wasFirePushed_);
    bool isTriggered = (isChargePushed && !wasFirePushed_);

    if (isChargePushed) {
        if (!isChargeSE_) {
            SoundManager::GetInstance()->Play("bulletCharge", 1.0f);
            isChargeSE_ = true;
        }
        if (isTriggered) {
            buttonHoldTimer_ = 0.0f;

            // ローリング相殺成功していた場合は即チャージショット発射可能に
            if (hasInstantCharge_) {
                isChargeMode_ = true;
                lookOnChargeTimer_ = 1.0f;
                hasInstantCharge_ = false;
            }
        } else {
            buttonHoldTimer_ += deltaTime;
        }

        // 0.25秒以上の長押しを検知したら連射を止める
        if (!isChargeMode_ && buttonHoldTimer_ >= kChargeThresholdTime) {
            isChargeMode_ = true;
            firingDuration_ = 0.0f;
            firingInterval_ = 0.0f;
            lookOnChargeTimer_ = std::max(lookOnChargeTimer_, buttonHoldTimer_);
        } else if (isChargeMode_) {
            // チャージ加算
            lookOnChargeTimer_ += deltaTime;
        }
    } else {
        SoundManager::GetInstance()->Stop("bulletCharge");
        isChargeSE_ = false;
    }

    if (isChargeMode_) {
        // ロックオン検索
        lockonTargetId_ = 0;
        lockonTargetType_ = LockonTargetType::kNone;

        uint32_t bestCandidateId = 0;
        int bestCandidateIndex = 0;
        LockonTargetType bestCandidateType = LockonTargetType::kNone;
        float maxDot = status_.lockonAngleThreshold;

        // 破壊可能オブジェクトのロックオン検索
        SearchBreakObjectLockon(forwardDir, maxDot, bestCandidateId, bestCandidateIndex, bestCandidateType);
        // 敵のロックオン検索
        SearchEnemyLockon(forwardDir, maxDot, bestCandidateId, bestCandidateIndex, bestCandidateType);

        // ロックオン対象の更新
        if (bestCandidateId != 0) {
            keepLookOnId_ = bestCandidateId;
            keepLookOnIndex_ = bestCandidateIndex;
            keepLookOnType_ = bestCandidateType;
            lockonTargetId_ = bestCandidateId;
            lockonTargetIndex_ = bestCandidateIndex;
            lockonTargetType_ = bestCandidateType;
        } else {
            lockonTargetId_ = keepLookOnId_;
            lockonTargetIndex_ = keepLookOnIndex_;
            lockonTargetType_ = keepLookOnType_;
        }

        BulletCharge();
    }

    if (isJustReleased) {
        if (isChargeMode_) {
            auto playerbullet = std::make_unique<PlayerBullet>();
            playerbullet->Initialize(camera_, basetransform_.translate, basetransform_.rotate);

            // チャージショット扱い
            if (lookOnChargeTimer_ >= status_.chargeTime) {
                playerbullet->SetIsChargeBullet(true);
                if (lockonTargetId_ != 0) {
                    if (lockonTargetType_ == LockonTargetType::kEnemy) {
                        playerbullet->SetTarget(lockonTargetId_, lockonTargetIndex_, enemyManager_);
                    } else if (lockonTargetType_ == LockonTargetType::kBreakObject) {
                        playerbullet->SetObjectTarget(lockonTargetId_, stageObjectManager_);
                    }
                }
            }

            playerBullets_.push_back(std::move(playerbullet));

            // チャージのリセット
            isChargeMode_ = false;
            lookOnChargeTimer_ = 0.0f;
            lockonTargetId_ = 0;
            keepLookOnId_ = 0;
            lockonTargetType_ = LockonTargetType::kNone;
            keepLookOnType_ = LockonTargetType::kNone;
            isChargeLocked_ = false;
        } else {
            // チャージ未達で通常弾に変更
            bool wasInRapidFire = (firingDuration_ > 0.0f);
            firingDuration_ = kFiringDuration;

            if (!wasInRapidFire) {
                // 新規に連射モードへ入った瞬間は即座に1発目を撃ち、次弾までの間隔をセット
                auto playerbullet = std::make_unique<PlayerBullet>();
                playerbullet->Initialize(camera_, basetransform_.translate, basetransform_.rotate);
                playerBullets_.push_back(std::move(playerbullet));
                firingInterval_ = kFiringInterval;
            }
        }
        buttonHoldTimer_ = 0.0f;
    } else if (!isChargeMode_ && firingDuration_ > 0.0f) {
        // 押しまくらなくても良いように一定間隔で射撃
        firingDuration_ -= deltaTime;
        firingInterval_ -= deltaTime;

        if (firingInterval_ <= 0.0f) {
            auto playerbullet = std::make_unique<PlayerBullet>();
            playerbullet->Initialize(camera_, basetransform_.translate, basetransform_.rotate);
            playerBullets_.push_back(std::move(playerbullet));
            firingInterval_ += kFiringInterval; // 余剰時間を繰り越して間隔精度を保つ
        }

        if (firingDuration_ <= 0.0f) {
            firingDuration_ = 0.0f;
            firingInterval_ = 0.0f;
        }
    }

    wasFirePushed_ = isChargePushed;

    for (auto& bullet_ : playerBullets_) {
        bullet_->Update(deltaTime);
    }

    std::erase_if(playerBullets_, [](const std::unique_ptr<PlayerBullet>& bullet) {
        return bullet->IsDead();
    });
}

void Player::BulletCharge()
{
    if (keepLookOnId_ != 0) {
        BulletChargeUpdate();
    } else {
        isChargeLocked_ = false;
    }

    // イージングもどき
    if (isChargeLocked_) {
        float denom = (status_.chargeTime > 0.0f) ? status_.chargeTime : 1.0f;
        chargeProgress_ = std::clamp(lookOnChargeTimer_ / denom, 0.0f, 1.0f);
    } else {
        chargeProgress_ = 0.0f;
    }
}

void Player::BulletChargeUpdate()
{
    if (keepLookOnType_ == LockonTargetType::kEnemy && enemyManager_ != nullptr) {
        BaseEnemy* target = enemyManager_->GetEnemyById(keepLookOnId_);
        if (target != nullptr && target->GetIsAvile()) {
            std::vector<Vector3> targetPositions = target->GetTargetPositions();
            lockonTargetWorldPos_ = target->GetTranslate();
            if (keepLookOnIndex_ >= 0 && keepLookOnIndex_ < static_cast<int>(targetPositions.size())) {
                lockonTargetWorldPos_ = targetPositions[keepLookOnIndex_];
            }
            isChargeLocked_ = true;
        } else {
            isChargeLocked_ = false;
            keepLookOnId_ = 0;
            lockonTargetId_ = 0;
            keepLookOnType_ = LockonTargetType::kNone;
            lockonTargetType_ = LockonTargetType::kNone;
        }
    } else if (keepLookOnType_ == LockonTargetType::kBreakObject && stageObjectManager_ != nullptr) {
        auto posOpt = stageObjectManager_->GetPositionById(keepLookOnId_, "breakObject");
        if (posOpt.has_value()) {
            lockonTargetWorldPos_ = posOpt.value();
            isChargeLocked_ = true;
        } else {
            isChargeLocked_ = false;
            keepLookOnId_ = 0;
            lockonTargetId_ = 0;
            keepLookOnType_ = LockonTargetType::kNone;
            lockonTargetType_ = LockonTargetType::kNone;
        }
    } else {
        isChargeLocked_ = false;
    }
}

PlayerHudViewData Player::GetHudViewData() const
{
    Vector3 forwardDir = Normalize(GetForwardDirection(basetransform_.rotate));

    PlayerHudViewData data;
    data.hp = hp_;
    data.maxHp = status_.maxHp;

    data.isSpeedChange = isSpeedChange_;
    data.speedChangeTimer = speedChangeTimer_;
    data.speedChangeMaxTimer = status_.speedChangeTimer;
    data.speedChangeCoolTimer = speedChangeCoolTimer_;
    data.speedChangeMaxCoolTimer = status_.speedChangeCoolTimer;

    data.shortReticleWorldPos = basetransform_.translate + (forwardDir * status_.shortReticleDist);
    data.longReticleWorldPos = basetransform_.translate + (forwardDir * status_.longReticleDist);

    data.isChargeLocked = isChargeLocked_;
    data.lockonTargetWorldPos = lockonTargetWorldPos_;
    data.chargeProgress = chargeProgress_;
    return data;
}

AllOBB Player::GetAllOBB() const
{
    OBB obb;
    obb.size = {
        status_.modelExtents.x * basetransform_.scale.x,
        status_.modelExtents.y * basetransform_.scale.y,
        status_.modelExtents.z * basetransform_.scale.z
    };

    obb.center = basetransform_.translate;

    const Vector3& collisionRotate = isRolling_ ? transform_.rotate : basetransform_.rotate;

    Matrix4x4 rotX = MakeRotateXMatrix(collisionRotate.x);
    Matrix4x4 rotY = MakeRotateYMatrix(collisionRotate.y);
    Matrix4x4 rotZ = MakeRotateZMatrix(collisionRotate.z);
    Matrix4x4 rotMat = Multiply(rotX, Multiply(rotY, rotZ));

    obb.orientations[0] = Normalize({ rotMat.m[0][0], rotMat.m[0][1], rotMat.m[0][2] });
    obb.orientations[1] = Normalize({ rotMat.m[1][0], rotMat.m[1][1], rotMat.m[1][2] });
    obb.orientations[2] = Normalize({ rotMat.m[2][0], rotMat.m[2][1], rotMat.m[2][2] });

    AllOBB compound;
    compound.wholeBox = obb;
    compound.dividBoxes.push_back(obb);
    return compound;
}

void Player::ColliderUpdate(Collider* other)
{
    AllAABB otherAllAABB = other->GetAllAABB();
    // トンネル形状のボックスもあるので厳密な当たり判定
    for (const auto& otherBox : otherAllAABB.dividBoxes) {
        AABB myBox = this->GetAllAABB().wholeBox; // プレイヤーは全体の範囲

        bool isIntersect = (myBox.min.x < otherBox.max.x && myBox.max.x > otherBox.min.x) && (myBox.min.y < otherBox.max.y && myBox.max.y > otherBox.min.y) && (myBox.min.z < otherBox.max.z && myBox.max.z > otherBox.min.z);
        if (!isIntersect) {
            continue; // 関係のないパーツは処理しない
        }

        float overlapX_left = myBox.max.x - otherBox.min.x;
        float overlapX_right = otherBox.max.x - myBox.min.x;
        float overlapY_bottom = myBox.max.y - otherBox.min.y;
        float overlapY_top = otherBox.max.y - myBox.min.y;

        // めり込んでいる中の最小値を求める
        float overlapX = (overlapX_left < overlapX_right) ? overlapX_left : -overlapX_right;
        float overlapY = (overlapY_bottom < overlapY_top) ? overlapY_bottom : -overlapY_top;

        // x,yの最小値から小さい方に押し出す(もしかしたらxオンリーに修正するかも?)
        Vector3 prePos = localPos_; // 押し出し前の座標
        if (std::abs(overlapX) < std::abs(overlapY)) {
            localPos_.x -= overlapX;
            velocity_.x = 0.0f;
        } else {
            localPos_.y -= overlapY;
            velocity_.y = 0.0f;
        }

        float clampedX = std::clamp(localPos_.x, -moveLimitX_, moveLimitX_);
        float clampedY = std::clamp(localPos_.y, -moveLimitY_, moveLimitY_);

        // 押し出し位置がレール範囲外なら
        if (clampedX != localPos_.x || clampedY != localPos_.y) {
            localPos_ = prePos; // 押し出し処理をしない
        } else {
            // 補正した座標を即座にワールド座標系に反映させる
            basetransform_.translate.x = railBasePos_.x + localPos_.x;
            basetransform_.translate.y = railBasePos_.y + localPos_.y;
        }
    }
}

void Player::ExplosionInitialize()
{
    explosionParticle_->NewParticle(basetransform_);
    SoundManager::GetInstance()->Play("bossDead");
}

void Player::UpdateExplosion()
{
    blackSmokeParticle_->NewParticle(basetransform_);

    float deltaTime = SceneManager::GetInstance()->GetDeltaTime();
    for (auto& bullet : playerBullets_) {
        bullet->Update(deltaTime);
    }
    std::erase_if(playerBullets_, [](const std::unique_ptr<PlayerBullet>& bullet) {
        return bullet->IsDead();
    });
}

void Player::RollingInitialize(float direction)
{
    isRolling_ = true;
    rollingDirection_ = direction; // -1.0f: 左, +1.0f: 右
    rollingTimer_ = status_.rollingTimer;

    leftFirstInput_ = false;
    rightFirstInput_ = false;
    inputReceptionHours_ = 0.0f;
}

void Player::RollingUpdate()
{
    // 入力受け付け
    float deltaTime = SceneManager::GetInstance()->GetDeltaTime();

    // 同時発動しない
    if (leftFirstInput_ || rightFirstInput_) {
        inputReceptionHours_ -= deltaTime;

        if (inputReceptionHours_ <= 0.0f) {
            leftFirstInput_ = false;
            rightFirstInput_ = false;
        }
    }

    // クールタイム消費まで再度使えない
    if (rollingCoolTimer_ > 0.0f) {
        rollingCoolTimer_ -= deltaTime;
    }
    if (!isRolling_ && rollingCoolTimer_ <= 0.0f) {
        RollingInput();
    }

    // ローリング処理
    if (isRolling_) {
        float progress = 1.0f - std::clamp(rollingTimer_ / status_.rollingTimer, 0.0f, 1.0f);
        float easeT = EaseOutCubic(progress);

        // 2回転する
        constexpr float RollingRotate = static_cast<float>(std::numbers::pi * 4.0f);

        // ローリング中は旋回の回転を代入しナス(オイラー角を代入しているから入れても変な向きにはならないはずけど)
        float currentRollZ = -rollingDirection_ * RollingRotate * easeT;

        transform_.translate = basetransform_.translate;
        transform_.rotate = basetransform_.rotate;
        transform_.rotate.z += currentRollZ;

        rollingTimer_ -= deltaTime;
        if (rollingTimer_ <= 0.0f) {
            isRolling_ = false;
            rollingDirection_ = 0.0f;
            rollingCoolTimer_ = status_.rollingCoolTimer;
            transform_.rotate = basetransform_.rotate;
        }
    }
}

void Player::RollingInput()
{
    bool triggerLeft = Input::GetInstance()->TriggerKey(DIK_J) || Input::GetInstance()->TriggerButton(XINPUT_GAMEPAD_LEFT_SHOULDER);
    bool triggerRight = Input::GetInstance()->TriggerKey(DIK_L) || Input::GetInstance()->TriggerButton(XINPUT_GAMEPAD_RIGHT_SHOULDER);

    // 左右同時押しはダブルタップとして扱わない
    if (triggerLeft && triggerRight) {
        leftFirstInput_ = false;
        rightFirstInput_ = false;
        return;
    }

    // 左ローリング（J または LB を2回押し）
    if (triggerLeft) {
        if (leftFirstInput_ && inputReceptionHours_ > 0.0f) {
            RollingInitialize(-1.0f); // 左回転発動
        } else {
            leftFirstInput_ = true;
            rightFirstInput_ = false;
            inputReceptionHours_ = status_.inputReceptionHours;
        }
    }

    // 右ローリング（L または RB を2回押し）
    if (triggerRight) {
        if (rightFirstInput_ && inputReceptionHours_ > 0.0f) {
            RollingInitialize(1.0f); // 右回転発動
        } else {
            rightFirstInput_ = true;
            leftFirstInput_ = false;
            inputReceptionHours_ = status_.inputReceptionHours;
        }
    }
}
