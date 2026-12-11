#pragma once
#include "../../Engine/base/Math.h"

enum class CollisionGroup {
    kPlayer,
    kPlayerDodge,
    kPlayerBullet,
    kEnemy,
    kEnemyBullet,
    kStageObject,
};

enum class ColliderShape {
    kAABB, // min,max
    kOBB,
    kSphere,
};



class Collider {
public:
    // [予定]AABBでの判定作成→OBBの判定に変更→翼、プレイヤーなど本体の分離型OBB判定に変更。

    virtual ~Collider() = default;

    virtual MyEngine::AllAABB GetAllAABB() const = 0;
    virtual MyEngine::AllOBB GetAllOBB() const = 0;
    virtual MyEngine::Sphere GetSphere() const { return MyEngine::Sphere { currentPosition_, 1.0f }; }

    virtual CollisionGroup GetCollisionGroup() const = 0;
    virtual ColliderShape GetColliderShape() const { return ColliderShape::kOBB; }
    
    /// <summary>
    /// 状態更新
    /// </summary>
    virtual void PostCollisionUpdate() { }

    /// <summary>
    /// 当たり半テオ
    /// </summary>
    /// <param name="other">当たった側のポインタ</param>
    virtual void OnCollision(Collider* other) = 0;

    /// <summary>
    /// 自身が相手に与えるダメージ量
    /// </summary>
    /// <returns>デフォルト0</returns>
    virtual uint32_t GetDamage() const { return 0; }

    /// <summary>
    /// 毎フレームの座標更新処理 (現在座標を渡して過去座標をシフト保存)
    /// </summary>
    /// <param name="currentPos">現在のワールド座標</param>
    void UpdatePrevPosition(const MyEngine::Vector3& currentPos);

    /// <summary>
    /// 初期か
    /// </summary>
    void ResetPrevPosition(const MyEngine::Vector3& pos);

    /// <summary>
    /// 前フレームの座標を取得
    /// </summary>
    const MyEngine::Vector3& GetPrevPosition() const { return prevPosition_; }

    /// <summary>
    /// 現在の座標を取得
    /// </summary>
    const MyEngine::Vector3& GetCurrentPosition() const { return currentPosition_; }

    /// <summary>
    /// 前フレーム〜現フレームの移動線分（Sweep Segment）を取得
    /// </summary>
    MyEngine::Segment GetSweepSegment() const
    {
        return MyEngine::Segment { prevPosition_, currentPosition_ - prevPosition_ };
    }

    /// <summary>
    /// 過去座標が初期化されているか
    /// </summary>
    bool IsPrevPositionInitialized() const { return isPrevPositionInitialized_; }

private:
    MyEngine::Vector3 prevPosition_ { 0.0f, 0.0f, 0.0f };
    MyEngine::Vector3 currentPosition_ { 0.0f, 0.0f, 0.0f };
    bool isPrevPositionInitialized_ = false;
};