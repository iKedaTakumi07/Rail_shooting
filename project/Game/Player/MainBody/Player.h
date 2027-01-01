#pragma once
#include "../../../Engine/base/Math.h"
#include "../../Collision/Collider.h"
#include "../../Loader/PlayerStatusLoader.h"
#include "../../Particle/BlackSmokeParticle.h"
#include "../../Particle/ExplosionParticle.h"
#include "../../Particle/PlayerPowerUnitLaser.h"
#include "../PlayerBullet.h"
#include "../PlayerState.h"
#include "../UI/PlayerHUD.h"
#include <list>
#include <memory>
#include <numbers>
#include <vector>

class EnemyManager;
class BaseEnemy;
class StageObjectManager;

namespace MyEngine {
class Camera;
class Model;
class Object3d;
}

class Player : public Collider {
public:
    enum class LockonTargetType {
        kNone,
        kBreakObject,
        kEnemy,
    };

    void Initialize();

    void Update();
    void UpdateIntro(float progress);
    void UpdateClear();
    void UpdatePause();

    void Draw();

    void DrawImgui();

    // UIに渡すもの
    PlayerHudViewData GetHudViewData() const;
    bool ShouldDrawHud() const { return !currentState_ || currentState_->ShouldDrawHud(); }

public:
    // Get関数
    MyEngine::Vector3 GetTranslate() const { return basetransform_.translate; } // 座標の取得
    MyEngine::Transform GetTransform() const { return basetransform_; } // 回転角含む
    const std::list<std::unique_ptr<PlayerBullet>>& GetBullets() const { return playerBullets_; } // 弾の入手
    float GetLimitX() const { return moveLimitX_; }
    float GetLimitY() const { return moveLimitY_; }
    MyEngine::AllAABB GetAllAABB() const override;
    MyEngine::AllOBB GetAllOBB() const override;
    CollisionGroup GetCollisionGroup() const override { return CollisionGroup::kPlayer; }
    int32_t GetDamage() const override { return status_.damage; }

    bool IsDead() const { return currentState_ && currentState_->IsDeadState(); }
    bool IsExplosion() const { return currentState_ && currentState_->IsExplosionState(); }
    bool IsInvincible() const { return currentState_ && currentState_->IsInvincibleState(); }

    // set
    void SetBasePosition(const MyEngine::Vector3& pos) { railBasePos_ = pos; }
    void SetMoveLimit(float limitX, float limitY)
    {
        moveLimitX_ = limitX;
        moveLimitY_ = limitY;
    }
    void SetEnemyManager(EnemyManager* enemyManager) { enemyManager_ = enemyManager; }
    void SetsStageObjectManager(StageObjectManager* stageObjectManager) { stageObjectManager_ = stageObjectManager; }
    void SetIsClear(bool num);
    void SetTutorialMode(bool enable) { isTutorialMode_ = enable; }

    // その他
    void OnCollision(Collider* other) override;
    bool HasInstantCharge() const { return hasInstantCharge_; }
    void SetInstantCharge(bool enable) { hasInstantCharge_ = enable; }
    bool IsTutorialMode() const { return isTutorialMode_; }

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
    void ExplosionInitialize();
    void UpdateExplosion();

    // ローリング関連
    void RollingInitialize(float direction);
    void RollingUpdate();
    void RollingInput();
    bool IsRolling() const { return isRolling_; }

    // ブースト/ブレーキ関連
    void SpeedChangeInitialize();
    void SpeedChangeUpdate();
    void SpeedChangeInput(MyEngine::Vector3& inputDir);
    bool IsSpeedChange() const { return isSpeedChange_; }
    int GetSpeedChangeDir() const { return isSpeedChange_ ? speedChangeDir_ : 0; }

private:
    // 更新系列
    void MoveUpdate();
    void RotateUpdate(bool LB, bool RB, bool isShift, float deltaTime, float length);
    void HoverUpdate(float length);
    void SearchBreakObjectLockon(const MyEngine::Vector3& forwardDir, float& maxDot, uint32_t& outId, int& outIndex, LockonTargetType& outType) const;
    void SearchEnemyLockon(const MyEngine::Vector3& forwardDir, float& maxDot, uint32_t& outId, int& outIndex, LockonTargetType& outType) const;

    // 弾の制御
    void BulletUpdate();
    void BulletCharge();
    void BulletChargeUpdate();

    // 押し出し処理
    void ColliderUpdate(Collider* other);

private:
    // ===============================
    // 座標
    // ===============================
    MyEngine::Transform transform_ = { { 1.0f, 1.0f, 1.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } }; // モデル座標
    MyEngine::Transform basetransform_ = { { 0.5f, 0.5f, 0.5f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } }; // 揺れ成分を含まない座標他
    MyEngine::Vector3 localPos_ = { 0.0f, 0.0f, 0.0f }; // レール中心位置からの座標
    MyEngine::Vector3 railBasePos_ = { 0.0f, 0.0f, 0.0f }; // レール座標
    MyEngine::Vector3 prePos_ = { 0.0f, 0.0f, 0.0f };

    // ローダー及びステータス
    std::unique_ptr<PlayerStatusLoader> statusLoader_;
    PlayerStatus status_;
    int32_t hp_ = 100;

    // ステートパターン
    std::unique_ptr<IPlayerState> currentState_ = nullptr;

    // チュートリアル
    bool isTutorialMode_ = false;

    // ===============================
    // 死亡時
    // ===============================
    float explosionTimer_ = 2.0f;
    const float kExplosionTimer = 2.0f;
    MyEngine::Vector3 lastDir_ { 0.0f, 0.0f };
    MyEngine::Vector3 deadAngularVelocity_ { 0.0f, 0.0f, 0.0f };
    float fallingSpeed_ = 2.0f;

    // ===============================
    // 移動系パラメータ,移動速度
    // ===============================
    MyEngine::Vector3 velocity_ = { 0.0f, 0.0f, 0.0f };
    float idleTimer_ = 0.0f; // 揺れタイマー
    float moveLimitX_ = 8.0f;
    float moveLimitY_ = 5.0f;

    // ===============================
    // ローリング設定
    // ===============================
    bool isRolling_ = false; // ローリング状態[敵の攻撃一時無敵]かどうか
    float rollingDirection_ = 0.0f; // -1.0f: 左ロール, 1.0f: 右ロール
    float rollingTimer_ = 0.0f; // ローリング時間
    float rollingCoolTimer_ = 0.0f; // 再度ローリングできるまでの時間
    float inputReceptionHours_ = 0.0f;
    bool leftFirstInput_ = false;
    bool rightFirstInput_ = false;

    // ===============================
    // ブースト/ブレーキ設定
    // ===============================
    bool isSpeedChange_ = false;
    int speedChangeDir_ = 0;
    float speedChangeTimer_ = 0.0f; // カウント用
    float speedChangeCoolTimer_ = 0.0f;

    bool isSpeedChangeSE_ = false;

    // ===============================
    // 射撃関連
    // ===============================
    static constexpr float kTriggerThreshold = 0.1f; // トリガー閾値
    static constexpr float kChargeThresholdTime = 0.25f; // 射撃状態閾値
    const float kFiringDuration = 0.32f; // 射撃維持時間(固定値)
    const float kFiringInterval = 0.1f; // 射撃間隔時間(固定値)

    bool wasFirePushed_ = false; // 前フレームの射撃ボタン押下状態
    float buttonHoldTimer_ = 0.0f;
    bool isChargeMode_ = false;

    float coolTime_ = 0.0f; // 削除予定
    float lookOnChargeTimer_ = 0.0f; // チャージ時間件ホールド時間
    float firingDuration_ = 0.0f; // 射撃維持時間
    float firingInterval_ = 0.0f; // 射撃間隔時間

    LockonTargetType lockonTargetType_ = LockonTargetType::kNone;
    LockonTargetType keepLookOnType_ = LockonTargetType::kNone;
    uint32_t lockonTargetId_ = 0; // ロックオン対象
    int lockonTargetIndex_ = 0; // ロックオン対象のパーツ番号
    uint32_t keepLookOnId_ = 0; // ロックオン範囲内に敵がいない時の最後にロックオンした敵
    int keepLookOnIndex_ = 0; // ロックオン範囲内に敵がいない時の最後にロックオンした敵のパーツ番号

    bool isChargeSE_ = false;

    // ===============================
    // 3d照準の距離/ロックオン座標記録
    // ===============================
    bool isChargeLocked_ = false;
    MyEngine::Vector3 lockonTargetWorldPos_ = { 0.0f, 0.0f, 0.0f };
    float chargeProgress_ = 0.0f;
    bool hasInstantCharge_ = false;

    // 3dモデル
    std::unique_ptr<MyEngine::Model> playerModel_;
    std::unique_ptr<MyEngine::Object3d> playerObject3d_;

    // カメラ
    MyEngine::Camera* camera_;
    EnemyManager* enemyManager_ = nullptr;
    StageObjectManager* stageObjectManager_ = nullptr;
    // 弾
    std::list<std::unique_ptr<PlayerBullet>> playerBullets_;
    std::unique_ptr<PlayerPowerUnitLaser> playerPowerUnitLaser_;
    std::unique_ptr<BlackSmokeParticle> blackSmokeParticle_;
    std::unique_ptr<ExplosionParticle> explosionParticle_;
};