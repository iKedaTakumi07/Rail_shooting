#include "ModelManager.h"
#include "../base/DirectXCommon.h"
#include "Model.h"
#include "ModelCommon.h"
#include <cassert>

namespace MyEngine {
std::unique_ptr<ModelManager> ModelManager::instance_ = nullptr;
bool ModelManager::finalized_ = false;

ModelManager* ModelManager::GetInstance()
{
    // Finalize後に呼ばれた場合はエラー
    assert(!finalized_ && "ModelManager was already finalized!");

    if (instance_ == nullptr) {
        instance_ = std::make_unique<ModelManager>(ConstructorKey());
    }
    return instance_.get();
}

void ModelManager::Initialize(DirectXCommon* dxCommon)
{
    // ModelCommonへDirectXCommonの参照を設定
    ModelCommon::GetInstance()->Initialize(dxCommon);
}

void ModelManager::Finalize()
{
    // 保持している全モデルリソースを解放
    models_.clear();
}

void ModelManager::LoadModel(const std::string& filePath)
{
    // すでに読み込み済みの場合はスキップ
    if (models_.contains(filePath)) {
        return;
    }

    // モデルを生成・初期化してマップへ登録
    std::unique_ptr<Model> model = std::make_unique<Model>();
    model->Initialize("resources", filePath);

    models_.insert(std::make_pair(filePath, std::move(model)));
}

Model* ModelManager::FindModel(const std::string& filePath)
{
    // キーに一致するモデルが存在すれば返す
    if (models_.contains(filePath)) {
        return models_.at(filePath).get();
    }

    return nullptr;
}
}