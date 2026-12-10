#pragma once
#include "../../../Engine/base/Math.h"
#include "../../OnCollison/Collider.h"
#include <memory>
#include <string>

namespace MyEngine {
class Model;
class Object3d;
class Camera;
}

struct stageObjectPart {
    MyEngine::Vector3 aabbMinOffset; // 当たり判定 (AABB min) オフセット
    MyEngine::Vector3 aabbMaxOffset; // 当たり判定 (AABB max) オフセット
};

class baseObject : public Collider {
public:
    virtual ~baseObject() = default;

    virtual void Initialize(const MyEngine::Vector3& pos, const MyEngine::Vector3& scale);

    virtual void Update();

    virtual void Draw();

public:
    // Set
    virtual void SetMoveDirection(MyEngine::Vector3 const speed) { };
    virtual void SetHP(int hp) { };
    virtual void SetId(uint32_t id) { myId = id; }

    // Get
    virtual bool GetIsAvile() const = 0;
    virtual MyEngine::Vector3 GetPosition() const = 0;
    virtual uint32_t GetId() const { return myId; }

private:
    uint32_t myId = 0;
};
