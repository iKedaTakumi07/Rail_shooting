#pragma once
#include "../../../Engine/base/Math.h"
#include "../../Collision/Collider.h"
#include <memory>
#include <string>

namespace MyEngine {
class Model;
class Object3d;
class Camera;
}

struct StageObjectPart {
    MyEngine::Vector3 aabbMinOffset; // 当たり判定 (AABB min) オフセット
    MyEngine::Vector3 aabbMaxOffset; // 当たり判定 (AABB max) オフセット
};

class BaseObject : public Collider {
public:
    virtual ~BaseObject() = default;

    virtual void Initialize(const MyEngine::Vector3& pos, const MyEngine::Vector3& scale);

    virtual void Update();

    virtual void Draw();

public:
    // Set
    virtual void SetMoveDirection(MyEngine::Vector3 const speed) { };
    virtual void SetHP(int hp) { };
    virtual void SetId(uint32_t id) { myId_ = id; }
    virtual void SetTexture(const std::string& texturePath) { (void)texturePath; }

    // Get
    virtual bool GetIsAvile() const = 0;
    virtual MyEngine::Vector3 GetPosition() const = 0;
    virtual uint32_t GetId() const { return myId_; }

private:
    uint32_t myId_ = 0;
};
