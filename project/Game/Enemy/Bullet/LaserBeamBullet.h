#pragma once
#include "../base/BaseEnemyBullet.h"

#include "../../../Engine/3d/LightManager.h"
#include "../../../Engine/3d/Model.h"
#include "../../../Engine/3d/Object3d.h"
#include "../../../Engine/base/Math.h"
#include "../../Collision/Collider.h"
#include "../../Particle/EnemyLaserParticle.h"
#include <memory>

class Player;

class LaserBeamBullet : public BaseEnemyBullet {
public:
    LaserBeamBullet();
    ~LaserBeamBullet() override; // デストラクタ宣言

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
    int32_t GetDamage() const override { return dameg_; }

    // Set関数
    void SetIsDead(const bool num) { isDead_ = num; }
    void SetPlayerPos(const MyEngine::Vector3& pos) override { (void)pos; }
    void SetPositions(const MyEngine::Vector3& start, const MyEngine::Vector3& end);
    void SetLifeTime(float seconds)
    {
        maxLifeTime_ = seconds;
        lifeTimer_ = 0.0f;
    }

private:
    // 移動更新するならここに書く
private:
    MyEngine::Transform transform_ { };
    MyEngine::PointLight pointLight_ { }; // 敵弾固有の PointLight パラメータ

    MyEngine::Vector3 fromPos_ { };
    MyEngine::Vector3 toPos_ { };
    float laserRadius_ = 0.25f;

    float lifeTimer_ = 0.0f;
    float maxLifeTime_ = 0.0f;

    // 当たり判定
    float size_ = 0.5f; // OBBに移植後は知らん。

    bool isDead_ = false;

    int dameg_ = 2;

    // 3dモデル(オブジェクトを出さずトレイルエフェクトを利用して描画する予定)
    std::unique_ptr<EnemyLaserParticle> enemyLaserParticle_;
};
