#include "CameraManager.h"
#include "../base/PostProcess.h"
#include "CPUParticle/CPUParticleManager.h"
#include "GPUParticleManager.h"
#include "Object3dCommon.h"
#include <cassert>

namespace MyEngine {
std::unique_ptr<CameraManager> CameraManager::instance_ = nullptr;

CameraManager* CameraManager::GetInstance()
{
    if (!instance_) {
        instance_ = std::make_unique<CameraManager>(ConstructorKey());
    }
    return instance_.get();
}

Camera* CameraManager::CreateCamera(const std::string& name)
{
    // 新規カメラを生成してマップへ登録
    auto camera = std::make_unique<Camera>();
    Camera* ptr = camera.get();
    cameras_[name] = std::move(camera);

    // 最初に登録されたカメラを自動でアクティブに設定
    if (!activeCamera_) {
        SetActiveCamera(name);
    }

    return ptr;
}

void CameraManager::AddCamera(const std::string& name, std::unique_ptr<Camera> camera)
{
    assert(camera != nullptr);
    cameras_[name] = std::move(camera);

    // アクティブカメラが未設定の場合は自動でアクティブに設定
    if (!activeCamera_) {
        SetActiveCamera(name);
    }
}

Camera* CameraManager::GetCamera(const std::string& name) const
{
    auto it = cameras_.find(name);
    if (it != cameras_.end()) {
        return it->second.get();
    }

    return nullptr;
}

void CameraManager::SetActiveCamera(const std::string& name)
{
    Camera* target = GetCamera(name);
    if (target) {
        activeCamera_ = target;
        activeCameraName_ = name;

        // 各描画システムのデフォルトカメラを更新
        Object3dCommon::GetInstance()->SetDefaultCamera(activeCamera_);
        PostProcess::GetInstance()->SetDefaultCamera(activeCamera_);
        GPUParticleManager::GetInstance()->SetDefaultCamera(activeCamera_);
        CPUParticleManager::GetInstance()->SetDefaultCamera(activeCamera_);
    }
}

void CameraManager::Update()
{
    // アクティブカメラが存在する場合のみ更新
    if (activeCamera_) {
        activeCamera_->Update();
    }
}

void CameraManager::Clear()
{
    cameras_.clear();
    activeCamera_ = nullptr;
    activeCameraName_ = "";
}
}