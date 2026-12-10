#include "ModelManager.h"
#include "../base/DirectXCommon.h"
#include "Model.h"
#include "ModelCommon.h"
#include <cassert>

namespace MyEngine {
std::unique_ptr<ModelManager> ModelManager::instance_ = nullptr;
bool ModelManager::finalized_ = false;

void ModelManager::LoadModel(const std::string& filePath)
{
    if (models_.contains(filePath)) {
        return;
    }

    std::unique_ptr<Model> model = std::make_unique<Model>();
    model->Initialize("resources", filePath);

    models_.insert(std::make_pair(filePath, std::move(model)));
}

Model* ModelManager::FindModel(const std::string& filePath)
{
    if (models_.contains(filePath)) {
        return models_.at(filePath).get();
    }

    // 一致なし
    return nullptr;
}

ModelManager* ModelManager::GetInstance()
{
    // Finalize後に呼ばれた場合はエラー
    assert(!finalized_ && "ModelManager was already finalized!");

    if (instance_ == nullptr) {
        instance_ = std::make_unique<ModelManager>(ConstructorKey());
    }
    return instance_.get();
}

void ModelManager::Finalize()
{
    models_.clear(); // 解放
}

void ModelManager::Initialize(DirectXCommon* dxCommon)
{
    ModelCommon::GetInstance()->Initialize(dxCommon);
}
}