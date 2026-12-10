#include "BaseEnemy.h"
#include "../Bullet/LaserBeamBullet.h"
#include "BaseEnemyBullet.h"
#include <vector>

using namespace MyEngine;

void BaseEnemy::Initialize(const MyEngine::Vector3& pos)
{
}

void BaseEnemy::Update()
{
}

void BaseEnemy::Draw()
{
}

void BaseEnemy::AddBullet(std::unique_ptr<BaseEnemyBullet> bullet)
{
    if (bullet) {
        enemyBullet_.push_back(std::move(bullet));
    }
}

void BaseEnemy::RemoveBulletsIf(const std::function<bool(const BaseEnemyBullet*)>& predicate)
{
    std::erase_if(enemyBullet_, [&predicate](const std::unique_ptr<BaseEnemyBullet>& bullet) {
        return predicate(bullet.get());
    });
}

void BaseEnemy::UpdateBullets(float deltaTime, const MyEngine::Vector3& playerPos)
{
    for (auto& bullet : enemyBullet_) {
        bullet->SetPlayerPos(playerPos);
        bullet->Update(deltaTime);
    }
    std::erase_if(enemyBullet_, [](const std::unique_ptr<BaseEnemyBullet>& bullet) {
        return bullet->GetIsDead();
    });
}

void BaseEnemy::UpdatePauseBullet()
{
    for (auto& bullet : enemyBullet_) {
        bullet->UpdatePause();
    }
}

void BaseEnemy::DrawBullets() const
{
    for (auto& bullet : enemyBullet_) {
        bullet->Draw();
    }
}
