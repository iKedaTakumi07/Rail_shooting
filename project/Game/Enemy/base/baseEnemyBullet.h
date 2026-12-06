#pragma once
#include "../../../Engine/base/Math.h"
#include "../../OnCollison/Collider.h"
namespace MyEngine {
class Camera;
}
class baseEnemyBullet : public Collider {
public:
    virtual void Initialize(const MyEngine::Vector3& pos, const MyEngine::Vector3& rotation);

    virtual void Update(float deltaTime);
    virtual void UpdatePause() = 0;

    virtual void Draw();

    // Get関数
    virtual bool GetIsDead() const = 0;
    // set関数
    virtual void SetPlayerPos(const MyEngine::Vector3& pos) { };
};
