#pragma once
#include "../../OnCollison/Collider.h"
#include "../base/BaseBossEnemy.h"
#include "FourEyesBossState.h"
#include <memory>
#include <numbers>
#include <random>

class Player;
namespace MyEngine {
class Object3d;
class Sprite;
class Model;
}
struct BossPart {
    MyEngine::Vector3 muzzleOffset; // 弾発射位置オフセット
    MyEngine::Vector3 aabbMinOffset; // 当たり判定 (AABB min) オフセット
    MyEngine::Vector3 aabbMaxOffset; // 当たり判定 (AABB max) オフセット
    int hp = 200; // 部位耐久力
    bool isBroken = false;
};

class FourEyesBoss : public BaseBossEnemy {
public:
    FourEyesBoss();
    ~FourEyesBoss() override;

    void Initialize(const MyEngine::Vector3& pos) override;
    void Update() override;
    void UpdatePause() override;

    void Draw() override;
    void SpriteDraw() override;

public:
    void SetTargetPlayer(Player* target) override { player_ = target; }
    void SetIsDead(const bool num) { isDead_ = num; }
    void SetMove(const MyEngine::Vector3& num) override { (void)num; }
    void SetbasePos(const MyEngine::Vector3& num) override { centerPos_ = num; } // 中心位置
    void SetHp(const int num) override;
    void SetScore(const int num) override { Score_ = num; };

    float GetHpRate() const override { return static_cast<float>(currentHp_) / maxHp_; }
    int GetCurrentPhase() const override { return currentPhase_; }

    MyEngine::AllAABB GetAllAABB() const override;
    MyEngine::AllOBB GetAllOBB() const override;
    CollisionGroup GetCollisionGroup() const override { return CollisionGroup::kEnemy; }
    std::vector<MyEngine::Vector3> GetTargetPositions() override; // ホーミング用の座標渡し
    void OnCollision(Collider* other) override;
    int GetDamage() const override { return dameg_; }
    bool GetIsAvile_() override { return isAvile_; }
    bool GetIsDead() override { return isDead_; }
    MyEngine::Vector3 GetTranslate() override { return transform_.translate; }
    int GetScore() override { return Score_; }

public:
    void StartAppearance() override;
    void UpdateAppearance(float deltaTime) override;
    bool IsAppearing() const override { return isAppearing_; }

    void StartDeathProduction() override;
    void UpdateDeathProduction(float deltaTime) override;

public:
    void ChangeSpecialState(std::unique_ptr<IBossSpecialState> nextState);
    void OnSpecialAttackFinished();
    MyEngine::Vector3 GetSpecialTargetCenter() const;
    void SetSpecialPosition(const MyEngine::Vector3& pos);
    void FireMinigunFromNextPart(size_t& partIndex);

private:
    void FireFourWayBullets();
    void MoveUpdate();
    void UIUpdate();
    void partsDamage(Collider* other);

    void UpdateSpecialAttack(float deltaTime);
    void ExecuteStaggeredFire();
    void ExecuteLaserFire();

    MyEngine::Vector3 GetPartMuzzleWorldPos(size_t partIndex) const;
    void UpdateGunObjects();
    void UpdateGun();

private:
    MyEngine::Camera* camera_ = nullptr; // カメラ(ポインタ)
    Player* player_ = nullptr;

    // 3dモデル
    std::unique_ptr<MyEngine::Model> mainBodyModel_;
    std::unique_ptr<MyEngine::Model> gunModel_;
    std::unique_ptr<MyEngine::Model> gunBrokenModel_;

    std::unique_ptr<MyEngine::Object3d> mainBodyObject_;
    std::array<std::unique_ptr<MyEngine::Object3d>, 4> gunObjects_;

    // UI(スプライト)
    std::unique_ptr<MyEngine::Sprite> BossMaxHpUI_;
    std::unique_ptr<MyEngine::Sprite> BossHpUI_;
    std::unique_ptr<MyEngine::Sprite> BossWarning_;

    float appearanceTimer_ = 0.0f;
    const float kAppearanceDuration_ = 3.0f;
    float deathTimer_ = 0.0f;
    const float kdeathTimer_ = 5.0f;
    MyEngine::Vector3 deadPos_ = { 0.0f, 0.0f, 0.0f };

    const float kStartOffsetY_ = 40.0f;
    const float kStartRotateY_ = std::numbers::pi_v<float>;

    MyEngine::Transform transform_ = { 0.0f }; // 座標系
    MyEngine::Vector3 centerPos_ = { 0.0f }; // 中心位置

    int dameg_ = 5;
    int Score_ = 1;

    bool isAvile_ = true; // 存在しているか
    bool isDead_ = false; // 死んでいるか
    bool isDeadMoveCompletion_ = false;

    float interval_ = 3.0f; // 弾を発射する間隔
    static inline const float maxInterval_ = 3.0f; // 間隔
    const float offsetPosZ_ = 65.0f; // カメラと離す距離

    float moveTimer_ = 0.0f; // 移動計算用タイマー
    const float kMoveSpeed_ = 0.5f; // 8の字周回スピード
    const float kAmplitudeX_ = 10.0f; // 横幅
    const float kAmplitudeY_ = 5.0f; // 縦幅

    // 発射位置,耐久力、当たり判定offset(各頂点の中心位置)
    std::array<BossPart, 4> parts_;

    uint32_t maxHp_ = 1000;
    uint32_t currentHp_ = 1000;
    int currentPhase_ = 1;
    bool isAppearing_ = true;
    bool isDeathProdiction_ = false;

    // 追加行動
    // 時差発射（2発→0.5s→2発）用
    bool isStaggeredFiring_ = false;
    float staggeredTimer_ = 0.0f;
    std::vector<size_t> pendingPartIndices_;

    // HP50%以下（1回限定）ミニガン＆隙状態用
    bool hasTriggeredHalfHpSpecial_ = false;
    std::unique_ptr<IBossSpecialState> currentSpecialState_ = nullptr;

    std::mt19937 randomEngine_;
};
