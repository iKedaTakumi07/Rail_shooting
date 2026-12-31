#include "Game.h"

#include "D3dResourceLeakChecker.h"

#include "../2d/Sprite.h"
#include "../2d/SpriteCommon.h"
#include "../3d/CPUParticle/CPUParticleManager.h"
#include "../3d/CPUParticle/ParticleEmitter.h"
#include "../3d/Model.h"
#include "../3d/ModelCommon.h"
#include "../3d/ModelManager.h"
#include "../3d/Object3d.h"
#include "../3d/Object3dCommon.h"
#include "../audio/Audio.h"
#include "../io/Input.h"
#include "../scene/SceneManager.h"
#include "../scene/base/BaseScene.h"
#include "../scene/base/SceneFactory.h"
#include "ImGuiManager.h"
#include "Logger.h"
#include "Math.h"
#include "SrvManager.h"
#include "StringUtility.h"
#include "TextureManager.h"

namespace MyEngine {
void Game::Initialize()
{
    // 基底フレームワークを初期化
    Framework::Initialize();

    // 初期シーンをタイトルシーンに設定
    SceneManager::GetInstance()->ChangeScene("TITLE");
}

void Game::Update()
{
    // ImGuiの新規フレーム受付を開始
    Framework::GetImGuiManager()->Begin();

    // 基盤・シーン・ポストプロセスを更新
    Framework::Update();
    SceneManager::GetInstance()->Update();
    PostProcess::GetInstance()->Update();

    // ImGuiのフレーム受付を終了して描画データを構築
    Framework::GetImGuiManager()->End();
}

void Game::Draw()
{
    // 描画で使用するSRVディスクリプタヒープを設定
    Framework::GetSrvManager()->PreDraw();

    // オフスクリーン描画サーフェスを取得し、ポストプロセスへ登録
    OffscreenSurface* surfaceA = Framework::GetOffScreenSurface();
    OffscreenSurface* surfaceB = Framework::GetOffScreenSurfaceB();
    PostProcess::GetInstance()->BeginFrameSurfaces(surfaceA, surfaceB);

    // メインシーンをオフスクリーンサーフェスAへ描画
    surfaceA->PreDraw(true);
    SceneManager::GetInstance()->Draw();
    PostProcess::GetInstance()->EndInterrupt();
    surfaceA->PostDraw();

    // 深度バッファをシェーダーリソースへ遷移し、ポストエフェクト（Ping-Pong）を実行
    surfaceA->TransitionDepthToShaderResource();
    PostProcess::GetInstance()->Execute(surfaceA, surfaceB);
    surfaceA->TransitionDepthToWritable();

    // バックバッファへ最終結果とImGuiを描画して提示
    Framework::GetDirectXCommon()->PreDraw();
    PostProcess::GetInstance()->DrawNormal();
    Framework::GetImGuiManager()->Draw();
    Framework::GetDirectXCommon()->PostDraw();
}

void Game::Finalize()
{
    // 基底フレームワークとシーンマネージャーを終了
    Framework::Finalize();
    SceneManager::GetInstance()->Finalize();
}
}