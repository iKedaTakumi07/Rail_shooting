#define DIRECTINPUT_VERSION 0x0800

#include "Framework.h"
#include "../2d/SpriteCommon.h"
#include "../3d/CPUParticle/CPUParticleManager.h"
#include "../3d/Camera.h"
#include "../3d/GPUParticleManager.h"
#include "../3d/ModelCommon.h"
#include "../3d/ModelManager.h"
#include "../3d/Object3dCommon.h"
#include "../3d/Skybox/SkyBoxCommon.h"
#include "../audio/Audio.h"
#include "../io/Input.h"
#include "../scene/SceneManager.h"
#include "../scene/base/SceneFactory.h"
#include "DirectXCommon.h"
#include "ImGuiManager.h"
#include "SrvManager.h"
#include "TextureManager.h"
#include "WinApp.h"
#ifdef USE_IMGUI
#include "../externals/imgui/imgui.h"
#endif

#include <DbgHelp.h>
#include <strsafe.h>
#include <wrl.h>

#pragma comment(lib, "Dbghelp.lib")
#pragma comment(lib, "dxcompiler.lib")

namespace MyEngine {
static LONG WINAPI ExportDump(EXCEPTION_POINTERS* excption)
{
    // 現在時刻からダンプファイルパスを生成して作成
    SYSTEMTIME time;
    GetLocalTime(&time);
    wchar_t filePath[MAX_PATH] = { 0 };
    CreateDirectory(L"./Dumps", nullptr);
    StringCchPrintf(filePath, MAX_PATH, L"./Dumps/%04d-%02d%02d-%02d%02d.dmp", time.wYear, time.wMonth, time.wDay, time.wHour, time.wMinute);
    HANDLE dumpFileHandle = CreateFile(filePath, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_WRITE | FILE_SHARE_READ, 0, CREATE_ALWAYS, 0, 0);

    // プロセス・スレッド情報を設定してミニダンプを出力
    DWORD processId = GetCurrentProcessId();
    DWORD threadId = GetCurrentThreadId();
    MINIDUMP_EXCEPTION_INFORMATION minidumpInformation { 0 };
    minidumpInformation.ThreadId = threadId;
    minidumpInformation.ExceptionPointers = excption;
    minidumpInformation.ClientPointers = TRUE;

    MiniDumpWriteDump(GetCurrentProcess(), processId, dumpFileHandle, MiniDumpNormal, &minidumpInformation, nullptr, nullptr);
    return EXCEPTION_EXECUTE_HANDLER;
}

void Framework::Run()
{
    // 初期化・メインループ・終了処理を実行
    Initialize();

    while (true) {
        Update();

        if (IsEndRequst()) {
            break;
        }

        Draw();
    }

    Finalize();
}

void Framework::Initialize()
{
    // 未捕捉例外時のクラッシュダンプ出力を登録
    SetUnhandledExceptionFilter(ExportDump);

    // ウィンドウ・DirectX・入力・SRVマネージャーを初期化
    WinApp::GetInstance()->Initialize();

    dxCommon_ = std::make_unique<DirectXCommon>();
    dxCommon_->Initialize();

    Input::GetInstance()->Initialize();

    srvManager_ = std::make_unique<SrvManager>();
    srvManager_->Initialize(dxCommon_.get());

    // オフスクリーン描画サーフェス（メインおよび分離フィルター中間バッファ）を初期化
    uint32_t index = dxCommon_->AllocateRTVIndex();
    offscreenSurface_ = std::make_unique<OffscreenSurface>();
    offscreenSurface_->Initialize(dxCommon_.get(), srvManager_.get(), index);

    uint32_t indexB = dxCommon_->AllocateRTVIndex();
    offscreenSurfaceB_ = std::make_unique<OffscreenSurface>();
    offscreenSurfaceB_->Initialize(dxCommon_.get(), srvManager_.get(), indexB);

    // ImGuiおよび各描画共通システムを初期化
    imguiManager_ = std::make_unique<ImGuiManager>();
    imguiManager_->Initialize(dxCommon_.get(), srvManager_.get());

    SpriteCommon::GetInstance()->Initialize(dxCommon_.get());
    Object3dCommon::GetInstance()->Initialize(dxCommon_.get(), srvManager_.get());
    LightManager::GetInstance()->Initialize();
    ModelCommon::GetInstance()->Initialize(dxCommon_.get());
    SkyBoxCommon::GetInstance()->Initialize(dxCommon_.get());

    // デフォルトカメラ・リソースマネージャーを初期化
    CameraManager::GetInstance()->CreateCamera("Default");
    TextureManager::GetInstance()->Initialize(dxCommon_.get(), srvManager_.get());
    ModelManager::GetInstance()->Initialize(dxCommon_.get());

    // パーティクルマネージャーとポストプロセスを初期化
    CPUParticleManager::GetInstance()->Initialize(dxCommon_.get(), srvManager_.get());
    CPUParticleManager::GetInstance()->SetDefaultCamera(CameraManager::GetInstance()->GetActiveCamera());

    GPUParticleManager::GetInstance()->Initialize(dxCommon_.get(), srvManager_.get());
    GPUParticleManager::GetInstance()->SetDefaultCamera(CameraManager::GetInstance()->GetActiveCamera());

    PostProcess::GetInstance()->Initialize(dxCommon_.get(), srvManager_.get());
    PostProcess::GetInstance()->SetsrvHandle(offscreenSurface_->GetSRVHandle());
    PostProcess::GetInstance()->SetDepthSrvHandle(offscreenSurface_->GetDepthSRVHandle());
    PostProcess::GetInstance()->SetDefaultCamera(CameraManager::GetInstance()->GetActiveCamera());

    Object3dCommon::GetInstance()->SetDefaultCamera(CameraManager::GetInstance()->GetActiveCamera());

    // シーンファクトリーとオーディオを初期化
    sceneFactory_ = std::make_unique<SceneFactory>(CameraManager::GetInstance()->GetActiveCamera());
    SceneManager::GetInstance()->SetSceneFactory(std::move(sceneFactory_));

    Audio::GetInstance()->Initialize();
}

void Framework::Update()
{
    // ウィンドウメッセージ処理（終了通知があればフラグを立てる）
    if (WinApp::GetInstance()->ProcessMessage()) {
        endRequst_ = true;
    }

    // 入力状態を更新
    Input::GetInstance()->Update();

    // アクティブカメラの座標・回転を取得
    Camera* camera = CameraManager::GetInstance()->GetActiveCamera();
    Vector3 cameraPos = camera->GetTranslate();
    Vector3 cameraRot = camera->GetRotate();

#ifdef USE_IMGUI
    // デバッグ用ImGuiウィンドウを描画
    ImGui::ShowDemoWindow();

    ImGui::Begin("Camera Debug");
    ImGui::DragFloat3("Position", &cameraPos.x, 0.1f);
    ImGui::DragFloat3("Rotation", &cameraRot.x, 0.01f);
    ImGui::End();

    LightManager::GetInstance()->DrawImGui();
#endif

    // カメラ・ライト・パーティクルを更新
    camera->SetTranslate(cameraPos);
    camera->SetRotate(cameraRot);
    camera->Update();

    LightManager::GetInstance()->Update();
    CPUParticleManager::GetInstance()->Update();
    GPUParticleManager::GetInstance()->Update();
}

void Framework::Finalize()
{
    // フェンスイベントと各マネージャーのリソースを解放
    CloseHandle(dxCommon_->GetfenceEvent());

    TextureManager::GetInstance()->Finalize();
    ModelManager::GetInstance()->Finalize();
    CPUParticleManager::GetInstance()->Finalize();

    imguiManager_->Finalize();
}

bool Framework::IsEndRequst()
{
    return endRequst_ || SceneManager::GetInstance()->IsEndRequested();
}
}