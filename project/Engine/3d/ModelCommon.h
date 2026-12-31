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

    // --- コンストラクタ / シングルトン管理 ---
    /// <summary>
    /// passkeyを受け取るコンストラクタ
    /// </summary>
    explicit ModelCommon(ConstructorKey) { }

    ModelCommon(const ModelCommon&) = delete;
    ModelCommon& operator=(const ModelCommon&) = delete;

    /// <summary>
    /// シングルトンインスタンスを取得する
    /// </summary>
    /// <returns>ModelCommonのインスタンス</returns>
    static ModelCommon* GetInstance();

    // --- ライフサイクル ---
    /// <summary>
    /// 共通利用するDirectXCommonへの参照を設定して初期化する
    /// </summary>
    /// <param name="dxCommon">DirectXCommonへのポインタ</param>
    void Initialize(DirectXCommon* dxCommon);

    // --- Getter ---
    /// <summary>
    /// 保持しているDirectXCommonを取得する
    /// </summary>
    /// <returns>DirectXCommonへのポインタ</returns>
    DirectXCommon* GetDxCommon() const { return dxCommon_; }

private:
    friend struct std::default_delete<ModelCommon>;

    /// <summary>
    /// デストラクタ
    /// </summary>
    ~ModelCommon() = default;

private:
    // --- 外部システム参照 ---
    DirectXCommon* dxCommon_ = nullptr;
};
}