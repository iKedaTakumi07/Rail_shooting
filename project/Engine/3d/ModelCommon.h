#pragma once
#include "../base/DirectXCommon.h"
#include <memory>

namespace MyEngine {

/**
 * @brief 3Dモデル処理で共通利用するDirectXCommonへの参照を保持するシングルトンクラス
 */
class ModelCommon {
public:
    /**
     * @brief ModelCommonのコンストラクタ呼び出しをクラス内部に制限するための鍵クラス
     */
    class ConstructorKey {
    private:
        ConstructorKey() = default;
        friend class ModelCommon;
    };

    // passkeyを受け取るコンストラクタ
    explicit ModelCommon(ConstructorKey) { }

    // Singleton 取得
    static ModelCommon* GetInstance();

    void Initialize(DirectXCommon* dxCommon);

    ModelCommon(const ModelCommon&) = delete;
    ModelCommon& operator=(const ModelCommon&) = delete;
    DirectXCommon* GetDxCommon() const { return dxCommon_; }

private:
    ~ModelCommon() = default;

    friend struct std::default_delete<ModelCommon>;

private:
    DirectXCommon* dxCommon_ = nullptr;
};
}