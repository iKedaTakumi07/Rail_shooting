#pragma once
#include "../../Collision/Collider.h"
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
    void SetIsDead(bool num) { isDead_ = num; }
    void SetMove(const MyEngine::Vector3& num) override { (void)num; }
    void SetBasePos(const MyEngine::Vector3& num) override { centerPos_ = num; } // 中心位置
    void SetHp(uint32_t num) override;
    void SetScore(uint32_t num) override { score_ = num; };

    size_t GetPartCount() const { return parts_.size(); }
    MyEngine::Vector3 GetPartWorldPos(size_t index) const { return parts_[index].transform.translate; }
    MyEngine::Vector3 GetPartHomeWorldPos(size_t index) const { return GetPartMuzzleWorldPos(index); }
    void SetPartDetached(size_t index, bool detached) { parts_[index].isDetached = detached; }
    void SetPartWorldPos(size_t index, const MyEngine::Vector3& pos) { parts_[index].transform.translate = pos; }
    MyEngine::Vector3 GetPartWorldRotate(size_t index) const { return parts_[index].transform.rotate; }
    MyEngine::Vector3 GetPartHomeWorldRotate() const { return transform_.rotate; }
    void SetPartWorldRotate(size_t index, const MyEngine::Vector3& rot) { parts_[index].transform.rotate = rot; }
    MyEngine::Vector3 GetPlayerWorldPos() const;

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
    void ChangeSpecialState(std::unique_ptr<IBossSpecialState> nextState);
    void OnSpecialAttackFinished();
    MyEngine::Vector3 GetSpecialTargetCenter() const;
    void SetSpecialPosition(const MyEngine::Vector3& pos);
    void FireMinigunFromNextPart(size_t& partIndex);

    bool AreAllPartsBroken() const;
    void EnterCoreExposedPhase();
    float GetCurrentAttackInterval();
    void SpawnEdgeLaser(size_t partA, size_t partB, float duration);

private:
    void FireFourWayBullets();
    void MoveUpdate();
    void UIUpdate();
    void PartsDamage(Collider* other);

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

    float appearanceTimer_ = 0.0f;
    const float kAppearanceDuration = 3.0f;
    float deathTimer_ = 0.0f;
    const float kdeathTimer_ = 5.0f;
    MyEngine::Vector3 deadPos_ = { 0.0f, 0.0f, 0.0f };

    const float kStartOffsetY = 40.0f;
    const float kStartRotateY = std::numbers::pi_v<float>;

    MyEngine::Transform transform_ = { 0.0f }; // 座標系
    MyEngine::Vector3 centerPos_ = { 0.0f }; // 中心位置

    int dameg_ = 5;
    int score_ = 50;

    // とどめフェーズ管理
    bool isCoreExposed_ = false;
    int32_t coreHp_ = 1; // コア露出後のとどめ用HP
    static inline const MyEngine::Vector3 kCoreHalfSize = { 2.0f, 2.0f, 2.0f };

    bool isAvile_ = true; // 存在しているか
    bool isDead_ = false; // 死んでいるか
    bool isDeadMoveCompletion_ = false;

    float interval_ = 3.0f; // 弾を発射する間隔
    static inline const float kMaxInterval = 3.0f; // 通常時の攻撃間隔
    static inline const float kLowHpInterval = 2.0f; // HP50%以下時の攻撃間隔
    const float offsetPosZ = 65.0f; // カメラと離す距離

    float moveTimer_ = 0.0f; // 移動計算用タイマー
    const float kMoveSpeed = 0.5f; // 8の字周回スピード
    const float kAmplitudeX = 10.0f; // 横幅
    const float kAmplitudeY = 5.0f; // 縦幅

    // 発射位置,耐久力、当たり判定offset(各頂点の中心位置)
    std::array<BossPart, 4> parts_;

    int32_t maxHp_ = 1000;
    int32_t currentHp_ = 1000;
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
