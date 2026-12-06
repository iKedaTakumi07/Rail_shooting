#pragma once
#include "Collider.h"
#include <list>

namespace MyEngine {
class Camera;
}
class CollisionManager {
public:
    // 判定対象
    void AddCollider(Collider* collider);

    void Clear();

    void CheckAllCollisions();

    void DrawDebug(MyEngine::Camera* camera);

    static bool CheckOBB(const MyEngine::OBB& a, const MyEngine::OBB& b);
    static bool CheckSphereOBB(const MyEngine::Sphere& sphere, const MyEngine::OBB& obb);
    static bool CheckSphereSphere(const MyEngine::Sphere& a, const MyEngine::Sphere& b);
    static bool CheckSegmentOBB(const MyEngine::Segment& segment, const MyEngine::OBB& obb);
    static bool CheckContinuousOBBCollision(const Collider* colA, const Collider* colB);

private:
    bool CheckCollisionPair(Collider* colA, Collider* colB);

    // 当たり判定可視化OBB
    static std::vector<MyEngine::Vector4> GenerateOBBLineVertices(const MyEngine::OBB& obb);
    // 当たり判定可視化球体
    static std::vector<MyEngine::Vector4> GenerateSphereLineVertices(const MyEngine::Sphere& sphere, uint32_t segments = 16);

    // 現在仕様しないもの(軽量化で解禁するカモメ)
    bool CheckAABB(const MyEngine::AABB& a, const MyEngine::AABB& b) const;
    bool CheckAllAABBCollision(const MyEngine::AllAABB& a, const MyEngine::AllAABB& b) const;
    bool CheckAllOBBCollision(const MyEngine::AllOBB& a, const MyEngine::AllOBB& b) const;

    std::list<Collider*> colliders_;
};
