#pragma once
#include "../../../Engine/base/Math.h"
#include "../../Collision/Collider.h"
#include "../base/BaseBossEnemy.h"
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
class ArmBoss : public BaseBossEnemy {
public:
    ArmBoss();
    ~ArmBoss() override;

    void Initialize(const MyEngine::Vector3& pos) override;
    void Update() override;
    void UpdatePause() override;

    void Draw() override;
    void SpriteDraw() override; // 空で可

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

private:
    MyEngine::Camera* camera_ = nullptr; // カメラ(ポインタ)
    Player* player_ = nullptr;

    // 3dモデル
    std::unique_ptr<MyEngine::Model> mainBodyModel_;
    std::unique_ptr<MyEngine::Object3d> mainBodyObject_;
    std::array<std::unique_ptr<MyEngine::Object3d>, 2> gunObjects_;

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
    int score_ = 1;

    // とどめフェーズ管理
    bool isCoreExposed_ = false;
    int32_t coreHp_ = 1; // コア露出後のとどめ用HP
    static inline const MyEngine::Vector3 kCoreHalfSize = { 2.0f, 2.0f, 2.0f };

    bool isAvile_ = true; // 存在しているか
    bool isDead_ = false; // 死んでいるか

    // 発射位置,耐久力、当たり判定offset(各頂点の中心位置)
    std::array<BossPart, 4> parts_;

    int32_t maxHp_ = 1000;
    int32_t currentHp_ = 1000;
    int currentPhase_ = 1;
    bool isAppearing_ = true;
    bool isDeathProdiction_ = false;

    std::mt19937 randomEngine_;
};
