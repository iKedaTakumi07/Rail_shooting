#pragma once
#include "../../../Engine/base/Math.h"
#include "../../Collision/Collider.h"
#include "BaseEnemyBullet.h"
#include <functional>
#include <memory>

class Player;

namespace MyEngine {
class Camera;
}
struct EnemyWaypoint {
    MyEngine::Vector3 pos = { 0.0f, 0.0f, 0.0f };
    float moveDuration = 1.5f; // この地点への移動完了時間（秒）
    float stayDuration = 1.0f; // この地点での滞在時間（秒）
};

class BaseEnemy : public Collider {
public:
    virtual void Initialize(const MyEngine::Vector3& pos) = 0;

    virtual void Update() = 0;
    virtual void UpdatePause() = 0;

    virtual void Draw() = 0;

    virtual void SpriteDraw() { }; // (ほぼ)ボス専用

    virtual void WithdrawalUpdate() { };

public:
    // 弾の追加
    void AddBullet(std::unique_ptr<BaseEnemyBullet> bullet);

    bool IsBulletEmpty() const { return enemyBullet_.empty(); } // レーザビーム用
    void RemoveBulletsIf(const std::function<bool(const BaseEnemyBullet*)>& predicate); // 特定の要素を削除する

    // 弾の更新
    void UpdateBullets(float deltaTime, const MyEngine::Vector3& playerPos);
    void UpdatePauseBullet();

    // 描画
    void DrawBullets() const;

    virtual int ConsumeDefeatCount()
    {
        if (GetIsDead() && !isDefeatCounted_) {
            isDefeatCounted_ = true;
            return 1;
        }
        return 0;
    }

public:
    /* Set関数 */
    virtual void SetTargetPlayer(Player* target) { }; // 対象に向かわせる
    virtual void SetHp(uint32_t num) { };
    virtual void SetUseBullet(uint32_t num) { };
    virtual void SetHomingPower(float num) { (void)num; };
    virtual void SetMove(const MyEngine::Vector3& num) { (void)num; }
    virtual void SetBasePos(const MyEngine::Vector3& num) { (void)num; }
    virtual void SetTranslate(const MyEngine::Vector3& pos) { (void)pos; }
    virtual void SetId(uint32_t id) { id_ = id; }
    virtual void SetLastStopPos(const MyEngine::Vector3& num) { (void)num; };
    virtual void SetScore(uint32_t num) { };
    virtual void SetWaypoints(const std::vector<EnemyWaypoint>& waypoints) { (void)waypoints; }

    /* Get関数 */
    const std::vector<std::unique_ptr<BaseEnemyBullet>>& GetBullets() const { return enemyBullet_; }
    virtual MyEngine::Vector3 GetTranslate() = 0;
    virtual bool GetIsAvile() = 0;
    virtual bool GetIsDead() = 0;
    virtual uint32_t GetScore() = 0;
    virtual uint32_t GetId() const { return id_; }
    virtual std::vector<MyEngine::Vector3> GetTargetPositions() { return { GetTranslate() }; }

private:
    // 弾
    std::vector<std::unique_ptr<BaseEnemyBullet>> enemyBullet_;
    uint32_t id_ = 0;
    bool isDefeatCounted_ = false;
};
