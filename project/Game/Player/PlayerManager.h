#pragma once
#include "../OnCollison/Collider.h"
#include "MainBody/Player.h"
#include "UI/PlayerHUD.h"
#include <memory>

class PlayerManager {
public:
    void Initialize();
    void Update();
    void UpdateIntro(float progress);
    void UpdateClear();
    void UpdatePause();
    void Draw();
    void DrawImGui();
    void SpritDraw();

    // ゲッター/セッター
    Player* GetPlayer() const { return player_.get(); }

    void RegisterColliders(class CollisionManager* collisionManager);

private:
    std::unique_ptr<Player> player_;
    std::unique_ptr<PlayerHUD> playerHUD_;
};