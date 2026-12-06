#include "PlayerManager.h"
#include "../../Engine/2d/Sprite.h"
#include "../../Engine/3d/CameraManager.h"
#include "../OnCollison/CollisionManager.h"
#include "MainBody/Player.h"
#include "UI/PlayerHUD.h"

using namespace MyEngine;

void PlayerManager::Initialize()
{
    player_ = std::make_unique<Player>();
    player_->Initialize();

    playerHUD_ = std::make_unique<PlayerHUD>();
    playerHUD_->Initialize();
}

void PlayerManager::Update()
{
    if (player_) {
        player_->Update();
        if (playerHUD_) {
            playerHUD_->Update(player_->GetHudViewData(), CameraManager::GetInstance()->GetActiveCamera());
        }
    }
}

void PlayerManager::UpdateIntro(float progress)
{
    if (player_) {
        player_->UpdateIntro(progress);
        if (playerHUD_) {
            playerHUD_->Update(player_->GetHudViewData(), CameraManager::GetInstance()->GetActiveCamera());
        }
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
    if (player_ && playerHUD_) {
        playerHUD_->Draw(player_->ShouldDrawHud());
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