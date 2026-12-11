#pragma once
#include "../base/BaseEnemyBullet.h"

#include "../../../Engine/3d/Model.h"
#include "../../../Engine/3d/Object3d.h"
#include "../../../Engine/base/Math.h"
#include "../../Collision/Collider.h"
#include "../../Particle/LaserParticle.h"
#include <memory>

class Player;

class EnemyHomingBullet : public BaseEnemyBullet {
public:
    EnemyHomingBullet();
    ~EnemyHomingBullet() override;

    void Initialize(const MyEngine::Vector3& pos, const MyEngine::Vector3& rotation) override;

    void Update(float deltaTime) override;
    void UpdatePause() override;

    void Draw() override;

public:
    // Get関数
    bool GetIsDead() const override { return isDead_; };

    MyEngine::AllAABB GetAllAABB() const override;
    MyEngine::AllOBB GetAllOBB() const override;
    CollisionGroup GetCollisionGroup() const override { return CollisionGroup::kEnemyBullet; }
    void OnCollision(Collider* other) override;
    uint32_t GetDamage() const override { return dameg_; }

    // Set関数
    void SetTargetPosition(const MyEngine::Vector3& Pos);
    void SetIsDead(const bool num) { isDead_ = num; }
    void SetPlayerPos(const MyEngine::Vector3& pos) override { targetPos_ = pos; }

private:
    void MoveUpdate();
    void RoateUpdate();
    void CheckCameraCulling(); // カリング処理

private:
    MyEngine::Transform transform_ { };
    MyEngine::PointLight pointLight_ { }; // 敵弾固有の PointLight パラメータ

    // 当たり判定
    float size_ = 0.5f; // OBBに移植後は知らん。

    MyEngine::Vector3 acceleration_ { }; // 弾の速さ(個別で設定)
    float accelerationScalar_ = 0.1f; // 加速度の強さ
    MyEngine::Vector3 velocity_ = { 0.0f, 0.0f, 0.0f }; // 移動ベクトル
    static inline const float maxSpeed = 0.90f; // 弾の最高速度(青天井でおk)
    float deathTimer_ = 3.0f; // 弾の寿命（秒）
    float lockOnTimer_ = 2.0f; // 弾の捕捉時間
    float homingPower_ = 0.3f; // 捕捉力
    bool isDead_ = false;

    float particleTimer_ = 0.0f; // 経過時間タイマー
    const float kParticleInterval = 0.025f; // パーティクル発生間隔

    int dameg_ = 2;

    MyEngine::Vector3 targetPos_ { }; // 追跡対象、または狙う場所

    // 3dモデル

    std::unique_ptr<LaserParticle> laserParticle_;
};
