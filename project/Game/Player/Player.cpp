#define NOMINMAX

#include "Player.h"
#include <algorithm>
#include <cmath>
#include <numbers>

#include "../../Engine/3d/CameraManager.h"
#include "../../Engine/3d/ModelManager.h"
#include "../../Engine/3d/Object3d.h"
#include "../../Engine/base/Math.h"
#include "../../Engine/base/TextureManager.h"
#include "../../Engine/io/Input.h"
#include "../../Engine/scene/SceneManager.h"

#include "../Enemy/EnemyManager.h"
#include "../Enemy/base/baseEnemy.h"
#include "../Enemy/base/baseEnemyBullet.h"

#include "../../Engine/base/WinApp.h"
#include "PlayerBullet.h"

#include "../../Engine/base/WinApp.h"
#include "../Loder/PlayerStausLoader.h"
#include <cstdlib>
#include <utility>

void Player::Initialize()
{
    ModelManager::GetInstance()->LoadModel("player/Player.obj");

    camera_ = CameraManager::GetInstance()->GetActiveCamera();

    playerObject3d = std::make_unique<Object3d>();
    playerObject3d->Initialize();

    playerModel = std::make_unique<Model>();
    playerModel->Initialize("resources/player", "Player.obj");
    playerObject3d->SetModel(playerModel.get());
    playerObject3d->SetScale(basetransform_.scale);

    ShortReticleSprite = std::make_unique<Sprite>();
    ShortReticleSprite->Initialize("resources/player/playerReticle.png");
    ShortReticleSprite->SetAnchorPoint(Vector2(0.5f, 0.5f));
    ShortReticleSprite->SetSize({ 64.0f, 64.0f }); // 近距離用サイズ調整
    ShortReticleSprite->SetColor(Vector4(1.0f, 1.0f, 1.0f, 0.6f));

    LongReticleSprite = std::make_unique<Sprite>();
    LongReticleSprite->Initialize("resources/player/playerReticle.png");
    LongReticleSprite->SetAnchorPoint(Vector2(0.5f, 0.5f));
    LongReticleSprite->SetSize({ 48.0f, 48.0f }); // 長距離用サイズ調整

    ChargeReticleSprite = std::make_unique<Sprite>();
    ChargeReticleSprite->Initialize("resources/player/ChargeReticle.png");
    ChargeReticleSprite->SetAnchorPoint(Vector2(0.5f, 0.5f));

    PlayerMaxHpUI = std::make_unique<Sprite>();
    PlayerMaxHpUI->Initialize("resources/player/playerHpUI2.png");
    PlayerMaxHpUI->SetPosition(Vector2(WinApp::KClientWidth / 1280.0f, WinApp::KClientHeight / 720.0f * 12.0f));

    PlayerHpUI = std::make_unique<Sprite>();
    PlayerHpUI->Initialize("resources/player/playerHpUI3.png");
    PlayerHpUI->SetPosition(Vector2(WinApp::KClientWidth / 1280.0f, WinApp::KClientHeight / 720.0f * 12.0f));

    playerBoostFrameUI_ = std::make_unique<Sprite>();
    playerBoostFrameUI_->Initialize("resources/player/playerBoostFrame.png");
    playerBoostFrameUI_->SetPosition(Vector2(WinApp::KClientWidth / 1280.0f, WinApp::KClientHeight / 720.0f * 48.0f));

    playerBoostGaugeUI_ = std::make_unique<Sprite>();
    playerBoostGaugeUI_->Initialize("resources/player/playerBoostGauge.png");
    playerBoostGaugeUI_->SetPosition(Vector2(WinApp::KClientWidth / 1280.0f, WinApp::KClientHeight / 720.0f * 48.0f));

    playerHpWindowUI_ = std::make_unique<Sprite>();
    playerHpWindowUI_->Initialize("resources/player/playerHpWindowUI.png");
    playerHpWindowUI_->SetPosition(Vector2(WinApp::KClientWidth / 1280.0f, WinApp::KClientHeight / 720.0f));

    playerPowerUnitLaser_ = std::make_unique<PlayerPowerUnitLaser>();
    playerPowerUnitLaser_->Initialize();

    blackSmokeParticle_ = std::make_unique<blackSmokeParticle>();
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

void Player::SetisClear(bool num)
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
        playerPowerUnitLaser_->NewParticle(PrePos_, transform_, status_.powerUnitPos);
    }
}

void Player::Draw()
{
    if (!currentState_ || currentState_->ShouldDrawModel()) {
        playerObject3d->Draw();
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

void Player::SpritDraw()
{
    if (currentState_ && !currentState_->ShouldDrawHud()) {
        return;
    }

    playerHpWindowUI_->Draw();

    PlayerMaxHpUI->Draw();
    PlayerHpUI->Draw();

    playerBoostFrameUI_->Draw();
    playerBoostGaugeUI_->Draw();

    if (isChargeLocked_) {
        ChargeReticleSprite->Draw();
    }

    ShortReticleSprite->Draw();
    LongReticleSprite->Draw();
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
        playerModel->SetMaterialColor(Vector4(1.0f, 1.0f, 1.0f, 0.5f));
    } else {
        playerModel->SetMaterialColor(Vector4(1.0f, 1.0f, 1.0f, 1.0f));
    }
}

void Player::ResetMaterialColor()
{
    if (playerModel) {
        playerModel->SetMaterialColor(Vector4(1.0f, 1.0f, 1.0f, 1.0f));
    }
}

void Player::ExecuteIntroStep(float progress)
{
    PrePos_ = basetransform_.translate;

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
    ReticleUpdate();

    playerPowerUnitLaser_->NewParticle(PrePos_, transform_, status_.powerUnitPos);

    playerObject3d->SetTranslate(transform_.translate);
    playerObject3d->SetRotate(transform_.rotate);
    playerObject3d->Update();
    UIUpdate();
}

void Player::ExecuteActiveControlStep(float deltaTime)
{
    (void)deltaTime;
    MoveUpdate();
    BulletUpdate();
    ReticleUpdate();
}

void Player::ExecuteCommonAliveStep(float deltaTime)
{
    (void)deltaTime;
    playerPowerUnitLaser_->NewParticle(PrePos_, transform_, status_.powerUnitPos);

    playerObject3d->SetTranslate(transform_.translate);
    playerObject3d->SetRotate(transform_.rotate);

    playerObject3d->Update();
    playerObject3d->DrawImGui("Player");

    UIUpdate();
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

    playerObject3d->SetTranslate(transform_.translate);
    playerObject3d->SetRotate(transform_.rotate);
    playerObject3d->Update();
}

void Player::HandleActiveCollision(Collider* other)
{
    if (other->GetCollisionGroup() == CollisionGroup::kEnemyBullet || other->GetCollisionGroup() == CollisionGroup::kEnemy) {

        // ローリング中に被弾(無効化)した場合、即時チャージ権利を付与してダメージ無効
        if (isRolling) {
            if (!hasInstantCharge_) {
                hasInstantCharge_ = true;
                // 残像代わりのパーティクル
            }
            return;
        }

        hp_ -= other->GetDamage();

        if (hp_ <= 0) {
            ChangeState(std::make_unique<PlayerDeadState>());
            return;
        }

        ChangeState(std::make_unique<PlayerInvincibleState>());
    } else if (other->GetCollisionGroup() == CollisionGroup::kStageObject) {
        hp_ -= other->GetDamage();

        if (hp_ <= 0) {

            isSpeedChange = false;
            speedChangeDir_ = 0;
            ChangeState(std::make_unique<PlayerExplosionState>());
            return;
        }

        ColliderUpdate(other);
        ChangeState(std::make_unique<PlayerInvincibleState>());
    }
}

void Player::DeadInitialize()
{
    ExplosionTimer = kExplosionTimer;
    isSpeedChange = false;

    deadAngularVelocity_.x = 3.0f;
    deadAngularVelocity_.y = 2.0f;
    deadAngularVelocity_.z = 5.0f;

    velocity_.z = status_.characterSpeed * 0.8f;
    velocity_.y = 0.0f;
}

bool Player::UpdateDeadStep(float deltaTime)
{
    ExplosionTimer -= deltaTime;
    if (ExplosionTimer <= 0.0f) {
        return true; // 爆発ステートへ遷移する合図
    }

    constexpr float kGravity = 15.0f;
    velocity_.y -= kGravity * deltaTime;

    localPos_.x += (lastDir.x * status_.acceleration + velocity_.x) * 0.5f;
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
    isSpeedChange = true;
    speedChangeTimer = status_.speedChangeTimer;
}

void Player::SpeedChangeUpdate()
{
    float deltaTime = SceneManager::GetInstance()->GetDeltaTime();

    // ブースト入力中なら
    if (isSpeedChange) {
        speedChangeTimer -= deltaTime;
        if (speedChangeTimer <= 0.0f) {
            isSpeedChange = false;
            // 最後まで使い切ったのならフルのクールタイム
            speedChangeCoolTimer = status_.speedChangeCoolTimer;
        }
    } else {
        // ブースト未入力なら
        if (speedChangeCoolTimer > 0.0f) {
            speedChangeCoolTimer -= deltaTime;
            if (speedChangeCoolTimer < 0.0f) {
                speedChangeCoolTimer = 0.0f;
            }
        }

        // 最後まで使用していない場合
        // 残り時間分短縮
        if (speedChangeTimer > 0.0f) {
            speedChangeCoolTimer = status_.speedChangeCoolTimer - speedChangeTimer;
            speedChangeTimer = 0.0f;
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
        if (!isSpeedChange) {
            // クールタイム完了済みなら発動開始
            if (speedChangeCoolTimer <= 0.0f) {
                SpeedChangeInitialize();
                speedChangeDir_ = pushBoost ? 1 : -1;
            }
        }

        // 発動中（ゲージ残量あり）であればZ軸方向へ入力を反映し続ける
        if (isSpeedChange) {
            speedChangeDir_ = pushBoost ? 1 : -1;
            inputDir.z += pushBoost ? 1.0f : -1.0f;
        }
    } else {
        // 途中でボタンを離した場合は即座に解除し、使用した時間分のクールタイムのみ課す
        if (isSpeedChange) {
            isSpeedChange = false;
            speedChangeDir_ = 0;
            float usedTime = status_.speedChangeTimer - speedChangeTimer;
            speedChangeCoolTimer = std::clamp(usedTime, 0.0f, status_.speedChangeCoolTimer);
            speedChangeTimer = 0.0f;
        }
    }

    SpeedChangeUpdate();
}

void Player::MoveUpdate()
{
    PrePos_ = transform_.translate;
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
        hp_ = 1;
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

    lastDir = inputDir;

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
    localPos_.x = std::clamp(localPos_.x, -status_.moveLimitX, status_.moveLimitX);
    localPos_.y = std::clamp(localPos_.y, -status_.moveLimitY, status_.moveLimitY);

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
    if (isRolling) {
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

void Player::ReticleUpdate()
{
    Vector3 forwardDir = GetForwardDirection(basetransform_.rotate);

    // ベクトルの正規化
    float len = std::sqrt(forwardDir.x * forwardDir.x + forwardDir.y * forwardDir.y + forwardDir.z * forwardDir.z);
    if (len > 0.0f) {
        forwardDir.x /= len;
        forwardDir.y /= len;
        forwardDir.z /= len;
    }

    Vector3 shortPos;
    shortPos.x = basetransform_.translate.x + (forwardDir.x * status_.shortReticleDist);
    shortPos.y = basetransform_.translate.y + (forwardDir.y * status_.shortReticleDist);
    shortPos.z = basetransform_.translate.z + (forwardDir.z * status_.shortReticleDist);

    Vector3 longPos;
    longPos.x = basetransform_.translate.x + (forwardDir.x * status_.longReticleDist);
    longPos.y = basetransform_.translate.y + (forwardDir.y * status_.longReticleDist);
    longPos.z = basetransform_.translate.z + (forwardDir.z * status_.longReticleDist);

    Vector2 shortScreenPos = WorldToScreen(shortPos, camera_);
    Vector2 longScreenPos = WorldToScreen(longPos, camera_);

    ShortReticleSprite->SetPosition(shortScreenPos);
    ShortReticleSprite->Update();

    LongReticleSprite->SetPosition(longScreenPos);
    LongReticleSprite->Update();
}

void Player::BulletUpdate()
{
    float deltaTime = SceneManager::GetInstance()->GetDeltaTime();

    // バクとる
    Vector3 forwardDir = GetForwardDirection(basetransform_.rotate);

    // ベクトルの正規化
    float len = std::sqrt(forwardDir.x * forwardDir.x + forwardDir.y * forwardDir.y + forwardDir.z * forwardDir.z);
    if (len > 0.0f) {
        forwardDir.x /= len;
        forwardDir.y /= len;
        forwardDir.z /= len;
    }

    bool isChargePushed = Input::GetInstance()->PushKey(DIK_SPACE) || (Input::GetInstance()->GetRightTrigger() > kTriggerThreshold);

    if (isChargePushed) {
        // チャージ
        chargeTimer_ += deltaTime;

        // 回避フラグが成立中なら
        if (hasInstantCharge_) {
            chargeTimer_ = 1.0f;
            hasInstantCharge_ = false;
        }

        lockonTargetId_ = 0;

        uint32_t bestCandidateId = 0;
        int bestCandidateIndex = 0;
        float maxDot = status_.lockonAngleThreshold;

        // エラー回避
        if (enemyManager_ != nullptr) {
            for (const auto& enemy : enemyManager_->GetEnemyes()) {
                if (!enemy->GetIsAvile_())
                    continue; // 死んでいるやつはする―

                std::vector<Vector3> targetPositions = enemy->GetTargetPositions();
                for (int i = 0; i < targetPositions.size(); ++i) {
                    // ベクトル
                    Vector3 toEnemy = {
                        targetPositions[i].x - basetransform_.translate.x,
                        targetPositions[i].y - basetransform_.translate.y,
                        targetPositions[i].z - basetransform_.translate.z
                    };

                    // 正規化

                    float dist = std::sqrt(toEnemy.x * toEnemy.x + toEnemy.y * toEnemy.y + toEnemy.z * toEnemy.z);
                    if (dist > status_.chargeReticleDist || dist <= 0.0f) {
                        continue;
                    }

                    toEnemy.x /= dist;
                    toEnemy.y /= dist;
                    toEnemy.z /= dist;

                    // 内積で近い敵を探し
                    float dot = forwardDir.x * toEnemy.x + forwardDir.y * toEnemy.y + forwardDir.z * toEnemy.z;
                    if (dot > maxDot) {
                        maxDot = dot;

                        bestCandidateId = enemy->GetId();
                        bestCandidateIndex = i; // 対象のパーツ番号を保存
                    }
                }
            }
        }

        // ロックオン対象の更新
        if (bestCandidateId != 0) {
            keepLookOnId_ = bestCandidateId;
            keepLookOnIndex_ = bestCandidateIndex;
            lockonTargetId_ = bestCandidateId;
            lockonTargetIndex_ = bestCandidateIndex;
        } else {
            lockonTargetId_ = keepLookOnId_;
            lockonTargetIndex_ = keepLookOnIndex_;
        }

        BulletCharge();
    } else {
        // チャージ時間が満たしているならちゃ―初
        if (chargeTimer_ >= status_.chargeTime) {
            auto playerbullet = std::make_unique<PlayerBullet>();
            playerbullet->Initialize(camera_, basetransform_.translate, basetransform_.rotate);
            playerbullet->SetisChargeBullet(true); // チャージショット扱い
            // ロックオン対象がいればセット
            if (lockonTargetId_ != 0) {
                playerbullet->SetTarget(lockonTargetId_, lockonTargetIndex_, enemyManager_);
            }
            playerBullets_.push_back(std::move(playerbullet));
            coolTime = status_.shotCoolTime;

        } else if (chargeTimer_ > 0.0f && coolTime <= 0.0f) {
            // チャージ時間未達なら通常化
            auto playerbullet = std::make_unique<PlayerBullet>();
            playerbullet->Initialize(camera_, basetransform_.translate, basetransform_.rotate);
            playerBullets_.push_back(std::move(playerbullet));
            coolTime = status_.shotCoolTime;
        }

        // リセット
        chargeTimer_ = 0.0f;
        lockonTargetId_ = 0;
        keepLookOnId_ = 0;
        isChargeLocked_ = false;
    }

    // クールタイム
    if (coolTime > 0.0f) {
        coolTime -= deltaTime;
    }

    for (auto& bullet_ : playerBullets_) {
        bullet_->Update(deltaTime);
    }

    std::erase_if(playerBullets_, [](const std::unique_ptr<PlayerBullet>& bullet) {
        return bullet->IsDead();
    });
}

void Player::BulletCharge()
{
    // ロックオンをした敵がいるか
    if (keepLookOnId_ != 0 && enemyManager_ != nullptr) {
        baseEnemy* target = enemyManager_->GetEnemyById(keepLookOnId_);

        // 対象が生きているなら
        if (target != nullptr && target->GetIsAvile_()) {
            std::vector<Vector3> targetPositions = target->GetTargetPositions();
            Vector3 pos = target->GetTranslate();
            if (keepLookOnIndex_ >= 0 && keepLookOnIndex_ < static_cast<int>(targetPositions.size())) {
                pos = targetPositions[keepLookOnIndex_];
            }

            Vector2 screenPos = WorldToScreen(pos, CameraManager::GetInstance()->GetActiveCamera());
            ChargeReticleSprite->SetPosition(screenPos);
            isChargeLocked_ = true;
        } else {

            isChargeLocked_ = false;
            keepLookOnId_ = 0;
            lockonTargetId_ = 0;
        }
    } else {

        isChargeLocked_ = false;
    }

    // イージングもどき
    if (isChargeLocked_) {
        float progress = hasInstantCharge_ ? 1.0f : (chargeTimer_ / status_.chargeTime);

        if (progress > 1.0f)
            progress = 1.0f; // t

        float easeT = progress * progress * progress; // EaseInCubic

        const float kStartScale = 1.5f;
        const float kEndScale = 1.0f;
        float currentScale = kStartScale + (kEndScale - kStartScale) * easeT;

        // 回転
        const float kMaxRotateZ = static_cast<float>(std::numbers::pi) * 2.0f;
        float currentRotateZ = (1.0f - easeT) * kMaxRotateZ;

        Vector2 baseSize = ChargeReticleSprite->GetextureSize();
        ChargeReticleSprite->SetSize({ baseSize.x * currentScale, baseSize.y * currentScale });
        ChargeReticleSprite->SetRotation(currentRotateZ);

        if (progress <= 0.15f) {
            ChargeReticleSprite->SetColor(Vector4(1.0f, 1.0f, 1.0f, 0.0f)); // 始めの10%は透明
        } else if (progress >= 1.0f) {
            ChargeReticleSprite->SetColor(Vector4(1.0f, 0.2f, 0.2f, 1.0f)); // チャージ完了時（赤）
        } else {
            ChargeReticleSprite->SetColor(Vector4(1.0f, 1.0f, 1.0f, 1.0f)); // チャージ中（白）
        }
    }

    ChargeReticleSprite->Update();
}

void Player::UIUpdate()
{
    // 体力
    float hpRate = static_cast<float>(hp_) / static_cast<float>(status_.maxHp);
    hpRate = std::clamp(hpRate, 0.0f, 1.0f);

    PlayerHpUI->SetGaugeRateRight(hpRate);

    PlayerMaxHpUI->Update();
    PlayerHpUI->Update();

    // ブーストゲージ
    float boostRate = 1.0f;

    // 使用中
    if (isSpeedChange) {
        boostRate = std::clamp(speedChangeTimer / status_.speedChangeTimer, 0.0f, 1.0f);

        playerBoostGaugeUI_->SetTexture("resources/player/playerBoostUsedGauge.png");

        // 使用中点滅する
        constexpr float kMinAlpha = 0.3f;
        constexpr float kMaxAlpha = 1.0f;
        float t = (std::sin(speedChangeTimer * 20.0f) + 1.0f) * 0.5f;
        float colorA = kMinAlpha + (kMaxAlpha - kMinAlpha) * t;
        playerBoostGaugeUI_->SetColor(Vector4(1.0f, 1.0f, 1.0f, colorA));
    } else {
        // リチャージか判別
        if (speedChangeCoolTimer > 0.01f) {
            boostRate = 1.0f - std::clamp(speedChangeCoolTimer / status_.speedChangeCoolTimer, 0.0f, 1.0f);

            playerBoostGaugeUI_->SetTexture("resources/player/playerBoostRechargeGauge.png");

            // 回復中点滅する
            constexpr float kMinAlpha = 0.5f;
            constexpr float kMaxAlpha = 1.0f;
            float t = (std::sin(speedChangeCoolTimer * 10.0f) + 1.0f) * 0.5f;
            float colorA = kMinAlpha + (kMaxAlpha - kMinAlpha) * t;
            playerBoostGaugeUI_->SetColor(Vector4(1.0f, 1.0f, 1.0f, colorA));
        } else {
            boostRate = 1.0f;

            playerBoostGaugeUI_->SetTexture("resources/player/playerBoostGauge.png");
            if (playerBoostGaugeUI_->GetColor().w != 1.0f) {
                playerBoostGaugeUI_->SetColor(Vector4(1.0f, 1.0f, 1.0f, 1.0f));
            }
        }
    }
    playerBoostGaugeUI_->SetGaugeRateRight(boostRate);

    playerBoostFrameUI_->Update();
    playerBoostGaugeUI_->Update();
    playerHpWindowUI_->Update();
}

Vector2 Player::WorldToScreen(const Vector3& worldPos, Camera* camera)
{
    if (!camera) {
        return Vector2(0.0f, 0.0f);
    }

    const Matrix4x4& vp = camera->GetViewProjectionMatrix();

    // ビュー変換
    float x = worldPos.x * vp.m[0][0] + worldPos.y * vp.m[1][0] + worldPos.z * vp.m[2][0] + vp.m[3][0];
    float y = worldPos.x * vp.m[0][1] + worldPos.y * vp.m[1][1] + worldPos.z * vp.m[2][1] + vp.m[3][1];
    float z = worldPos.x * vp.m[0][2] + worldPos.y * vp.m[1][2] + worldPos.z * vp.m[2][2] + vp.m[3][2];
    float w = worldPos.x * vp.m[0][3] + worldPos.y * vp.m[1][3] + worldPos.z * vp.m[2][3] + vp.m[3][3];

    // 背面にあるなら動かさない(動作しない)
    if (w <= 0.0f) {
        return Vector2(0.0f, 0.0f);
    }

    // w除算
    float ndcX = x / w;
    float ndcY = y / w;

    float screenX = (ndcX + 1.0f) * 0.5f * static_cast<float>(WinApp::KClientWidth);
    float screenY = (1.0f - ndcY) * 0.5f * static_cast<float>(WinApp::KClientHeight);

    return Vector2(screenX, screenY);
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

    const Vector3& collisionRotate = isRolling ? transform_.rotate : basetransform_.rotate;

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

        float clampedX = std::clamp(localPos_.x, -status_.moveLimitX, status_.moveLimitX);
        float clampedY = std::clamp(localPos_.y, -status_.moveLimitY, status_.moveLimitY);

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

void Player::explosionInitialize()
{
    explosionParticle_->NewParticle(basetransform_);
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
    isRolling = true;
    rollingDirection_ = direction; // -1.0f: 左, +1.0f: 右
    rollingTimer = status_.rollingTimer;

    leftFirstInput = false;
    rightFirstInput = false;
    inputReceptionHours = 0.0f;
}

void Player::RollingUpdate()
{
    // 入力受け付け
    float deltaTime = SceneManager::GetInstance()->GetDeltaTime();

    // 同時発動しない
    if (leftFirstInput || rightFirstInput) {
        inputReceptionHours -= deltaTime;

        if (inputReceptionHours <= 0.0f) {
            leftFirstInput = false;
            rightFirstInput = false;
        }
    }

    // クールタイム消費まで再度使えない
    if (rollingCoolTimer > 0.0f) {
        rollingCoolTimer -= deltaTime;
    }
    if (!isRolling && rollingCoolTimer <= 0.0f) {
        RollingInput();
    }

    // ローリング処理
    if (isRolling) {
        float progress = 1.0f - std::clamp(rollingTimer / status_.rollingTimer, 0.0f, 1.0f);
        float easeT = EaseOutCubic(progress);

        // 2回転する
        constexpr float RollingRotate = static_cast<float>(std::numbers::pi * 4.0f);

        // ローリング中は旋回の回転を代入しナス(オイラー角を代入しているから入れても変な向きにはならないはずけど)
        float currentRollZ = -rollingDirection_ * RollingRotate * easeT;

        transform_.translate = basetransform_.translate;
        transform_.rotate = basetransform_.rotate;
        transform_.rotate.z += currentRollZ;

        rollingTimer -= deltaTime;
        if (rollingTimer <= 0.0f) {
            isRolling = false;
            rollingDirection_ = 0.0f;
            rollingCoolTimer = status_.rollingCoolTimer;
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
        leftFirstInput = false;
        rightFirstInput = false;
        return;
    }

    // 左ローリング（J または LB を2回押し）
    if (triggerLeft) {
        if (leftFirstInput && inputReceptionHours > 0.0f) {
            RollingInitialize(-1.0f); // 左回転発動
        } else {
            leftFirstInput = true;
            rightFirstInput = false;
            inputReceptionHours = status_.inputReceptionHours;
        }
    }

    // 右ローリング（L または RB を2回押し）
    if (triggerRight) {
        if (rightFirstInput && inputReceptionHours > 0.0f) {
            RollingInitialize(1.0f); // 右回転発動
        } else {
            rightFirstInput = true;
            leftFirstInput = false;
            inputReceptionHours = status_.inputReceptionHours;
        }
    }
}
