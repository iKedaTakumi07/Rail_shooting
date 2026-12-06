#pragma once
#include "../OnCollison/Collider.h"
#include <memory>

class CollisionManager;
class Player;
class PlayerHUD;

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