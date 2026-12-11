#pragma once
#include "../../../Engine/base/Math.h"
#include "../../Collision/Collider.h"
#include "../../Player/MainBody/Player.h"
#include "../base/BaseEnemy.h"
#include <memory>

namespace MyEngine {
class Model;
class Camera;
class Object3d;
}

class LaserEnemy : public BaseEnemy {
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
    bool GetIsAvile() override { return allIsAvile_; }
    bool GetIsDead() override { return allIsDead_; }
    void SetScore(uint32_t num) override { Score_ = num; };
    MyEngine::Vector3 GetTranslate() override { return fromPointTransform_.translate; }
    uint32_t GetScore() override { return Score_; }
    std::vector<MyEngine::Vector3> GetTargetPositions() override; // ホーミング用の座標渡し

    int ConsumeDefeatCount() override;

    // set関数
    void SetTargetPlayer(Player* target) override { player_ = target; }
    void SetLastStopPos(const MyEngine::Vector3& num) override { toStopTransform_.translate = num; }
    void SetIsDead(const bool num) { allIsAvile_ = num; }
    void SetUseBullet(uint32_t num) override { useBullet_ = num; }
    void SetHomingPower(const float num) override { homingPower_ = num; }
    void SetHp(uint32_t num) override
    {
        // 両方同じに
        starthealth_ = num;
        lasthealth_ = num;
    }

private:
    void BulletUpdate();

    void PartsDamage(Collider* other);

private:
    MyEngine::Camera* camera_ = nullptr; // カメラ(ポインタ)
    Player* player_ = nullptr;

    // 3dモデル
    std::unique_ptr<MyEngine::Model> laserModel_;
    std::unique_ptr<MyEngine::Object3d> fromPointObject3d_; // 始点側のオブジェ
    std::unique_ptr<MyEngine::Object3d> toStopObject3d_; // 終点側のオブジェ

    bool isLaserCleared_ = false;

    // 当たり判定
    float size_ = 0.5f; // OBBに移植後は知らん。
    int useBullet_ = 0; // 使う弾
    float homingPower_ = 0.0f;

    MyEngine::Transform fromPointTransform_ = { 0.0f }; // レーザビーム始点側座標系
    MyEngine::Transform toStopTransform_ = { 0.0f }; // レーザビーム終点がわ座標系

    int32_t starthealth_ = 6; // 体力
    int32_t lasthealth_ = 6; // 体力
    int dameg_ = 5;
    int Score_ = 1;

    MyEngine::Vector3 move_ = { 0.0f };

    float interval_ = 5.0f; // 弾を発射する間隔
    static inline const float kMaxInterval = 5.0f; // 間隔

    bool fromIsAvile_ = true; // 存在しているか
    bool fromIsDead_ = false; // 死んでいるか

    bool toIsAvile_ = true; // 存在しているか
    bool toIsDead_ = false; // 死んでいるか

    bool allIsAvile_ = true; // 両方存在しているか
    bool allIsDead_ = false; // 両方死んでいるか

    bool fromScoreClaimed_ = false;
    bool toScoreClaimed_ = false;
    int pendingDefeatCount_ = 0;

    float ranAwayOffset_ = 30.0f;
};