#pragma once
#include "../../../Engine/base/Math.h"
#include "../../Collision/Collider.h"
#include "../../Player/MainBody/Player.h"
#include "../base/BaseEnemy.h"
#include <memory>

namespace MyEngine {
class Model;
class Object3d;
}
class FixedEnemy : public BaseEnemy {
public:
    void Initialize(const MyEngine::Vector3& pos) override;

    void Update() override;
    void UpdatePause() override;
    void Draw() override;

public:
    // Get関数
    MyEngine::AllAABB GetAllAABB() const override;
    MyEngine::AllOBB GetAllOBB() const override;
    CollisionGroup GetCollisionGroup() const override { return CollisionGroup::kEnemy; }
    void OnCollision(Collider* other) override;
    uint32_t GetDamage() const override { return dameg_; }
    bool GetIsAvile() override { return isAvile_; }
    bool GetIsDead() override { return isDead_; }
    void SetScore(uint32_t num) override { score_ = num; };
    MyEngine::Vector3 GetTranslate() override { return transform_.translate; }
    uint32_t GetScore() override { return score_; }

    // set関数
    void SetTargetPlayer(Player* target) override { player_ = target; }
    void SetIsDead(bool num) { isDead_ = num; }
    void SetUseBullet(uint32_t num) override { useBullet_ = num; }
    void SetHomingPower(float num) override { homingPower_ = num; }
    void SetHp(uint32_t num) override { health_ = num; }

private:
    void BulletUpdate();
    void WithdrawalUpdate() override;

private:
    MyEngine::Camera* camera_ = nullptr; // カメラ(ポインタ)
    Player* player_ = nullptr;

    // 3dモデル
    std::unique_ptr<MyEngine::Model> fixedEnemyModel_;
    std::unique_ptr<MyEngine::Object3d> fixedEnemyObject3d_;

    // 当たり判定
    float size_ = 0.5f; // OBBに移植後は知らん。
    int useBullet_ = 0; // 使う弾
    float homingPower_ = 0.0f;

    MyEngine::Transform transform_ = { 0.0f }; // 座標系

    uint32_t health_ = 5; // 体力(jsonで設定予定)
    int dameg_ = 5;
    int score_ = 1;

    float interval_ = 2.0f; // 弾を発射する間隔
    static inline const float kMaxInterval = 2.0f; // 間隔

    bool isAvile_ = true; // 存在しているか
    bool isDead_ = false; // 死んでいるか
};
