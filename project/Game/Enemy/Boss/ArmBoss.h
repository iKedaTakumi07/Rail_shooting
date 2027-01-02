#pragma once
#include "../../../Engine/base/Math.h"
#include "../../Collision/Collider.h"
#include "../../Particle/BlackSmokeParticle.h"
#include "../base/BaseBossEnemy.h"
#include "ArmBossState.h"
#include <memory>
#include <numbers>
#include <random>

class Player;
namespace MyEngine {
class Object3d;
class Sprite;
class Model;
}

struct ArmBossPart {
    // 基準となるローカルオフセット
    MyEngine::Vector3 baseLocalOffset = { 0.0f, 0.0f, 0.0f };
    // 現在のワールド座標系
    MyEngine::Transform transform = { { 1.0f, 1.0f, 1.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } };
    // 当たり判定の半サイズ
    MyEngine::Vector3 halfSize = { 1.5f, 1.5f, 2.25f };

    int hp = 200;
    bool isBroken = false;
    bool isDetached = false; // パンチ・画面端レーザーで本体から切り離し中か
};
class ArmBoss : public BaseBossEnemy {
public:
    ArmBoss();
    ~ArmBoss() override;

    void Initialize(const MyEngine::Vector3& pos) override;
    void Update() override;
    void UpdatePause() override;

    void Draw() override;
    void SpriteDraw() override; // hudで描画なので空で可

public:
    void SetTargetPlayer(Player* target) override { player_ = target; }
    void SetIsDead(bool num) { isDead_ = num; }
    void SetMove(const MyEngine::Vector3& num) override { (void)num; }
    void SetBasePos(const MyEngine::Vector3& num) override { centerPos_ = num; } // 中心位置
    void SetHp(uint32_t num) override;
    void SetScore(uint32_t num) override { score_ = num; };

    float GetHpRate() const override { return static_cast<float>(currentHp_) / maxHp_; }
    int GetCurrentPhase() const override { return currentPhase_; }

    MyEngine::AllAABB GetAllAABB() const override;
    MyEngine::AllOBB GetAllOBB() const override;
    CollisionGroup GetCollisionGroup() const override { return CollisionGroup::kEnemy; }
    std::vector<MyEngine::Vector3> GetTargetPositions() override; // ホーミング用の座標渡し
    void OnCollision(Collider* other) override;
    int32_t GetDamage() const override { return dameg_; }
    bool GetIsAvile() override { return isAvile_; }
    bool GetIsDead() override { return isDead_; }
    MyEngine::Vector3 GetTranslate() override { return transform_.translate; }
    uint32_t GetScore() override { return score_; }

public:
    void StartAppearance() override;
    void UpdateAppearance(float deltaTime) override;
    bool IsAppearing() const override { return isAppearing_; }

    void StartDeathProduction() override;
    void UpdateDeathProduction(float deltaTime) override;

public:
    void ChangeState(std::unique_ptr<IArmBossState> nextState);
    void OnStateFinished();
    MyEngine::Vector3 GetSpecialTargetCenter() const;
    void SetSpecialPosition(const MyEngine::Vector3& pos);
    MyEngine::Vector3 GetPlayerWorldPos() const;

    // 部位インデックス定数
    static constexpr size_t kPartRightArm = 0;
    static constexpr size_t kPartLeftArm = 1;
    static constexpr size_t kPartHead = 2;

    size_t PickRandomPartIndex();
    MyEngine::Vector3 GetPartWorldPos(size_t index) const { return parts_[index].transform.translate; }
    MyEngine::Vector3 GetPartHomeWorldPos(size_t index) const { return GetPartMuzzleWorldPos(index); }
    MyEngine::Vector3 GetPartWorldRotate(size_t index) const { return parts_[index].transform.rotate; }
    MyEngine::Vector3 GetBodyRotate() const { return transform_.rotate; }
    void SetPartDetached(size_t index, bool detached) { parts_[index].isDetached = detached; }
    void SetPartWorldPos(size_t index, const MyEngine::Vector3& pos) { parts_[index].transform.translate = pos; }
    void SetPartWorldRotate(size_t index, const MyEngine::Vector3& rot) { parts_[index].transform.rotate = rot; }

    bool IsPartBroken(size_t index) const { return parts_[index].hp <= 0 || parts_[index].isBroken; }
    bool CanHeadFire() const { return !IsPartBroken(kPartHead); }

    // 画面横パンチ警告UI制御
    void SetSidePunchWarning(bool active, bool fromLeft, float worldY);

private:
    void MoveUpdate(float deltaTime);
    void UpdateActionLottery(float deltaTime);
    void UpdateBurstFire(float deltaTime);
    void PartsDamage(Collider* other);
    bool AreAllPartsBroken() const;
    void EnterCoreExposedPhase();

    MyEngine::Vector3 GetPartMuzzleWorldPos(size_t partIndex) const;
    MyEngine::Vector3 GetHeadBulletWorldPos() const;
    void UpdateArmObjects();

private:
    MyEngine::Camera* camera_ = nullptr; // カメラ(ポインタ)
    Player* player_ = nullptr;

    // 3dモデル
    std::unique_ptr<MyEngine::Model> mainBodyModel_;
    std::unique_ptr<MyEngine::Model> armModel_;
    std::unique_ptr<MyEngine::Object3d> mainBodyObject_;
    std::array<std::unique_ptr<MyEngine::Object3d>, 2> armObjects_;

    // 画面横パンチ攻撃の警告UI
    std::unique_ptr<MyEngine::Sprite> warningSprite_;
    bool showWarning_ = false;
    bool warningFromLeft_ = true;
    float warningWorldY_ = 0.0f;
    float warningBlinkTimer_ = 0.0f;

    float appearanceTimer_ = 0.0f;
    const float kAppearanceDuration = 3.0f;
    float deathTimer_ = 0.0f;
    const float kdeathTimer_ = 5.0f;
    MyEngine::Vector3 deadPos_ = { 0.0f, 0.0f, 0.0f };
    const float kStartOffsetY = 40.0f;
    const float kStartRotateY = std::numbers::pi_v<float>;
    const float offsetPosZ = 65.0f;

    MyEngine::Transform transform_ = { { 1.0f, 1.0f, 1.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } };
    MyEngine::Vector3 centerPos_ = { 0.0f, 0.0f, 0.0f };

    // 左右移動パラメータ
    float moveTimer_ = 0.0f;
    const float kMoveSpeed = 0.6f;
    const float kAmplitudeX = 12.0f;

    int dameg_ = 5;
    int score_ = 50;

    // とどめ位置
    bool isCoreExposed_ = false;
    int32_t coreHp_ = 1;
    static inline const MyEngine::Vector3 kCoreHalfSize = { 1.0f, 1.0f, 1.0f };

    static inline const MyEngine::Vector3 kBulletOffset = { 0.0f, 1.88f, -1.67f };

    // 頭からの3連射制御
    bool isBurstFiring_ = false;
    int burstRemaining_ = 0;
    float burstIntervalTimer_ = 0.0f;
    static constexpr float kBurstInterval = 0.18f;

    // 行動抽選タイマー
    float interval_ = 3.0f;
    static constexpr float kMaxInterval = 3.0f;
    static constexpr float kLowHpInterval = 2.0f;

    bool isAvile_ = true;
    bool isDead_ = false;
    bool isDeadMoveCompletion_ = false;

    std::array<ArmBossPart, 3> parts_;

    int32_t maxHp_ = 300;
    int32_t currentHp_ = 300;
    int currentPhase_ = 1;
    bool isAppearing_ = true;
    bool isDeathProdiction_ = false;

    std::unique_ptr<IArmBossState> currentState_ = nullptr;
    std::mt19937 randomEngine_;

    std::unique_ptr<BlackSmokeParticle> blackSmokeParticle_; // 煙
};
