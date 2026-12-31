#pragma once
#include "../base/Math.h"
#include "Model.h"
#include <d3d12.h>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>
#include <wrl.h>

namespace MyEngine {
class Object3dCommon;

/**
 * @brief 3Dモデルのスケルタルアニメーションを管理・更新するクラス
 *
 * アニメーションデータの読み込み・再生・停止を制御し、
 * スケルトンおよびスキンクラスターの生成・行列更新を行う。
 */
class Animator {
public:
    // --- コンストラクタ / デストラクタ ---
    /// <summary>
    /// デフォルトコンストラクタ
    /// </summary>
    Animator() = default;

    /// <summary>
    /// デストラクタ
    /// </summary>
    ~Animator() = default;

    // --- ライフサイクル ---
    /// <summary>
    /// スケルトンとスキンクラスターを初期化する
    /// </summary>
    /// <param name="object3dCommon">Object3dCommonへのポインタ</param>
    /// <param name="modelData">初期化対象のモデルデータ</param>
    void Initialize(Object3dCommon* object3dCommon, const ModelData& modelData);

    /// <summary>
    /// アニメーションの再生時刻およびスケルトン・スキンクラスターの行列を更新する
    /// </summary>
    /// <param name="deltaTime">前フレームからの経過時間（秒）</param>
    void Update(float deltaTime);

    // --- アニメーション操作 ---
    /// <summary>
    /// アニメーションファイルを読み込んで名前付きで登録する
    /// </summary>
    /// <param name="directoryPath">ファイルが存在するディレクトリパス</param>
    /// <param name="filename">アニメーションファイル名</param>
    /// <param name="animName">登録するアニメーション名</param>
    void LoadAnimation(const std::string& directoryPath, const std::string& filename, const std::string& animName);

    /// <summary>
    /// 登録済みのアニメーションを再生する
    /// </summary>
    /// <param name="animName">再生するアニメーション名</param>
    /// <param name="loop">ループ再生するかどうか</param>
    void PlayAnimation(const std::string& animName, bool loop = true);

    /// <summary>
    /// 再生中のアニメーションを停止する
    /// </summary>
    void StopAnimation();

    // --- Getter ---
    /// <summary>
    /// 描画に使用するスキンクラスターを取得する
    /// </summary>
    /// <returns>スキンクラスターへの参照</returns>
    const SkinCluster& GetSkinCluster() const { return skinCluster_; }

    /// <summary>
    /// 現在のスケルトン情報を取得する
    /// </summary>
    /// <returns>スケルトンへの参照</returns>
    const Skeleton& GetSkeleton() const { return skeleton_; }

    /// <summary>
    /// アニメーション再生中かどうかを取得する
    /// </summary>
    /// <returns>再生中の場合は true</returns>
    bool IsAnimating() const { return isAnimating_; }

#ifdef USE_IMGUI
    // --- デバッグ描画（ボーン可視化） ---
    /// <summary>
    /// スケルトン線分描画用の頂点バッファを初期化する
    /// </summary>
    void InitializeSkeletonBuffer();

    /// <summary>
    /// 現在のジョイント階層からスケルトン線分の頂点データを更新する
    /// </summary>
    void UpdateSkeletonLines();

    /// <summary>
    /// スケルトンのボーン線をデバッグ描画する
    /// </summary>
    /// <param name="cmdList">描画コマンドリスト</param>
    /// <param name="wvpAddress">WVP行列定数バッファのGPU仮想アドレス</param>
    void DrawSkeleton(ID3D12GraphicsCommandList* cmdList, D3D12_GPU_VIRTUAL_ADDRESS wvpAddress);
#endif

private:
    // --- 内部データ構築 ---
    /// <summary>
    /// Assimpを使用してアニメーションファイルを直接読み込む
    /// </summary>
    /// <param name="directoryPath">ディレクトリパス</param>
    /// <param name="filename">ファイル名</param>
    /// <returns>読み込んだアニメーションデータ</returns>
    static Animation LoadAinmationFile(const std::string& directoryPath, const std::string& filename);

    /// <summary>
    /// ルートノードからスケルトン階層を構築する
    /// </summary>
    /// <param name="rootNode">モデルのルートノード</param>
    /// <returns>生成されたスケルトン</returns>
    Skeleton CreateSkeleton(const Node& rootNode);

    /// <summary>
    /// ノードからジョイントを再帰的に生成する
    /// </summary>
    /// <param name="node">対象ノード</param>
    /// <param name="parent">親ジョイントのインデックス</param>
    /// <param name="joints">ジョイント配列</param>
    /// <returns>生成したジョイントのインデックス</returns>
    int32_t CreateJoint(const Node& node, const std::optional<int32_t>& parent, std::vector<Joint>& joints);

    /// <summary>
    /// スキニング用の各種GPUバッファ・SRV・UAVを生成する
    /// </summary>
    /// <param name="device">D3D12デバイス</param>
    /// <param name="skeleton">対象のスケルトン</param>
    /// <param name="modelData">対象のモデルデータ</param>
    /// <returns>生成されたスキンクラスター</returns>
    SkinCluster CreateSkinCluster(const Microsoft::WRL::ComPtr<ID3D12Device>& device, const Skeleton& skeleton, const ModelData& modelData);

    // --- 内部行列更新 ---
    /// <summary>
    /// スケルトン内の全ジョイントのローカル・スケルトン空間行列を更新する
    /// </summary>
    /// <param name="skeleton">更新対象のスケルトン</param>
    void UpdateSkeleton(Skeleton& skeleton);

    /// <summary>
    /// スキンクラスターのマトリクスパレットをGPUバッファへ転送する
    /// </summary>
    /// <param name="skinCluster">更新対象のスキンクラスター</param>
    /// <param name="skeleton">参照するスケルトン</param>
    void UpdateSkinCluster(SkinCluster& skinCluster, Skeleton& skeleton);

    /// <summary>
    /// 指定時刻のアニメーション値を各ジョイントのトランスフォームへ適用する
    /// </summary>
    /// <param name="skeleton">適用対象のスケルトン</param>
    /// <param name="animation">再生中のアニメーションデータ</param>
    /// <param name="animationTime">現在の再生時刻（秒）</param>
    void ApplyAnimation(Skeleton& skeleton, const Animation& animation, float animationTime);

private:
    // --- 外部システム参照 ---
    Object3dCommon* object3dCommon_ = nullptr;

    // --- アニメーションデータ・再生状態 ---
    std::unordered_map<std::string, Animation> animation_;
    Animation* currentAnimation_ = nullptr;
    std::string currentAnimationName_ = "";
    float animationTime_ = 0.0f;
    bool isAnimating_ = false;
    bool isLoop_ = true;

    // --- スケルトン・スキンクラスター ---
    Skeleton skeleton_;
    SkinCluster skinCluster_;
    bool isSkinClusterDirty_ = true;

#ifdef USE_IMGUI
    // --- デバッグ描画リソース ---
    Microsoft::WRL::ComPtr<ID3D12Resource> skeletonVertexBuffer_;
    D3D12_VERTEX_BUFFER_VIEW skeletonVertexBufferView_ { };
    LineVertex* lineVertices_ = nullptr;
    uint32_t skeletonLineCount_ = 0;
#endif
};
}