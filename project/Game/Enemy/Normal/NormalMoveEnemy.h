#pragma once
#include "../base/BaseEnemy.h"
#include <memory>

#include "../../../Engine/base/Math.h"

class Player;
namespace MyEngine {
class Model;
class Object3d;
}
class NormalMoveEnemy : public BaseEnemy {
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
    int32_t GetDamage() const override { return dameg_; }
    bool GetIsAvile() override { return isAvile_; }
    bool GetIsDead() override { return isDead_; }
    MyEngine::Vector3 GetTranslate() override { return transform_.translate; }
    uint32_t GetScore() override { return Score_; }

    // set関数
    void SetTargetPlayer(Player* target) override { player_ = target; }
    void SetIsDead(bool num) { isDead_ = num; }
    void SetScore(uint32_t num) override { Score_ = num; };
    void SetMove(const MyEngine::Vector3& num) override { move_ = num; }
    void SetTranslate(const MyEngine::Vector3& pos) override;
    void SetBasePos(const MyEngine::Vector3& num) override { basePos_ = num; } // 折り返し地点の中心位置
    void SetUseBullet(uint32_t num) override { useBullet_ = num; }
    void SetHomingPower(float num) override { homingPower_ = num; }
    void SetHp(uint32_t num) override { health_ = num; }
    void SetWaypoints(const std::vector<EnemyWaypoint>& waypoints) override;

private:
    void BulletUpdate();
    void WithdrawalUpdate() override;
    void UpdateWaypointMove(float deltaTime);

private:
    MyEngine::Camera* camera_ = nullptr; // カメラ(ポインタ)
    Player* player_ = nullptr;

    // スプライン移動
    std::vector<EnemyWaypoint> waypoints_;
    size_t currentSegment_ = 0;
    float moveTimer_ = 0.0f;
    float stayTimer_ = 0.0f;
    bool isStaying_ = false;

    // 3dモデル
    std::unique_ptr<MyEngine::Model> model_;
    std::unique_ptr<MyEngine::Object3d> object3d_;

    // 当たり判定
    float size_ = 0.5f; // OBBに移植後は知らん。
    int useBullet_ = 0; // 使う弾
    float homingPower_ = 0.0f;

    MyEngine::Transform transform_ = { 0.0f }; // 座標系

    int32_t health_ = 5; // 体力(jsonで設定予定)
    int dameg_ = 3;
    int Score_ = 1;

    float interval_ = 3.0f; // 弾を発射する間隔
    static inline const float kMaxInterval = 3.0f; // 間隔

    MyEngine::Vector3 move_ = { 0.0f };
    MyEngine::Vector3 basePos_ = { 0.0f }; // 折り返し地点の中心位置
    float maxBaseMove_ = 5.0f; // どこまで進むか

    bool isAvile_ = true; // 存在しているか
    bool isDead_ = false; // 死んでいるか
    bool isRanAway_ = false;
    float RanAwayOffset_ = 30.0f;
};