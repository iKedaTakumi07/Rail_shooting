#pragma once
#include "../../../Engine/base/Math.h"
#include "../../Particle/PlayerPowerUnitLaser.h"
#include "../../Particle/SonicBoomParticle.h"
#include "../PlayerBullet.h"
#include <numbers>

class TitleFloating {
public:
    void Initialize();

    void Update();

    void Draw();

public:
    // Set関数
    void SetPostiton(const MyEngine::Vector3& pos) { transform_.translate = pos; }
    void SetStartPos(const MyEngine::Vector3& pos) { startPos_ = pos; }
    void SetEndPos(const MyEngine::Vector3& pos) { endPos_ = pos; }
    void SetSortie(bool num) { isSortie_ = num; }
    // Get関数
    MyEngine::Vector3 GetPosition() const { return transform_.translate; }
    bool GetIntro() const { return isIntro_; }
    bool GetSortie() const { return isSortie_; }

private:
    // その他
    void IntroUpdate(float deltaTime);
    void SortieUpdate(float deltaTime);
    void MoveUpdate(float deltaTime);
    void RoateUpdate(float deltaTime, float currentAccel, bool isShift);
    void BulletUpdate(float deltaTime);

private:
    enum class State {
        knull = -1, // なんもしない
        kIntro, // 　イントロ演出
        kStay, // 入力町
        kSortie, // Enterによるシーンチェンジ演出
    };

    enum class MoveState {
        knull = -1, // なんもしない
        kLeftRoll, // 左旋回
        kRightRoll, // 右旋回
        kLeftShiftRoll, // shift左旋回(向きが安定しないため一時停止)
        kRightShiftRoll, // shift右旋回(向きが安定しないため一時停止)
    };

    std::list<std::unique_ptr<PlayerBullet>> playerBullets_; // 弾
    State pattern_ = State::knull; // 行動パターン
    MoveState movePattern_ = MoveState::knull; // 行動パターン
    std::mt19937 randomEngine_;

    float attackTimer_ = 10.0f; // オート射撃間隔
    const float kAttackTimer_ = 10.0f; // オート射撃間隔
    bool isAttack_ = false; // 発射フラグ
    bool isSortie_ = false; // シーンチェンジ演出
    bool isIntro_ = true;

    float introTimer_ = 1.0f;
    float kIntroTimer_ = 1.0f;
    float sortieTimer_ = 2.0f;
    float sonicBoomTimer_ = 0.1f;
    const float kSonicBoomTimer_ = 0.1f;
    float kSortieTimer_ = 2.0f;
    float patternInterval_ = 2.0f; // stat切り替え時間
    const float kPatternInterval_ = 2.0f;

    // 移動系パラメータ
    const float kCharacterSpeed_ = 0.05f; // 最高速度
    const float kAcceleration_ = 0.005f; // 加速度
    const float shiftUpSpeed_ = 1.1f; // シフト(高速旋回)乗算倍率
    const float kFriction_ = 0.87f; // 摩擦抵抗

    float upDownSwitchTimer_ = 2.0f; // 上昇下降切り替え時間
    float dirY_ = 1.0f;
    float moveSwitchTimer_ = 2.0f;
    float dirX_ = 1.0f;

    // 行動パターン系
    const float kMaxRollShift_ = std::numbers::pi_v<float> * 0.5f; // AD+shift時90°Z軸回転
    const float kMaxRollNormal_ = 0.35f; // 非shift時、横移動時の回転
    const float kMaxPitchAngle_ = 0.45f; // 上下移動時の回転
    const float kMaxYawAngle_ = 0.35f; // 横移動時の回転
    const float kShiftYawFactor_ = 0.05f; // shift時にy回転を抑える減衰係数

    MyEngine::Transform transform_ = { { 1.0f, 1.0f, 1.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } }; // モデル座標
    MyEngine::Vector3 localPos_ = { 0.0f, 0.0f, 0.0f };
    MyEngine::Vector3 prePos_ = { 0.0f, 0.0f, 0.0f };

    MyEngine::Vector3 startRotate_ = { 0.0f, 0.0f, 0.0f };
    MyEngine::Vector3 endRotate_ = { 0.0f, 0.0f, 0.0f };
    MyEngine::Vector3 velocity_ = { 0.0f, 0.0f, 0.0f }; // 移動速度
    MyEngine::Vector3 startPos_ = { 0.0f, 0.0f, 0.0f }; // イージング開始座標
    MyEngine::Vector3 endPos_ = { 0.0f, 0.0f, 0.0f }; // 終了座標
    MyEngine::Vector3 minPos_ = { 0.0f, -4.0f, -10.0f }; // 動ける範囲(x:進行方向 y:上下 z:左右)
    MyEngine::Vector3 maxPos_ = { 0.0f, 4.0f, 5.0f }; // 動ける範囲(x:進行方向 y:上下 z:左右)
    static constexpr MyEngine::Vector3 kPowerUnitPos_ = { -0.5f, 0.05f, 0.0f };

    // 3dモデル
    std::unique_ptr<MyEngine::Model> playerModel_;
    std::unique_ptr<MyEngine::Object3d> playerObject3d_;
    std::unique_ptr<PlayerPowerUnitLaser> playerPowerUnitLaser_;
    std::unique_ptr<SonicBoomParticle> sonicBoomParticle_;
};
