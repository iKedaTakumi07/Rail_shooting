#pragma once
#include "../../../Engine/base/Math.h"
#include "../../Collision/Collider.h"
#include "../../Player/MainBody/Player.h"
#include "../base/BaseEnemy.h"
#include <algorithm>
#include <memory>
#include <vector>

namespace MyEngine {
class Model;
class Camera;
class Object3d;
}

class ThreeShotsEnemy : public BaseEnemy {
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
    uint32_t GetScore() override { return score_; }

    // set関数
    void SetTargetPlayer(Player* target) override { player_ = target; }
    void SetIsDead(bool num) { isDead_ = num; }
    void SetUseBullet(uint32_t num) override { useBullet_ = num; }
    void SetScore(uint32_t num) override { score_ = num; };
    void SetHomingPower(float num) override { homingPower_ = num; }
    void SetHp(uint32_t num) override { health_ = num; }
    void SetWaypoints(const std::vector<EnemyWaypoint>& waypoints) override;

private:
    void BulletUpdate();
    void UpdateWaypointMove(float deltaTime);
    void WithdrawalUpdate() override;

private:
    MyEngine::Camera* camera_ = nullptr; // カメラ(ポインタ)
    Player* player_ = nullptr;

    // 3dモデル
    std::unique_ptr<MyEngine::Model> model_;
    std::unique_ptr<MyEngine::Object3d> object3d_;

    // ウェイポイント移動管理
    std::vector<EnemyWaypoint> waypoints_;
    size_t currentSegment_ = 0;
    float moveTimer_ = 0.0f;
    float stayTimer_ = 0.0f;
    bool isStaying_ = false;

    // 当たり判定
    float size_ = 0.5f; // OBBに移植後は知らん。
    int useBullet_ = 0; // 使う弾
    float homingPower_ = 0.0f;

    MyEngine::Transform transform_ = { 0.0f }; // 座標系

    int32_t health_ = 5; // 体力(jsonで設定予定)
    int dameg_ = 5;
    int score_ = 1;

    float interval_ = 2.0f; // 弾を発射する間隔
    static inline const float kMaxInterval = 3.0f; // クールダウン間隔
    // 3点バースト射撃管理（0.25f〜0.5f間隔で1発ずつ計3発）
    int burstRemaining_ = 0;
    float burstTimer_ = 0.0f;
    static inline const float kBurstInterval = 0.35f; // バースト間隔

    // 削除予定 //
    MyEngine::Vector3 move_ = { 0.0f };
    // 移動地点はjson形式予定。 //

    bool isAvile_ = true; // 存在しているか
    bool isDead_ = false; // 死んでいるか
    bool isRanAway_ = false;
    float ranAwayOffset_ = 30.0f;

    std::array<MyEngine::Vector3, 3> muzzleOffsets_ = {
        MyEngine::Vector3 { 1.0f, 0.0f, 0.0f },
        MyEngine::Vector3 { 0.0f, 0.0f, 0.0f },
        MyEngine::Vector3 { -1.0f, 0.0f, 0.0f }
    };
};
