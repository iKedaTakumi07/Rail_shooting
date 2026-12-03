#include "PlayerManager.h"
#include "../OnCollison/CollisionManager.h"

void PlayerManager::Initialize()
{
    player_ = std::make_unique<Player>();
    player_->Initialize();
}

void PlayerManager::Update()
{
    if (player_) {
        player_->Update();
    }
}

void PlayerManager::UpdateIntro(float progress)
{
    if (player_) {
        player_->UpdateIntro(progress);
    }
}

void PlayerManager::UpdateClear()
{
    if (player_) {
        player_->UpdateClear();
    }
}

void PlayerManager::UpdatePause()
{
    player_->UpdatePause();
}

void PlayerManager::Draw()
{
    if (player_) {
        player_->Draw();
    }
}

void PlayerManager::DrawImGui()
{
    if (player_) {
        player_->DrawImgui();
    }
}

void PlayerManager::SpritDraw()
{
    if (player_) {
        player_->SpritDraw();
    }
}

void PlayerManager::RegisterColliders(CollisionManager* collisionManager)
{
    if (!collisionManager || !player_)
        return;

    // 自機本体と自機弾のみ登録
    collisionManager->AddCollider(player_.get());
    for (auto& bullet : player_->GetBullets()) {
        collisionManager->AddCollider(bullet.get());
    }
}