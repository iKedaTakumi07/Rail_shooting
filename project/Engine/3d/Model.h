#pragma once
#include "../base/Math.h"
#include <d3d12.h>
#include <string>
#include <wrl.h>

namespace MyEngine {
class ModelCommon;

/**
 * @brief 3Dモデルのメッシュ・マテリアルリソースおよび描画処理を管理するクラス
 *
 * 頂点・インデックス・マテリアル・スキニング情報の各バッファを保持し、
 * 通常モデル描画・スキンモデル描画・Compute Shader用描画を行う。
 */
class Model {
public:
    // --- ライフサイクル / 描画 ---
    /// <summary>
    /// OBJファイルを読み込み、各種GPUリソースを初期化する
    /// </summary>
    /// <param name="directorypath">モデルファイルが存在するディレクトリパス</param>
    /// <param name="filename">モデルファイル名</param>
    void Initialize(const std::string& directorypath, const std::string& filename);

    /// <summary>
    /// 通常モデルとして描画コマンドを発行する
    /// </summary>
    void Draw();

    /// <summary>
    /// スキニング済み頂点バッファを用いてモデルを描画する
    /// </summary>
    /// <param name="skinCluster">描画対象のスキンクラスター</param>
    void Draw(const SkinCluster& skinCluster);

    /// <summary>
    /// Compute Shaderによるスキニング演算を実行する
    /// </summary>
    /// <param name="skinCluster">スキニング対象のスキンクラスター</param>
    void CSDraw(const SkinCluster& skinCluster);

    /// <summary>
    /// 指定したスケルトン・モデルデータからスキンクラスターを生成する
    /// </summary>
    /// <param name="device">D3D12デバイス</param>
    /// <param name="skeleton">スケルトン情報</param>
    /// <param name="modelData">モデルデータ</param>
    /// <param name="descriptorHeap">SRV作成先のディスクリプタヒープ</param>
    /// <param name="descriptorSize">ディスクリプタサイズ</param>
    /// <returns>生成されたスキンクラスター</returns>
    SkinCluster CreateSkinCluster(const Microsoft::WRL::ComPtr<ID3D12Device>& device, const Skeleton& skeleton, const ModelData& modelData,
        const Microsoft::WRL::ComPtr<ID3D12DescriptorHeap>& descriptorHeap, uint32_t descriptorSize);

    // --- Getter ---
    /// <summary>
    /// マテリアルデータへのポインタを取得する
    /// </summary>
    /// <returns>マテリアルデータへのポインタ</returns>
    Material* GetMaterialData() const { return materialData_; }

    /// <summary>
    /// 読み込んだモデルデータを取得する
    /// </summary>
    /// <returns>モデルデータへの参照</returns>
    const ModelData& GetModelData() const { return modelData_; }

    // --- Setter ---
    /// <summary>
    /// モデルに適用するテクスチャのファイルパスを設定する
    /// </summary>
    /// <param name="textureFilePath">テクスチャのファイルパス</param>
    void SetTextureFilePath(const std::string& textureFilePath) { modelData_.material.textureFilePath = textureFilePath; }

    /// <summary>
    /// 環境マップ用テクスチャのファイルパスを設定する
    /// </summary>
    /// <param name="texturefilePath">環境マップテクスチャのファイルパス</param>
    void SetEvnTexturefilePath(const std::string& texturefilePath) { texturefilePath_ = texturefilePath; }

    /// <summary>
    /// マテリアルの環境マップ反射係数を設定する
    /// </summary>
    /// <param name="num">反射係数</param>
    void SetMaterialDataEvnironmentCoefficient(const float num) { materialData_->evnironmentCoefficient = num; }

    /// <summary>
    /// マテリアルの基本カラーを設定する
    /// </summary>
    /// <param name="color">RGBAカラー</param>
    void SetMaterialColor(const Vector4& color) { materialData_->color = color; }

private:
    // --- 内部初期化関数 ---
    /// <summary>
    /// 頂点バッファリソースおよびビューを初期化する
    /// </summary>
    void VertexResourceInitialize();

    /// <summary>
    /// インデックスバッファリソースおよびビューを初期化する
    /// </summary>
    void IndexResourceInitialize();

    /// <summary>
    /// マテリアル定数バッファリソースを初期化する
    /// </summary>
    void MaterialResourceInitialize();

    /// <summary>
    /// Compute Shaderスキニング用の頂点数定数バッファを初期化する
    /// </summary>
    void SkinningInformationResourceInitialize();

private:
    // --- 外部システム参照 ---
    ModelCommon* modelCommon_ = nullptr;

    // --- モデル・テクスチャ情報 ---
    ModelData modelData_;
    std::string texturefilePath_;

    // --- 頂点・インデックスリソース ---
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView_ { };
    VertexData* vertexData_ = nullptr;

    Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;
    D3D12_INDEX_BUFFER_VIEW indexBufferView_ { };
    uint32_t* indexData_ = nullptr;

    // --- マテリアル・スキニング定数バッファ ---
    Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
    Material* materialData_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12Resource> skinningInformationResource_;
};
}