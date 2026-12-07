#include "Game.h"

#include "D3dResourceLeakChecker.h"

#include "../3d/CPUParticle/CPUParticleManager.h"
#include "../3d/CPUParticle/ParticleEmitter.h"
#include "../3d/Object3dCommon.h"
#include "../io/Input.h"
#include "ImGuiManager.h"
#include "Logger.h"
#include "Math.h"
#include "SrvManager.h"

#include "../audio/Audio.h"
#include "StringUtility.h"
#include "TextureManager.h"

#include "../2d/Sprite.h"
#include "../2d/SpriteCommon.h"
#include "../3d/Model.h"
#include "../3d/ModelCommon.h"
#include "../3d/ModelManager.h"
#include "../3d/Object3d.h"

#include "../scene/SceneManager.h"
#include "../scene/base/BaseScene.h"
#include "../scene/base/SceneFactory.h"

namespace MyEngine {
void Game::Initialize()
{
    // 基底クラスの初期化処理
    Framework::Initialize();

    SceneManager::GetInstance()->ChangeScene("TITLE");
}

void Game::Update()
{
    Framework::GetImGuiManager()->Begin();

    // update/更新処理
    Framework::Update();

    SceneManager::GetInstance()->Update();
    PostProcess::GetInstance()->Update();

    Framework::GetImGuiManager()->End();
}

void Game::Draw()
{
    Framework::GetSrvManager()->PreDraw(); // srv表示

    // offScreenSurfaceを先だし
    OffscreenSurface* surfaceA = Framework::GetOffScreenSurface();
    OffscreenSurface* surfaceB = Framework::GetOffScreenSurfaceB();

    // 登録
    PostProcess::GetInstance()->BeginFrameSurfaces(surfaceA, surfaceB);

    surfaceA->PreDraw(true);
    // メインの描画
    SceneManager::GetInstance()->Draw();
    // 早期描画後に割り込み状態のまま終わっていたら閉じる
    PostProcess::GetInstance()->EndInterrupt();
    surfaceA->PostDraw();

    surfaceA->TransitionDepthToShaderResource();

    // =============================================
    // 早期描画を除いたポストエフェクトのバケツリレー(Ping-Pong Buffer)
    // =============================================
    PostProcess::GetInstance()->Execute(surfaceA, surfaceB);

    surfaceA->TransitionDepthToWritable();

    Framework::GetDirectXCommon()->PreDraw();

    // 最終結果を描画
    PostProcess::GetInstance()->DrawNormal();

    // 実際のcommandListのImGuiの描画コマンドを詰む
    Framework::GetImGuiManager()->Draw();
    Framework::GetDirectXCommon()->PostDraw();
}

void Game::Finalize()
{
    Framework::Finalize();

    SceneManager::GetInstance()->Finalize();
}
}