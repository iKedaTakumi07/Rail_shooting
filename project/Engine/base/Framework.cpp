#define DIRECTINPUT_VERSION 0x0800

#include "Framework.h"
#include "../2d/SpriteCommon.h"
#include "../3d/Camera.h"
#include "../3d/ModelCommon.h"
#include "../3d/Object3dCommon.h"
#include "../3d/Skybox/SkyBoxCommon.h"
#include "../io/Input.h"
#include "../scene/SceneManager.h"
#include "../scene/base/SceneFactory.h"
#include "DirectXCommon.h"
#include "SrvManager.h"
#include "WinApp.h"

#include "ImGuiManager.h"
#ifdef USE_IMGUI
#include "../externals/imgui/imgui.h"
#endif // USE_IMGUI

#include <wrl.h>

#include "../3d/CPUParticle/CPUParticleManager.h"
#include "../3d/GPUParticleManager.h"
#include "../3d/ModelManager.h"
#include "../audio/Audio.h"
#include "TextureManager.h"
#include <DbgHelp.h>
#include <strsafe.h>

#pragma comment(lib, "Dbghelp.lib")
#pragma comment(lib, "dxcompiler.lib")

namespace MyEngine {
static LONG WINAPI ExportDump(EXCEPTION_POINTERS* excption)
{
    SYSTEMTIME time;
    GetLocalTime(&time);
    wchar_t filePath[MAX_PATH] = { 0 };
    CreateDirectory(L"./Dumps", nullptr);
    StringCchPrintf(filePath, MAX_PATH, L"./Dumps/%04d-%02d%02d-%02d%02d.dmp", time.wYear, time.wMonth, time.wDay, time.wHour, time.wMinute);
    HANDLE dumpFileHandle = CreateFile(filePath, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_WRITE | FILE_SHARE_READ, 0, CREATE_ALWAYS, 0, 0);
    // processId とクラッシュの発生したthreadedを取得
    DWORD processId = GetCurrentProcessId();
    DWORD threadId = GetCurrentThreadId();
    // 設定情報を入力
    MINIDUMP_EXCEPTION_INFORMATION minidumpInformation { 0 };
    minidumpInformation.ThreadId = threadId;
    minidumpInformation.ExceptionPointers = excption;
    minidumpInformation.ClientPointers = TRUE;

    // Dumpを出力
    MiniDumpWriteDump(GetCurrentProcess(), processId, dumpFileHandle, MiniDumpNormal, &minidumpInformation, nullptr, nullptr);

    return EXCEPTION_EXECUTE_HANDLER;
}

void Framework::Initialize()
{
    // 誰も捕捉しなかった場合に、捕捉する関数を登録
    SetUnhandledExceptionFilter(ExportDump);

    WinApp::GetInstance()->Initialize();

    dxCommon_ = std::make_unique<DirectXCommon>();
    dxCommon_->Initialize();

    Input::GetInstance()->Initialize();

    srvManager_ = std::make_unique<SrvManager>();
    srvManager_->Initialize(dxCommon_.get());

    uint32_t index = dxCommon_->AllocateRTVIndex();
    offscreenSurface_ = std::make_unique<OffscreenSurface>();
    offscreenSurface_->Initialize(dxCommon_.get(), srvManager_.get(), index);

    uint32_t indexB = dxCommon_->AllocateRTVIndex(); // 新しいRTVインデックスを取得
    offscreenSurfaceB_ = std::make_unique<OffscreenSurface>();
    offscreenSurfaceB_->Initialize(dxCommon_.get(), srvManager_.get(), indexB);

    imguiManager_ = std::make_unique<ImGuiManager>();
    imguiManager_->Initialize(dxCommon_.get(), srvManager_.get());

    SpriteCommon::GetInstance()->Initialize(dxCommon_.get());

    Object3dCommon::GetInstance()->Initialize(dxCommon_.get(), srvManager_.get());

    LightManager::GetInstance()->Initialize();

    ModelCommon::GetInstance()->Initialize(dxCommon_.get());

    SkyBoxCommon::GetInstance()->Initialize(dxCommon_.get());

    CameraManager::GetInstance()->CreateCamera("Default");

    TextureManager::getInstance()->Initialize(dxCommon_.get(), srvManager_.get());
    ModelManager::GetInstance()->Initialize(dxCommon_.get());

    CPUParticleManager::GetInstance()->Initialize(dxCommon_.get(), srvManager_.get());
    CPUParticleManager::GetInstance()->SetDefaultCamera(CameraManager::GetInstance()->GetActiveCamera());

    GPUParticleManager::GetInstance()->Initialize(dxCommon_.get(), srvManager_.get());
    GPUParticleManager::GetInstance()->SetDefaultCamera(CameraManager::GetInstance()->GetActiveCamera());

    PostProcess::GetInstance()->Initialize(dxCommon_.get(), srvManager_.get());
    PostProcess::GetInstance()->SetsrvHandle(offscreenSurface_->GetSRVHandle());
    PostProcess::GetInstance()->SetDepthSrvHandle(offscreenSurface_->GetDepthSRVHandle());
    PostProcess::GetInstance()->SetDefaultCamera(CameraManager::GetInstance()->GetActiveCamera());

    Object3dCommon::GetInstance()->SetDefaultCamera(CameraManager::GetInstance()->GetActiveCamera());

    sceneFactory_ = std::make_unique<SceneFactory>(CameraManager::GetInstance()->GetActiveCamera());
    SceneManager::GetInstance()->SetSceneFactory(std::move(sceneFactory_));

    Audio::GetInstance()->Initialize();
}

void Framework::Run()
{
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

void Framework::Update()
{
    if (WinApp::GetInstance()->ProcessMessage()) {
        endRequst_ = true;
    }

    Input::GetInstance()->Update();

    Camera* camera = CameraManager::GetInstance()->GetActiveCamera();
    Vector3 cameraPos = camera->GetTranslate();
    Vector3 cameraRot = camera->GetRotate();

#ifdef USE_IMGUI
    ImGui::ShowDemoWindow();

    ImGui::Begin("Camera Debug");
    ImGui::DragFloat3("Position", &cameraPos.x, 0.1f);
    ImGui::DragFloat3("Rotation", &cameraRot.x, 0.01f);
    ImGui::End();

    LightManager::GetInstance()->DrawImGui();
#endif // USE_IMGUI

    camera->SetTranslate(cameraPos);
    camera->SetRotate(cameraRot);

    camera->Update();

    LightManager::GetInstance()->Update();

    CPUParticleManager::GetInstance()->Update();

    GPUParticleManager::GetInstance()->Update();
}

void Framework::Finalize()
{

    CloseHandle(dxCommon_->GetfenceEvent());

    TextureManager::getInstance()->Finalize();
    ModelManager::GetInstance()->Finalize();
    CPUParticleManager::GetInstance()->Finalize();

    imguiManager_->Finalize();
}

bool Framework::IsEndRequst()
{
    return endRequst_ || SceneManager::GetInstance()->IsEndRequested();
}
}