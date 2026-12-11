#include "Object3d.h"
#include "../base/DirectXCommon.h"
#include "../base/SrvManager.h"
#include "../base/TextureManager.h"
#include "../scene/SceneManager.h"
#include "Camera.h"
#include "CameraManager.h"
#include "LightManager.h"
#include "Model.h"
#include "ModelManager.h"
#include "Object3dCommon.h"
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <cassert>
#include <fstream>
#include <numbers>
#ifdef USE_IMGUI
#include "../externals/imgui/imgui.h"
#endif // USE_IMGUI
#include <algorithm>
#include <cmath>

namespace MyEngine {
ModelData Object3d::LoadObjFile(const std::string& directoryPath, const std::string& filename)
{
    ModelData modelData; // 構築するmodelData

    Assimp::Importer importer;
    std::string filePath = directoryPath + "/" + filename;

    size_t lastSlash = filePath.find_last_of("/\\");
    std::string modelDirectory = (lastSlash != std::string::npos) ? filePath.substr(0, lastSlash) : directoryPath;

    const aiScene* scene = importer.ReadFile(filePath.c_str(), aiProcess_FlipWindingOrder | aiProcess_FlipUVs | aiProcess_Triangulate);
    assert(scene->HasMeshes());

    for (uint32_t meshIndex = 0; meshIndex < scene->mNumMeshes; ++meshIndex) {
        aiMesh* mesh = scene->mMeshes[meshIndex];
        assert(mesh->HasNormals());
        assert(mesh->HasTextureCoords(0));

        modelData.vertices.resize(mesh->mNumVertices); // 最初に頂点数分のメモリを確保しておく
        // メッシュ頂点データ
        for (uint32_t vertexIndex = 0; vertexIndex < mesh->mNumVertices; ++vertexIndex) {
            aiVector3D& position = mesh->mVertices[vertexIndex];
            aiVector3D& normal = mesh->mNormals[vertexIndex];
            aiVector3D& texcoord = mesh->mTextureCoords[0][vertexIndex];

            // 右手->左手
            modelData.vertices[vertexIndex].position = { -position.x, position.y, position.z, 1.0f };
            modelData.vertices[vertexIndex].normal = { -normal.x, normal.y, normal.z };
            modelData.vertices[vertexIndex].texcoord = { texcoord.x, texcoord.y };
        }

        // skinCluster構築
        for (uint32_t boneIndex = 0; boneIndex < mesh->mNumBones; ++boneIndex) {
            // jointごとの格納領域
            aiBone* bone = mesh->mBones[boneIndex];
            std::string jointName = bone->mName.C_Str();
            JointWeightData& jointWeightData = modelData.skinClusterData[jointName];

            // inverseBindePoseMatrixの抽出
            aiMatrix4x4 bindPoseMatrixAssimp = bone->mOffsetMatrix.Inverse();
            aiVector3D scale, translate;
            aiQuaternion rotate;
            bindPoseMatrixAssimp.Decompose(scale, rotate, translate);
            Matrix4x4 bindPoseMatirx = MakeAffineMatrix({ scale.x, scale.y, scale.z }, { rotate.x, -rotate.y, -rotate.z, rotate.w }, { -translate.x, translate.y, translate.z });
            jointWeightData.inverseBindPoseMatrix = Inverse(bindPoseMatirx);

            // weight情報取り出し
            for (uint32_t weightIndex = 0; weightIndex < bone->mNumWeights; ++weightIndex) {
                jointWeightData.vertexWeights.push_back({ bone->mWeights[weightIndex].mWeight, bone->mWeights[weightIndex].mVertexId });
            }
        }

        // Face解析
        for (uint32_t faceIndex = 0; faceIndex < mesh->mNumFaces; ++faceIndex) {
            aiFace& face = mesh->mFaces[faceIndex];
            assert(face.mNumIndices == 3);

            // vertex解析
            for (uint32_t element = 0; element < face.mNumIndices; ++element) {
                uint32_t vertexIndex = face.mIndices[element];
                modelData.indices.push_back(vertexIndex);
            }
        }
    }

    // マテリアる
    for (uint32_t materialIndex = 0; materialIndex < scene->mNumMaterials; ++materialIndex) {
        aiMaterial* material = scene->mMaterials[materialIndex];
        if (material->GetTextureCount(aiTextureType_DIFFUSE) != 0) {
            aiString texttureFilePath;
            material->GetTexture(aiTextureType_DIFFUSE, 0, &texttureFilePath);

            std::string texName = texttureFilePath.C_Str();
            modelData.material.textureFilePath = modelDirectory + "/" + texName;
        }
    }

    modelData.rootNode = ReadNode(scene->mRootNode);

    return modelData;
}

Node Object3d::ReadNode(aiNode* node)
{
    Node result;
    aiVector3D scale, translate;
    aiQuaternion rotate;
    node->mTransformation.Decompose(scale, rotate, translate);
    result.transfrom.scale = { scale.x, scale.y, scale.z };
    result.transfrom.rotate = { rotate.x, -rotate.y, -rotate.z, rotate.w }; // x軸反転、回転方向が逆なので軸を反転させる
    result.transfrom.translate = { -translate.x, translate.y, translate.z }; // x軸反転
    result.localMatrix = MakeAffineMatrix(result.transfrom.scale, result.transfrom.rotate, result.transfrom.translate);

    result.name = node->mName.C_Str(); // node名を格納
    result.childrem.resize(node->mNumChildren); // 子の数だけ確保

    for (uint32_t childIndex = 0; childIndex < node->mNumChildren; ++childIndex) {
        // 再帰関数
        result.childrem[childIndex] = ReadNode(node->mChildren[childIndex]);
    }

    return result;
}

void Object3d::Initialize()
{
    this->object3dCommon_ = Object3dCommon::GetInstance();

    this->winApp_ = WinApp::GetInstance();

    transform_ = { { 1.0f, 1.0f, 1.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } };
    cameraTransform_ = { { 1.0f, 1.0f, 1.0f }, { 0.3f, 0.0f, 0.0f }, { 0.0f, 4.0f, -10.0f } };

    TransMatrixResourceInitialize();
    CameraDataResourceInitialize();
}

void Object3d::Update()
{
    Camera* useCamera = CameraManager::GetInstance()->GetActiveCamera();

    // 1. アニメーションの更新
    if (animator_) {
        float deltaTime = SceneManager::GetInstance()->GetDeltaTime();
        animator_->Update(deltaTime);
    }

    // 2. ワールド行列の計算
    Matrix4x4 worldMatrix = MakeAffineMatrix(transform_.scale, transform_.rotate, transform_.translate);

    if (model_) {
        Matrix4x4 localMatrix = MakeIdentity4x4();
        if (animator_) {
            // アニメーターからルートジョイントの行列をもらう
            localMatrix = animator_->GetSkeleton().joints[animator_->GetSkeleton().root].skeletonSpaceMatrix;
        } else {
            localMatrix = model_->GetModelData().rootNode.localMatrix;
        }
        worldMatrix = Multiply(localMatrix, worldMatrix);
    }

    // 3. WVPなどの転送用行列計算
    Matrix4x4 worldViewProjectionMatrix = Multiply(worldMatrix, useCamera->GetViewProjectionMatrix());
    transformationMatrixData_->WVP = worldViewProjectionMatrix;
    transformationMatrixData_->world = worldMatrix;
    transformationMatrixData_->worldInverseTranspose = Transpose(Inverse(worldMatrix));
}

void Object3d::DrawImGui(const std::string& label)
{
#ifdef USE_IMGUI
    ImGui::Begin("Objects Control");
    ImGui::PushID(label.c_str());

    if (ImGui::CollapsingHeader(label.c_str(), ImGuiTreeNodeFlags_DefaultOpen)) {

        ImGui::Indent();

        ImGui::DragFloat3("Translate", &transform_.translate.x, 0.01f);
        ImGui::SliderAngle("RotateX", &transform_.rotate.x);
        ImGui::SliderAngle("RotateY", &transform_.rotate.y);
        ImGui::SliderAngle("RotateZ", &transform_.rotate.z);
        ImGui::Spacing();

        if (ImGui::CollapsingHeader("materialData")) {
            ImGui::Indent();
            Material* materialData = model_->GetMaterialData();
            bool isLighting = (materialData->enableEnvironmentMap != 0);
            if (ImGui::Checkbox("Enable Lighting (Unlit Texture)", &isLighting)) {
                materialData->enableEnvironmentMap = isLighting ? 1 : 0;
            }
            ImGui::DragFloat("evnironmentCoefficient", &materialData->evnironmentCoefficient, 0.01f);
            model_->SetMaterialDataEvnironmentCoefficient(materialData->evnironmentCoefficient);
            ImGui::Unindent();
        }

        ImGui::Unindent();
    }

    ImGui::PopID();
    ImGui::End();
#endif // USE_IMGUI
}

#ifdef USE_IMGUI
void Object3d::DrawSkeleton()
{
    // アニメーター（骨）が存在する場合のみ処理する
    if (animator_) {
        // 1. 描画する前に最新のジョイント行列から線の頂点データを更新
        animator_->UpdateSkeletonLines();

        // 2. Animatorが必要とするDirectXの情報をObject3dから取得
        auto cmdList = object3dCommon_->GetDxCommon()->GetCommandList();
        auto wvpAddress = transformationMatrixResource_->GetGPUVirtualAddress();

        // 3. アニメーター側の描画関数を呼び出す
        animator_->DrawSkeleton(cmdList, wvpAddress);
    }
}
#endif // USE_IMGUI

void Object3d::Draw()
{
    auto cmdList = object3dCommon_->GetDxCommon()->GetCommandList();
    auto lightManager = LightManager::GetInstance();

    // cs
    if (animator_) {
        // CS用パイプラインのセット
        object3dCommon_->PrepareCSObjectDraw();

        // CSを実行（頂点バッファを書き換える）
        model_->CSDraw(animator_->GetSkinCluster());

        // CSでの書き込み完了を待機するUAVバリアを発行
        D3D12_RESOURCE_BARRIER barrier = { };
        barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_UAV;
        barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
        // UAVとして書き込んだリソースを指定
        barrier.UAV.pResource = animator_->GetSkinCluster().outputVerticesResource.Get();
        cmdList->ResourceBarrier(1, &barrier);
    }

    // CSで計算済みなので通常のオブジェクト用で可。
    object3dCommon_->PrepareObjectDraw();

    // 座標/カメラ(分離するかは不明)
    cmdList->SetGraphicsRootConstantBufferView(1, transformationMatrixResource_->GetGPUVirtualAddress());
    cmdList->SetGraphicsRootConstantBufferView(4, cameraDataResourceModel_->GetGPUVirtualAddress());

    // ライト関連
    cmdList->SetGraphicsRootConstantBufferView(3, lightManager->GetDirectionalLightAddress());
    cmdList->SetGraphicsRootConstantBufferView(5, lightManager->GetPointLightAddress());
    cmdList->SetGraphicsRootConstantBufferView(6, lightManager->GetSpotLightAddress());

    // モデルを描画
    if (animator_) {
        model_->Draw(animator_->GetSkinCluster());
    } else {
        model_->Draw();
    }
}

void Object3d::SetModel(Model* model)
{
    this->model_ = model;

    if (this->model_) {
        // モデルがスキンデータを持っていれば、アニメーターコンポーネントを生成
        if (!this->model_->GetModelData().skinClusterData.empty()) {
            animator_ = std::make_unique<Animator>();
            animator_->Initialize(object3dCommon_, this->model_->GetModelData());
        } else {
            // 静的モデルならアニメーターは不要なので解放
            animator_ = nullptr;
        }
    }
}

void Object3d::SetModel(const std::string& filePath)
{
    // モデル検索してセット
    model_ = ModelManager::GetInstance()->FindModel(filePath);
}

void Object3d::TransMatrixResourceInitialize()
{
    transformationMatrixResource_ = object3dCommon_->GetDxCommon()->CreateBufferResource(sizeof(TransformationMatrix));

    // 書き込むためのアドレス取得
    transformationMatrixResource_->Map(0, nullptr, reinterpret_cast<void**>(&transformationMatrixData_));
    // 単位行列を書き込む
    transformationMatrixData_->WVP = MakeIdentity4x4();
    transformationMatrixData_->world = MakeIdentity4x4();
    transformationMatrixData_->worldInverseTranspose = MakeIdentity4x4();
}

void Object3d::CameraDataResourceInitialize()
{
    // sphere用のマテリアルリソースを作る
    cameraDataResourceModel_ = object3dCommon_->GetDxCommon()->CreateBufferResource(sizeof(CameraForGPU));

    // mapして書き込み
    cameraDataResourceModel_->Map(0, nullptr, reinterpret_cast<void**>(&cameraForGPUData_));
    // 今回は白を書き込んでみる
    cameraForGPUData_->worldPosition = cameraTransform_.translate;
}
}