#pragma once
#include "../base/Math.h"
#include "../externals/DirectXTex/DirectXTex.h"
#include "Animator.h"
#include "Model.h"
#include <assimp/scene.h>
#include <d3d12.h>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>
#include <wrl.h>

namespace MyEngine {
class WinApp;
class Object3dCommon;
class Camera;

/**
 * @brief 3Dオブジェクトの座標変換・モデル描画・アニメーションを管理するクラス
 *
 * ワールド変換行列・カメラデータの定数バッファを保持し、
 * Modelを用いた描画およびAnimatorを用いたスケルタルアニメーション制御を行う。
 */
class Object3d {
public:
    // --- 静的ユーティリティ ---
    /// <summary>
    /// Assimpを使用してOBJ/GLTF等のモデルファイルを読み込む
    /// </summary>
    /// <param name="directoryPath">モデルファイルがあるディレクトリパス</param>
    /// <param name="filename">モデルファイル名</param>
    /// <returns>読み込んだモデルデータ</returns>
    static ModelData LoadObjFile(const std::string& directoryPath, const std::string& filename);

    /// <summary>
    /// Assimpのノード階層を再帰的に読み込んでNode構造体へ変換する
    /// </summary>
    /// <param name="node">Assimpのノードポインタ</param>
    /// <returns>変換されたNodeデータ</returns>
    static Node ReadNode(aiNode* node);

    /// <summary>
    /// 4x4の単位行列を生成する
    /// </summary>
    /// <returns>単位行列</returns>
    Matrix4x4 MakeIdentity4x4()
    {
        Matrix4x4 num;
        num = { { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 } };
        return num;
    }

    // --- ライフサイクル / 描画 ---
    /// <summary>
    /// 3Dオブジェクトのトランスフォームと各種定数バッファを初期化する
    /// </summary>
    void Initialize();

    /// <summary>
    /// アニメーションおよびワールド変換・WVP行列を更新する
    /// </summary>
    void Update();

    /// <summary>
    /// 必要に応じてCompute Shaderスキニングを実行し、モデルを描画する
    /// </summary>
    void Draw();

    /// <summary>
    /// ImGuiでオブジェクトの座標やマテリアルを調整するUIを描画する
    /// </summary>
    /// <param name="label">ImGui上で表示する識別ラベル</param>
    void DrawImGui(const std::string& label);

#ifdef USE_IMGUI
    /// <summary>
    /// 内部のアニメーターを利用してスケルトンのボーン線を描画する
    /// </summary>
    void DrawSkeleton();
#endif

    // --- アニメーション制御 ---
    /// <summary>
    /// アニメーションファイルを読み込んで名前を付けて登録する
    /// </summary>
    /// <param name="dir">アニメーションファイルのディレクトリパス</param>
    /// <param name="file">アニメーションファイル名</param>
    /// <param name="name">登録するアニメーション名</param>
    void LoadAnimation(const std::string& dir, const std::string& file, const std::string& name)
    {
        if (animator_) {
            animator_->LoadAnimation(dir, file, name);
        }
    }

    /// <summary>
    /// 登録済みのアニメーションを再生する
    /// </summary>
    /// <param name="name">再生するアニメーション名</param>
    /// <param name="loop">ループ再生する場合は true</param>
    void PlayAnimation(const std::string& name, bool loop = true)
    {
        if (animator_) {
            animator_->PlayAnimation(name, loop);
        }
    }

    /// <summary>
    /// 現在再生中のアニメーションを停止する
    /// </summary>
    void StopAnimation()
    {
        if (animator_) {
            animator_->StopAnimation();
        }
    }

    // --- Getter ---
    /// <summary>
    /// スケール値を取得する
    /// </summary>
    /// <returns>スケールベクトルへの参照</returns>
    const Vector3& GetScale() const { return transform_.scale; }

    /// <summary>
    /// 回転角（ラジアン）を取得する
    /// </summary>
    /// <returns>回転ベクトルへの参照</returns>
    const Vector3& GetRotate() const { return transform_.rotate; }

    /// <summary>
    /// 平行移動座標を取得する
    /// </summary>
    /// <returns>座標ベクトルへの参照</returns>
    const Vector3& GetTranslate() const { return transform_.translate; }

    /// <summary>
    /// 保持しているアニメーターへのポインタを取得する
    /// </summary>
    /// <returns>Animatorへのポインタ（未生成時は nullptr）</returns>
    Animator* GetAnimator() const { return animator_.get(); }

    // --- Setter ---
    /// <summary>
    /// 描画に使用するモデルを設定し、スキンデータがあればアニメーターを生成する
    /// </summary>
    /// <param name="model">Modelへのポインタ</param>
    void SetModel(Model* model);

    /// <summary>
    /// モデルマネージャーからファイルパスで検索したモデルを設定する
    /// </summary>
    /// <param name="filePath">モデルファイルのパス</param>
    void SetModel(const std::string& filePath);

    /// <summary>
    /// スケール値を設定する
    /// </summary>
    /// <param name="scale">スケールベクトル</param>
    void SetScale(const Vector3& scale) { transform_.scale = scale; }

    /// <summary>
    /// 回転角（ラジアン）を設定する
    /// </summary>
    /// <param name="rotate">回転ベクトル</param>
    void SetRotate(const Vector3& rotate) { transform_.rotate = rotate; }

    /// <summary>
    /// 平行移動座標を設定する
    /// </summary>
    /// <param name="translate">座標ベクトル</param>
    void SetTranslate(const Vector3& translate) { transform_.translate = translate; }

    /// <summary>
    /// マテリアルのライティング・環境マップ有効フラグを設定する
    /// </summary>
    /// <param name="enable">有効にする場合は true</param>
    void SetEnableLighting(bool enable)
    {
        if (model_ && model_->GetMaterialData()) {
            model_->GetMaterialData()->enableEnvironmentMap = enable ? 1 : 0;
        }
    }

    /// <summary>
    /// マテリアルの環境マップ反射係数を設定する
    /// </summary>
    /// <param name="coefficient">反射係数</param>
    void SetEnvironmentCoefficient(float coefficient)
    {
        if (model_ && model_->GetMaterialData()) {
            model_->GetMaterialData()->evnironmentCoefficient = coefficient;
            model_->SetMaterialDataEvnironmentCoefficient(coefficient);
        }
    }

private:
    // --- 内部初期化関数 ---
    /// <summary>
    /// 座標変換行列用の定数バッファを初期化する
    /// </summary>
    void TransMatrixResourceInitialize();

    /// <summary>
    /// GPU側カメラ情報用の定数バッファを初期化する
    /// </summary>
    void CameraDataResourceInitialize();

private:
    // --- 外部システム参照 ---
    Object3dCommon* object3dCommon_ = nullptr;
    WinApp* winApp_ = nullptr;
    Model* model_ = nullptr;

    // --- コンポーネント ---
    std::unique_ptr<Animator> animator_ = nullptr;

    // --- トランスフォーム情報 ---
    Transform transform_ = { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } };
    Transform cameraTransform_;

    // --- 定数バッファリソース ---
    Microsoft::WRL::ComPtr<ID3D12Resource> transformationMatrixResource_;
    TransformationMatrix* transformationMatrixData_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12Resource> cameraDataResourceModel_;
    CameraForGPU* cameraForGPUData_ = nullptr;
};
}