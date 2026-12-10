#pragma once
#include "baseObject.h"
class MoveObject : public BaseObject {
public:
    void Initialize(const MyEngine::Vector3& pos, const MyEngine::Vector3& scale) override;

    void Update() override;

    void Draw() override;

public:
    // Set
    void SetMoveDirection(MyEngine::Vector3 const speed) override { moveSpeed = speed; };
    // Get
    bool GetIsAvile() const override { return isAvile_; }
    MyEngine::Vector3 GetPosition() const override { return transform_.translate; }

public:
    MyEngine::AllAABB GetAllAABB() const override;
    MyEngine::AllOBB GetAllOBB() const override;
    CollisionGroup GetCollisionGroup() const override { return CollisionGroup::kStageObject; }
    void OnCollision(Collider* other) override;
    int GetDamage() const override { return dameg_; }

private:
    void MoveUpdate();

private:
    MyEngine::Camera* camera_ = nullptr; // カメラポインタ
    std::string objPatan_; // オブジェクトバターン

    MyEngine::Transform transform_;
    MyEngine::Vector3 moveSpeed;

    float baseSize_ = 1.0f; // scaleが1.0fなら2mなのでscaleと同じにする
    int dameg_ = 5; // 衝突ダメージ
    bool isAvile_ = true;
    MyEngine::Vector3 moveSpeed_;

    std::unique_ptr<MyEngine::Model> ObjectModel;
    std::unique_ptr<MyEngine::Object3d> Object3d_;
};
