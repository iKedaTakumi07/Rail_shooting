#pragma once
#include "../base/BaseEnemy.h"
#include <memory>

#include "../../../Engine/3d/Object3d.h"
#include "../../../Engine/base/Math.h"
#include "../../Collision/Collider.h"

class Player;

namespace MyEngine {
class Model;
}
class CircleMoveEnemy : public BaseEnemy {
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
    MyEngine::Vector3 GetTranslate() override { return transform_.translate; }

    // set関数
    void SetTargetPlayer(Player* target) override { player_ = target; }
    void SetIsDead(const bool num) { isDead_ = num; }
    void SetMove(const MyEngine::Vector3& num) override { (void)num; }
    void SetBasePos(const MyEngine::Vector3& num) override { centerPos_ = num; } // 中心位置
    void SetScore(uint32_t num) override { score_ = num; };
    void SetUseBullet(uint32_t num) override { useBullet_ = num; }
    void SetHomingPower(const float num) override { homingPower_ = num; }
    void SetHp(uint32_t num) override { health_ = num; }
    uint32_t GetScore() override { return score_; }

private:
    void BulletUpdate();
    void WithdrawalUpdate() override;

private:
    MyEngine::Camera* camera_ = nullptr; // カメラ(ポインタ)
    Player* player_ = nullptr;

    // 3dモデル
    std::unique_ptr<MyEngine::Model> model_;
    std::unique_ptr<MyEngine::Object3d> object3d_;

    // 当たり判定
    float size_ = 0.5f; // OBBに移植後は知らん。
    int useBullet_ = 0; // 使う弾
    float homingPower_ = 0.0f;

    MyEngine::Transform transform_ = { 0.0f }; // 座標系

    uint32_t health_ = 5; // 体力(jsonで設定予定)
    int dameg_ = 3;
    int score_ = 1;

    float interval_ = 3.0f; // 弾を発射する間隔
    static inline const float kMaxInterval = 3.0f; // 間隔

    MyEngine::Vector3 centerPos_ = { 0.0f }; // 中心位置
    float radius_ = 5.0f; // 回転半径
    float speed_ = 1.0f; // 回転速度 (ラジアン/秒)
    float angle_ = 0.0f; // 現在の角度 (ラジアン)

    bool isAvile_ = true; // 存在しているか
    bool isDead_ = false; // 死んでいるか
    bool isRanAway_ = false;
    float ranAwayOffset_ = 30.0f;
};
