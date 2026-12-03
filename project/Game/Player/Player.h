#pragma once
#include "../../Engine/2d/Sprite.h"
#include "../../Engine/3d/Camera.h"
#include "../../Engine/3d/Model.h"
#include "../../Engine/3d/Object3d.h"
#include "../../Engine/base/Math.h"
#include <list>
#include <memory>

#include "../Loder/PlayerStausLoader.h"
#include "../OnCollison/Collider.h"

#include "../Particle/ExplosionParticle.h"
#include "../Particle/PlayerPowerUnitLaser.h"
#include "../Particle/blackSmokeParticle.h"
#include "PlayerBullet.h"
#include "PlayerState.h"
#include <numbers>
#include <vector>
class EnemyManager;
class baseEnemy;

class Player : public Collider {
public:
    void Initialize();

    void Update();
    void UpdateIntro(float progress);
    void UpdateClear();
    void UpdatePause();

    void Draw();

    void DrawImgui();

    void SpritDraw();

public:
    // Get関数
    Vector3 GetTranslate() const { return basetransform_.translate; } // 座標の取得
    Transform GetTransform() const { return basetransform_; } // 回転角含む
    const std::list<std::unique_ptr<PlayerBullet>>& GetBullets() const { return playerBullets_; } // 弾の入手
    float GetLimitX() const { return status_.moveLimitX; }
    float GetLimitY() const { return status_.moveLimitY; }
    AllAABB GetAllAABB() const override;
    AllOBB GetAllOBB() const override;
    CollisionGroup GetCollisionGroup() const override { return CollisionGroup::kPlayer; }
    int GetDamage() const override { return status_.damage; }

    bool IsDead() const { return currentState_ && currentState_->IsDeadState(); }
    bool IsExplosion() const { return currentState_ && currentState_->IsExplosionState(); }
    bool IsInvincible() const { return currentState_ && currentState_->IsInvincibleState(); }

    // set
    void SetBasePosition(const Vector3& pos) { railBasePos_ = pos; }
    void SetEnemyManager(EnemyManager* enemyManager) { enemyManager_ = enemyManager; }
    void SetisClear(bool num);

    // その他
    void OnCollision(Collider* other) override;
    bool HasInstantCharge() const { return hasInstantCharge_; }
    void SetInstantCharge(bool enable) { hasInstantCharge_ = enable; }

public:
    void ChangeState(std::unique_ptr<IPlayerState> nextState);
    float GetInvincibleDuration() const { return status_.invincibleTime; }
    void UpdateInvincibleBlink(float remainingTime);
    void ResetMaterialColor();

    // ステートごとのふるまい更新
    void ExecuteIntroStep(float progress);
    void ExecuteActiveControlStep(float deltaTime);
    void ExecuteCommonAliveStep(float deltaTime);
    void ExecuteClearStep(float deltaTime);
    void HandleActiveCollision(Collider* other);

    // 死亡演出
    void DeadInitialize();
    bool UpdateDeadStep(float deltaTime);
    void explosionInitialize();
    void UpdateExplosion();

    // ローリング関連
    void RollingInitialize(float direction);
    void RollingUpdate();
    void RollingInput();
    bool IsRolling() const { return isRolling; }

    // ブースト/ブレーキ関連
    void SpeedChangeInitialize();
    void SpeedChangeUpdate();
    void SpeedChangeInput(Vector3& inputDir);
    bool IsSpeedChange() const { return isSpeedChange; }
    int GetSpeedChangeDir() const { return isSpeedChange ? speedChangeDir_ : 0; }

private:
    // 更新系列
    void MoveUpdate();
    void RotateUpdate(bool LB, bool RB, bool isShift, float deltaTime, float length);
    void HoverUpdate(float length);
    void ReticleUpdate();

    // 弾の制御
    void BulletUpdate();
    void BulletCharge();

    // 体力UIの制御
    void UIUpdate();
    Vector2 WorldToScreen(const Vector3& worldPos, Camera* camera);

    // 押し出し処理
    void ColliderUpdate(Collider* other);

private:
    // 座標
    Transform transform_ = { { 1.0f, 1.0f, 1.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } }; // モデル座標
    Transform basetransform_ = { { 0.5f, 0.5f, 0.5f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } }; // 揺れ成分を含まない座標他
    Vector3 localPos_ = { 0.0f, 0.0f, 0.0f }; // レール中心位置からの座標
    Vector3 railBasePos_ = { 0.0f, 0.0f, 0.0f }; // レール座標
    Vector3 PrePos_ = { 0.0f, 0.0f, 0.0f };

    // ローダー及びステータス
    std::unique_ptr<PlayerStatusLoader> statusLoader_;
    PlayerStatus status_;
    int hp_ = 100;

    // ステートパターン
    std::unique_ptr<IPlayerState> currentState_ = nullptr;

    float ExplosionTimer = 2.0f;
    const float kExplosionTimer = 2.0f;
    Vector3 lastDir { 0.0f, 0.0f };
    Vector3 deadAngularVelocity_ { 0.0f, 0.0f, 0.0f };
    float fallingSpeed = 2.0f;

    // 移動系パラメータ,移動速度
    Vector3 velocity_ = { 0.0f, 0.0f, 0.0f };
    float idleTimer_ = 0.0f; // 揺れタイマー

    // 弾の詳細設定
    float coolTime = 0.0f;
    // チャージショット
    static constexpr float kTriggerThreshold = 0.1f; // 閾値

    // ローリング設定
    bool isRolling = false; // ローリング状態[敵の攻撃一時無敵]かどうか
    float rollingDirection_ = 0.0f; // -1.0f: 左ロール, 1.0f: 右ロール
    float rollingTimer = 0.0f; // ローリング時間
    float rollingCoolTimer = 0.0f; // 再度ローリングできるまでの時間
    float inputReceptionHours = 0.0f;
    bool leftFirstInput = false;
    bool rightFirstInput = false;

    // ブースト/ブレーキ設定
    bool isSpeedChange = false;
    int speedChangeDir_ = 0;
    float speedChangeTimer = 0.0f; // カウント用
    float speedChangeCoolTimer = 0.0f;

    float chargeTimer_ = 0.0f; // チャージ時間
    uint32_t lockonTargetId_ = 0; // ロックオン対象
    int lockonTargetIndex_ = 0; // ロックオン対象のパーツ番号
    uint32_t keepLookOnId_ = 0; // ロックオン範囲内に敵がいない時の最後にロックオンした敵
    int keepLookOnIndex_ = 0; // ロックオン範囲内に敵がいない時の最後にロックオンした敵のパーツ番号

    // 3d照準の距離
    bool isChargeLocked_ = false;

    bool hasInstantCharge_ = false;

    // 3dモデル
    std::unique_ptr<Model> playerModel;
    std::unique_ptr<Object3d> playerObject3d;

    std::unique_ptr<Sprite> ShortReticleSprite;
    std::unique_ptr<Sprite> LongReticleSprite;

    std::unique_ptr<Sprite> ChargeReticleSprite;

    // UI(スプライト)
    std::unique_ptr<Sprite> PlayerMaxHpUI;
    std::unique_ptr<Sprite> PlayerHpUI;
    std::unique_ptr<Sprite> playerBoostGaugeUI_;
    std::unique_ptr<Sprite> playerBoostFrameUI_;
    std::unique_ptr<Sprite> playerHpWindowUI_;

    // カメラ
    Camera* camera_;
    EnemyManager* enemyManager_ = nullptr;

    // 弾
    std::list<std::unique_ptr<PlayerBullet>> playerBullets_;
    std::unique_ptr<PlayerPowerUnitLaser> playerPowerUnitLaser_;
    std::unique_ptr<blackSmokeParticle> blackSmokeParticle_;
    std::unique_ptr<ExplosionParticle> explosionParticle_;
};