#pragma once
#include "Model.h"
#include <map>
#include <memory>
#include <string>

namespace MyEngine {
class DirectXCommon;
class ModelCommon;

/**
 * @brief 読み込んだ3Dモデル（Model）を一元管理・キャッシュするシングルトンクラス
 *
 * ファイルパスをキーとしてモデルを読み込み・保持し、検索機能を提供する。
 */
class ModelManager {
public:
    /**
     * @brief ModelManagerのコンストラクタ呼び出しをクラス内部に制限するための鍵クラス
     */
    class ConstructorKey {
    private:
        ConstructorKey() = default;
        friend class ModelManager;
    };

    // --- コンストラクタ / シングルトン管理 ---
    /// <summary>
    /// passkeyを受け取るコンストラクタ
    /// </summary>
    explicit ModelManager(ConstructorKey) { }

    ModelManager(const ModelManager&) = delete;
    ModelManager& operator=(const ModelManager&) = delete;

    /// <summary>
    /// シングルトンインスタンスを取得する
    /// </summary>
    /// <returns>ModelManagerのインスタンス</returns>
    static ModelManager* GetInstance();

    // --- ライフサイクル ---
    /// <summary>
    /// モデル管理を初期化し、ModelCommonへDirectXCommonを渡す
    /// </summary>
    /// <param name="dxCommon">DirectXCommonへのポインタ</param>
    void Initialize(DirectXCommon* dxCommon);

    /// <summary>
    /// 保持している全モデルを解放して終了処理を行う
    /// </summary>
    void Finalize();

    // --- モデル管理 ---
    /// <summary>
    /// モデルファイルを読み込んでキャッシュに登録する
    /// </summary>
    /// <param name="filePath">モデルファイルのパス（resources配下）</param>
    void LoadModel(const std::string& filePath);

    /// <summary>
    /// キャッシュからモデルを検索する
    /// </summary>
    /// <param name="filePath">モデルファイルのパス</param>
    /// <returns>見つかったモデルへのポインタ（未登録時は nullptr）</returns>
    Model* FindModel(const std::string& filePath);

private:
    friend struct std::default_delete<ModelManager>;

    /// <summary>
    /// デストラクタ
    /// </summary>
    ~ModelManager() = default;

private:
    // --- シングルトン ---
    static std::unique_ptr<ModelManager> instance_;
    static bool finalized_;

    // --- 外部システム参照 ---
    ModelCommon* modelCommon_ = nullptr;

    // --- モデルデータコンテナ ---
    std::map<std::string, std::unique_ptr<Model>> models_;
};
}