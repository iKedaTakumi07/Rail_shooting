#include "Engine/base/Framework.h"
#include "Engine/base/Game.h"
#include <memory>
#include <wrl.h>

// windowsアプリでのエントリーポイント(main関数)
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
    std::unique_ptr<MyEngine::Framework> game;

    game = std::make_unique<MyEngine::Game>();

    game->Run();

    return 0;
}
