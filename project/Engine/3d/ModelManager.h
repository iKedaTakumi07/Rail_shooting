#pragma once
#include <map>
#include <memory>
#include <string>

#include "Model.h"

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

    // passkeyを受け取るコンストラクタ
    explicit ModelManager(ConstructorKey) { }

    /// <summary>
    /// モデルファイルの読み込み
    /// </summary>
    /// <param name="filePath">モデルファイルのパス</param>
    void LoadModel(const std::string& filePath);

    /// <summary>
    /// モデルの検索
    /// </summary>
    /// <param name="filePath">モデルファイルのパス</param>
    /// <returns></returns>
    Model* FindModel(const std::string& filePath);

    // シングルトンインスタンスの取得
    static ModelManager* GetInstance();
    // 終了
    void Finalize();

    // 初期化
    void Initialize(DirectXCommon* dxCommon);

    ModelManager(const ModelManager&) = delete;
    ModelManager& operator=(const ModelManager&) = delete;

private:
    // ModelManager() = default;
    ~ModelManager() = default;

    friend struct std::default_delete<ModelManager>;

private:
    // モデルデータ
    std::map<std::string, std::unique_ptr<Model>> models_;
    ModelCommon* modelCommon_ = nullptr;

    static std::unique_ptr<ModelManager> instance_;
    static bool finalized_;
};
}