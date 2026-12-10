#pragma once
#include "../../../Engine/base/Math.h"
#include "../../OnCollison/Collider.h"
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
    int GetDamage() const override { return dameg_; }
    bool GetIsAvile_() override { return allIsAvile_; }
    bool GetIsDead() override { return allIsDead_; }
    void SetScore(int num) override { Score_ = num; };
    MyEngine::Vector3 GetTranslate() override { return FromPointTransform_.translate; }
    int GetScore() override { return Score_; }
    std::vector<MyEngine::Vector3> GetTargetPositions() override; // ホーミング用の座標渡し

    int ConsumeDefeatCount() override;

    // set関数
    void SetTargetPlayer(Player* target) override { player_ = target; }
    void SetLastStopPos(const MyEngine::Vector3& num) override { ToStopTransform_.translate = num; }
    void SetIsDead(const bool num) { allIsAvile_ = num; }
    void SetUseBullet(const int num) override { useBullet = num; }
    void SetHomingPower(const float num) override { homingPower = num; }
    void SetHp(const int num) override
    {
        // 両方同じに
        starthealth_ = num;
        lasthealth_ = num;
    }

private:
    void BulletUpdate();

    void partsDamage(Collider* other);

private:
    MyEngine::Camera* camera_ = nullptr; // カメラ(ポインタ)
    Player* player_ = nullptr;

    // 3dモデル
    std::unique_ptr<MyEngine::Model> laserModel;
    std::unique_ptr<MyEngine::Object3d> fromPointObject3d; // 始点側のオブジェ
    std::unique_ptr<MyEngine::Object3d> toStopObject3d; // 終点側のオブジェ

    bool isLaserCleared_ = false;

    // 当たり判定
    float size = 0.5f; // OBBに移植後は知らん。
    int useBullet = 0; // 使う弾
    float homingPower = 0.0f;

    MyEngine::Transform FromPointTransform_ = { 0.0f }; // レーザビーム始点側座標系
    MyEngine::Transform ToStopTransform_ = { 0.0f }; // レーザビーム終点がわ座標系

    int32_t starthealth_ = 6; // 体力
    int32_t lasthealth_ = 6; // 体力
    int dameg_ = 5;
    int Score_ = 1;

    // 削除予定 //
    MyEngine::Vector3 move = { 0.0f };

    float interval = 5.0f; // 弾を発射する間隔
    static inline const float maxInterval = 5.0f; // 間隔

    bool fromIsAvile_ = true; // 存在しているか
    bool fromIsDead_ = false; // 死んでいるか

    bool toIsAvile_ = true; // 存在しているか
    bool toIsDead_ = false; // 死んでいるか

    bool allIsAvile_ = true; // 両方存在しているか
    bool allIsDead_ = false; // 両方死んでいるか

    bool fromScoreClaimed_ = false;
    bool toScoreClaimed_ = false;
    int pendingDefeatCount_ = 0;

    float RanAwayOffset_ = 30.0f;
};