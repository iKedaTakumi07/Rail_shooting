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
    Matrix4x4 MakeIdentity4x4()
    {
        Matrix4x4 num;
        num = { { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 } };
        return num;
    }

public:
    static ModelData LoadObjFile(const std::string& directoryPath, const std::string& filename);
    static Node ReadNode(aiNode* node);

    // 初期化
    void Initialize();

    void Update();

    void DrawImGui(const std::string& label);

#ifdef USE_IMGUI
    // 内部のアニメーターに骨の描画を依頼する
    void DrawSkeleton();
#endif // USE_IMGUI

    // 更新
    void Draw();

    // Setter
    void SetModel(Model* model);
    void SetScale(const Vector3& scale) { transform_.scale = scale; }
    void SetRotate(const Vector3& rotate) { transform_.rotate = rotate; }
    void SetTranslate(const Vector3& translate) { transform_.translate = translate; }
    void SetModel(const std::string& filePath);

    void SetEnableLighting(bool enable)
    {
        if (model_ && model_->GetMaterialData()) {
            model_->GetMaterialData()->enableEnvironmentMap = enable ? 1 : 0;
        }
    }
    void SetEnvironmentCoefficient(float coefficient)
    {
        if (model_ && model_->GetMaterialData()) {
            model_->GetMaterialData()->evnironmentCoefficient = coefficient;
            model_->SetMaterialDataEvnironmentCoefficient(coefficient);
        }
    }

    // アニメーション命令
    void LoadAnimation(const std::string& dir, const std::string& file, const std::string& name)
    {
        if (animator_)
            animator_->LoadAnimation(dir, file, name);
    }
    void PlayAnimation(const std::string& name, bool loop = true)
    {
        if (animator_)
            animator_->PlayAnimation(name, loop);
    }
    void StopAnimation()
    {
        if (animator_)
            animator_->StopAnimation();
    }

    // 外部からボーン情報を覗きたい時用のゲッター
    Animator* GetAnimator() const { return animator_.get(); }

    // Getter
    const Vector3& GetScale() const { return transform_.scale; }
    const Vector3& GetRotate() const { return transform_.rotate; }
    const Vector3& GetTranslate() const { return transform_.translate; }

private:
    void TransMatrixResourceInitialize();
    void CameraDataResourceInitialize();

    Object3dCommon* object3dCommon_ = nullptr;
    WinApp* winApp_ = nullptr;
    Model* model_ = nullptr;

    // バッファリソース
    TransformationMatrix* transformationMatrixData_;
    // model用のtransformMatrix用のリソースを作る
    Microsoft::WRL::ComPtr<ID3D12Resource> transformationMatrixResource_;

    Microsoft::WRL::ComPtr<ID3D12Resource> cameraDataResourceModel_;
    CameraForGPU* cameraForGPUData_ = nullptr;

    // アニメーションこれ一本
    std::unique_ptr<Animator> animator_ = nullptr;

    Transform transform_ = { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } };
    Transform cameraTransform_;
};
}