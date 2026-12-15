#pragma once
#include "BaseObject.h"
#include <memory>
class BreakObject : public BaseObject {
public:
    void Initialize(const MyEngine::Vector3& pos, const MyEngine::Vector3& scale) override;

    void Update() override;

    void Draw() override;

public:
    // Set
    void SetHP(int hp) override { hp_ = hp; };
    /// <summary>
    /// テクスチャ差し替え
    /// </summary>
    /// <param name="texturePath">フルパス記入</param>
    void SetTexture(const std::string& texturePath) override;

    // Get
    bool GetIsAvile() const override { return isAvile_; }
    MyEngine::Vector3 GetPosition() const override { return transform_.translate; }

public:
    MyEngine::AllAABB GetAllAABB() const override;
    MyEngine::AllOBB GetAllOBB() const override;
    CollisionGroup GetCollisionGroup() const override { return CollisionGroup::kStageObject; }
    void OnCollision(Collider* other) override;
    int32_t GetDamage() const override { return dameg_; }

private:
    MyEngine::Camera* camera_ = nullptr; // カメラポインタ
    std::string objPatan_; // オブジェクトバターン

    MyEngine::Transform transform_;
    MyEngine::Vector3 moveSpeed_;

    float baseSize_ = 1.0f; // scaleが1.0fなら2mなのでscaleと同じにする
    int32_t dameg_ = 5; // 衝突ダメージ
    int32_t hp_ = 5;
    bool isAvile_ = true;

    std::unique_ptr<MyEngine::Model> objectModel_;
    std::unique_ptr<MyEngine::Object3d> object3d_;
};
