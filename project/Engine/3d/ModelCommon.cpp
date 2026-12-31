#include "ModelCommon.h"

namespace MyEngine {
ModelCommon* ModelCommon::GetInstance()
{
    static std::unique_ptr<ModelCommon> instance = std::make_unique<ModelCommon>(ConstructorKey());

    return instance.get();
}

void ModelCommon::Initialize(DirectXCommon* dxCommon)
{
    // 共通利用するDirectXCommonのポインタを保持
    dxCommon_ = dxCommon;
}
}