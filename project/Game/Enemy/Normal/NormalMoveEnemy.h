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
    int GetDamage() const override { return dameg_; }
    bool GetIsAvile_() override { return isAvile_; }
    bool GetIsDead() override { return isDead_; }
    MyEngine::Vector3 GetTranslate() override { return transform_.translate; }
    int GetScore() override { return Score_; }

    // set関数
    void SetTargetPlayer(Player* target) override { player_ = target; }
    void SetIsDead(bool num) { isDead_ = num; }
    void SetScore(int num) override { Score_ = num; };
    void SetMove(const MyEngine::Vector3& num) override { move = num; }
    void SetbasePos(const MyEngine::Vector3& num) override { basePos = num; } // 折り返し地点の中心位置
    void SetUseBullet(int num) override { useBullet = num; }
    void SetHomingPower(float num) override { homingPower = num; }
    void SetHp(int num) override { health_ = num; }

private:
    void BulletUpdate();
    void WithdrawalUpdate() override;

private:
    MyEngine::Camera* camera_ = nullptr; // カメラ(ポインタ)
    Player* player_ = nullptr;

    // 3dモデル
    std::unique_ptr<MyEngine::Model> model;
    std::unique_ptr<MyEngine::Object3d> object3d;

    // 当たり判定
    float size = 0.5f; // OBBに移植後は知らん。
    int useBullet = 0; // 使う弾
    float homingPower = 0.0f;

    MyEngine::Transform transform_ = { 0.0f }; // 座標系

    uint32_t health_ = 5; // 体力(jsonで設定予定)
    int dameg_ = 3;
    int Score_ = 1;

    float interval = 3.0f; // 弾を発射する間隔
    static inline const float maxInterval = 3.0f; // 間隔

    MyEngine::Vector3 move = { 0.0f };
    MyEngine::Vector3 basePos = { 0.0f }; // 折り返し地点の中心位置
    float maxBaseMove = 5.0f; // どこまで進むか

    bool isAvile_ = true; // 存在しているか
    bool isDead_ = false; // 死んでいるか
    bool isRanAway_ = false;
    float RanAwayOffset_ = 30.0f;
};