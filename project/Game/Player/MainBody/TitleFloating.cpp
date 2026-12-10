#include "TitleFloating.h"
#include "../../../Engine/3d/ModelManager.h"
#include "../../../Engine/3d/Object3d.h"
#include "../../../Engine/base/Math.h"
#include "../../../Engine/scene/SceneManager.h"
#include <algorithm>

using namespace MyEngine;

void TitleFloating::Initialize()
{

    ModelManager::GetInstance()->LoadModel("player/testPlayer.obj");

    pattern_ = State::kIntro;
    movePattern_ = MoveState::knull;

    std::random_device seedGenerator;
    randomEngine_ = std::mt19937(seedGenerator());

    playerObject3d_ = std::make_unique<Object3d>();
    playerObject3d_->Initialize();

    playerModel_ = std::make_unique<Model>();
    playerModel_->Initialize("resources/player", "testPlayer.obj");
    playerObject3d_->SetModel(playerModel_.get());

    playerObject3d_->SetScale(transform_.scale);
    playerObject3d_->SetRotate(transform_.rotate);

    introTimer_ = kIntroTimer_;

    playerPowerUnitLaser_ = std::make_unique<PlayerPowerUnitLaser>();
    playerPowerUnitLaser_->Initialize();

    sonicBoomParticle_ = std::make_unique<SonicBoomParticle>();
    sonicBoomParticle_->Initialize();
}

void TitleFloating::Update()
{
    float deltaTime = SceneManager::GetInstance()->GetDeltaTime();
    switch (pattern_) {
    case TitleFloating::State::kStay:
        MoveUpdate(deltaTime);
        BulletUpdate(deltaTime);
        if (isSortie_) {
            pattern_ = State::kSortie;
            startPos_ = transform_.translate;
            startRotate_ = transform_.rotate;
            prePos_ = transform_.translate;
        }
        break;
    case TitleFloating::State::kIntro:
        IntroUpdate(deltaTime);
        if (isSortie_) {
            pattern_ = State::kSortie;
            isIntro_ = false;
            transform_.translate = Vector3(0.0f, 0.0f, 0.0f);
            startPos_ = transform_.translate;
            startRotate_ = transform_.rotate;
            prePos_ = transform_.translate;
        }
        break;
    case TitleFloating::State::kSortie:
        SortieUpdate(deltaTime);
        break;
    }

    playerObject3d_->SetTranslate(transform_.translate);
    playerObject3d_->SetRotate(transform_.rotate);
    playerObject3d_->Update();
    playerObject3d_->DrawImGui("player");
}

void TitleFloating::Draw()
{
    playerObject3d_->Draw();
}

void TitleFloating::IntroUpdate(float deltaTime)
{
    introTimer_ -= deltaTime;
    if (introTimer_ <= 0.0f) {
        pattern_ = State::kStay;
        isIntro_ = false;
        localPos_ = transform_.translate;
    }

    float progress = 1.0f - (introTimer_ / kIntroTimer_);
    progress = std::clamp(progress, 0.0f, 1.0f);

    float easeT = EaseOutCubic(progress);

    transform_.translate = Lerp(startPos_, endPos_, easeT);
}

void TitleFloating::SortieUpdate(float deltaTime)
{
    sortieTimer_ -= deltaTime;

    // 発進
    if (sortieTimer_ <= 1.0f) {
        sonicBoomTimer_ -= deltaTime;
        prePos_ = transform_.translate;

        float progress = 1.0f - (sortieTimer_ / (kSortieTimer_ / 2.0f));
        progress = std::clamp(progress, 0.0f, 1.0f);

        float easeT = EaseOutCubic(progress);

        transform_.translate = Lerp(startPos_, endPos_, easeT);

        if (sonicBoomTimer_ <= 0.0f) {
            sonicBoomParticle_->NewParticle(prePos_, transform_.translate);
            sonicBoomTimer_ = kSonicBoomTimer_;
        }

    } else {
        transform_.translate = prePos_;

        // 溜2.0f~1.5f
        std::uniform_real_distribution<float> Posdist(-0.05f, 0.05f);
        transform_.translate += { Posdist(randomEngine_), Posdist(randomEngine_), Posdist(randomEngine_) };

        // 回転を戻す
        float progress = 1.0f - ((sortieTimer_ - 1.5f) / (kSortieTimer_ - 1.5f));
        progress = std::clamp(progress, 0.0f, 1.0f);

        float easeT = EaseOutCubic(progress);

        transform_.rotate = Lerp(startRotate_, endRotate_, easeT);
    }

    playerPowerUnitLaser_->NewParticle(prePos_, transform_, kPowerUnitPos_);
}

void TitleFloating::MoveUpdate(float deltaTime)
{
    if (prePos_.x != transform_.translate.x) {
        prePos_ = transform_.translate;
    }

    // 行動変更
    patternInterval_ -= deltaTime;
    if (patternInterval_ <= 0.0f) {
        std::uniform_int_distribution<int> dist(0, 1);
        patternInterval_ = kPatternInterval_;
        movePattern_ = MoveState(dist(randomEngine_));
    }

    Vector3 inputDir = { 0, 0, 0 };
    int isShift = false;

    switch (movePattern_) {
    case TitleFloating::MoveState::knull:
        // なんもしない
        break;
    case TitleFloating::MoveState::kLeftRoll:
        inputDir.z -= 1.0f;
        break;
    case TitleFloating::MoveState::kRightRoll:
        inputDir.z += 1.0f;
        break;
    }

    // 上昇下降の処理
    upDownSwitchTimer_ -= deltaTime;
    if (upDownSwitchTimer_ <= 0.0f) {
        dirY_ = -1.0f * dirY_;
        std::uniform_real_distribution<float> dist(2.0f, 3.0f);
        upDownSwitchTimer_ = dist(randomEngine_);
    }

    // x軸の更新
    moveSwitchTimer_ -= deltaTime;
    if (moveSwitchTimer_ <= 0.0f) {
        std::uniform_real_distribution<float> dist(2.0f, 3.0f);
        std::uniform_real_distribution<float> Dirdist(-1.0f, 0.5f);
        moveSwitchTimer_ = dist(randomEngine_);
        dirX_ = Dirdist(randomEngine_);
    }

    inputDir.y = dirY_;
    inputDir.x = dirX_;

    float length = std::sqrt(inputDir.z * inputDir.z + inputDir.y * inputDir.y);
    if (length > 0.0f) {
        inputDir.z /= length;
        inputDir.y /= length;
    }

    float currentAccel = isShift ? kAcceleration_ * shiftUpSpeed_ : kAcceleration_; // 加速度
    float currentMaxSpeed = isShift ? kCharacterSpeed_ * shiftUpSpeed_ : kCharacterSpeed_; // 速度

    // 指定方向に加速
    velocity_.z += inputDir.z * currentAccel;
    velocity_.y += inputDir.y * currentAccel;
    velocity_.x += inputDir.x * currentAccel;

    // 摩擦による減速
    velocity_.z *= kFriction_;
    velocity_.y *= kFriction_;
    velocity_.x *= kFriction_;

    // 最高速の制限
    float speed = std::sqrt(velocity_.z * velocity_.z + velocity_.y * velocity_.y + velocity_.x * velocity_.x);
    if (speed > currentMaxSpeed) {
        velocity_.z = (velocity_.z / speed) * currentMaxSpeed;
        velocity_.y = (velocity_.y / speed) * currentMaxSpeed;
        velocity_.x = (velocity_.x / speed) * currentMaxSpeed;
    }

    localPos_.x += velocity_.x;
    localPos_.y += velocity_.y;
    localPos_.z += velocity_.z;

    // オーバーしていたら戻す
    localPos_.y = std::clamp(localPos_.y, minPos_.y, maxPos_.y);
    localPos_.z = std::clamp(localPos_.z, minPos_.z, maxPos_.z);

    transform_.translate.x = localPos_.x;
    transform_.translate.y = localPos_.y;
    transform_.translate.z = localPos_.z;

    RoateUpdate(deltaTime, currentAccel, isShift);
    BulletUpdate(deltaTime);

    playerPowerUnitLaser_->NewParticle(prePos_, transform_, kPowerUnitPos_);
}

void TitleFloating::RoateUpdate(float deltaTime, float currentAccel, bool isShift)
{
    float maxTheoreticalSpeed = currentAccel / (1.0f - kFriction_);

    float ratioX = std::clamp(velocity_.x / maxTheoreticalSpeed, -1.0f, 1.0f);
    float ratioY = std::clamp(velocity_.y / maxTheoreticalSpeed, -1.0f, 1.0f);
    float ratioZ = std::clamp(velocity_.z / maxTheoreticalSpeed, -1.0f, 1.0f);

    float targetRotateX = 0.0f;
    float targetRotateY = 0.0f;
    float targetRotateZ = 0.0f;

    if (isShift) {
        targetRotateX = -ratioY * kMaxPitchAngle_;
        targetRotateY = (ratioX * kMaxYawAngle_) * kShiftYawFactor_;
        targetRotateZ = -ratioX * kMaxRollShift_;
    } else {
        targetRotateX = -ratioY * kMaxPitchAngle_;
        targetRotateY = ratioX * kMaxYawAngle_;
        targetRotateZ = -ratioX * kMaxRollNormal_;
    }

    // 補間処理 (フレームレート非依存)
    float lerpSpeed = 8.0f;
    float t = 1.0f - std::exp(-lerpSpeed * deltaTime);

    transform_.rotate.x += (targetRotateX - transform_.rotate.x) * t;
    transform_.rotate.y += (targetRotateY - transform_.rotate.y) * t;
    transform_.rotate.z += (targetRotateZ - transform_.rotate.z) * t;
}

void TitleFloating::BulletUpdate(float deltaTime)
{
}
