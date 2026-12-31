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
#include <algorithm>
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <cassert>
#include <cmath>
#include <fstream>
#include <numbers>
#ifdef USE_IMGUI
#include "../externals/imgui/imgui.h"
#endif

namespace MyEngine {
ModelData Object3d::LoadObjFile(const std::string& directoryPath, const std::string& filename)
{
    ModelData modelData;

    Assimp::Importer importer;
    std::string filePath = directoryPath + "/" + filename;

    size_t lastSlash = filePath.find_last_of("/\\");
    std::string modelDirectory = (lastSlash != std::string::npos) ? filePath.substr(0, lastSlash) : directoryPath;

    const aiScene* scene = importer.ReadFile(filePath.c_str(), aiProcess_FlipWindingOrder | aiProcess_FlipUVs | aiProcess_Triangulate);
    assert(scene->HasMeshes());

    // 各メッシュの頂点・スキニング・インデックス情報を解析
    for (uint32_t meshIndex = 0; meshIndex < scene->mNumMeshes; ++meshIndex) {
        aiMesh* mesh = scene->mMeshes[meshIndex];
        assert(mesh->HasNormals());
        assert(mesh->HasTextureCoords(0));

        // 頂点数分の領域を確保し、右手系から左手系へ変換して格納
        modelData.vertices.resize(mesh->mNumVertices);
        for (uint32_t vertexIndex = 0; vertexIndex < mesh->mNumVertices; ++vertexIndex) {
            aiVector3D& position = mesh->mVertices[vertexIndex];
            aiVector3D& normal = mesh->mNormals[vertexIndex];
            aiVector3D& texcoord = mesh->mTextureCoords[0][vertexIndex];

            modelData.vertices[vertexIndex].position = { -position.x, position.y, position.z, 1.0f };
            modelData.vertices[vertexIndex].normal = { -normal.x, normal.y, normal.z };
            modelData.vertices[vertexIndex].texcoord = { texcoord.x, texcoord.y };
        }

        // ボーン・ウェイト情報を抽出してskinClusterDataを構築
        for (uint32_t boneIndex = 0; boneIndex < mesh->mNumBones; ++boneIndex) {
            aiBone* bone = mesh->mBones[boneIndex];
            std::string jointName = bone->mName.C_Str();
            JointWeightData& jointWeightData = modelData.skinClusterData[jointName];

            // InverseBindPoseMatrixを算出
            aiMatrix4x4 bindPoseMatrixAssimp = bone->mOffsetMatrix.Inverse();
            aiVector3D scale, translate;
            aiQuaternion rotate;
            bindPoseMatrixAssimp.Decompose(scale, rotate, translate);
            Matrix4x4 bindPoseMatirx = MakeAffineMatrix({ scale.x, scale.y, scale.z }, { rotate.x, -rotate.y, -rotate.z, rotate.w }, { -translate.x, translate.y, translate.z });
            jointWeightData.inverseBindPoseMatrix = Inverse(bindPoseMatirx);

            // 頂点ウェイト情報を格納
            for (uint32_t weightIndex = 0; weightIndex < bone->mNumWeights; ++weightIndex) {
                jointWeightData.vertexWeights.push_back({ bone->mWeights[weightIndex].mWeight, bone->mWeights[weightIndex].mVertexId });
            }
        }

        // 三角形面インデックスを格納
        for (uint32_t faceIndex = 0; faceIndex < mesh->mNumFaces; ++faceIndex) {
            aiFace& face = mesh->mFaces[faceIndex];
            assert(face.mNumIndices == 3);

            for (uint32_t element = 0; element < face.mNumIndices; ++element) {
                uint32_t vertexIndex = face.mIndices[element];
                modelData.indices.push_back(vertexIndex);
            }
        }
    }

    // マテリアルから拡散反射テクスチャパスを取得
    for (uint32_t materialIndex = 0; materialIndex < scene->mNumMaterials; ++materialIndex) {
        aiMaterial* material = scene->mMaterials[materialIndex];
        if (material->GetTextureCount(aiTextureType_DIFFUSE) != 0) {
            aiString texttureFilePath;
            material->GetTexture(aiTextureType_DIFFUSE, 0, &texttureFilePath);

            std::string texName = texttureFilePath.C_Str();
            modelData.material.textureFilePath = modelDirectory + "/" + texName;
        }
    }

    // ノード階層を再帰的に読み込み
    modelData.rootNode = ReadNode(scene->mRootNode);

    return modelData;
}

Node Object3d::ReadNode(aiNode* node)
{
    Node result;
    aiVector3D scale, translate;
    aiQuaternion rotate;
    node->mTransformation.Decompose(scale, rotate, translate);

    // 左手系へ変換（X軸反転および回転方向の調整）
    result.transfrom.scale = { scale.x, scale.y, scale.z };
    result.transfrom.rotate = { rotate.x, -rotate.y, -rotate.z, rotate.w };
    result.transfrom.translate = { -translate.x, translate.y, translate.z };
    result.localMatrix = MakeAffineMatrix(result.transfrom.scale, result.transfrom.rotate, result.transfrom.translate);

    // ノード名と子ノードを再帰的に格納
    result.name = node->mName.C_Str();
    result.childrem.resize(node->mNumChildren);
    for (uint32_t childIndex = 0; childIndex < node->mNumChildren; ++childIndex) {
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

    // 変換行列・カメラ情報の定数バッファを初期化
    TransMatrixResourceInitialize();
    CameraDataResourceInitialize();
}

void Object3d::Update()
{
    Camera* useCamera = CameraManager::GetInstance()->GetActiveCamera();

    // アニメーションを更新
    if (animator_) {
        float deltaTime = SceneManager::GetInstance()->GetDeltaTime();
        animator_->Update(deltaTime);
    }

    // ワールド行列を計算（ルートジョイントまたはモデルのローカル行列を合成）
    Matrix4x4 worldMatrix = MakeAffineMatrix(transform_.scale, transform_.rotate, transform_.translate);
    if (model_) {
        Matrix4x4 localMatrix = MakeIdentity4x4();
        if (animator_) {
            localMatrix = animator_->GetSkeleton().joints[animator_->GetSkeleton().root].skeletonSpaceMatrix;
        } else {
            localMatrix = model_->GetModelData().rootNode.localMatrix;
        }
        worldMatrix = Multiply(localMatrix, worldMatrix);
    }

    // シェーダー転送用行列（WVP・World・逆転置行列）を更新
    Matrix4x4 worldViewProjectionMatrix = Multiply(worldMatrix, useCamera->GetViewProjectionMatrix());
    transformationMatrixData_->WVP = worldViewProjectionMatrix;
    transformationMatrixData_->world = worldMatrix;
    transformationMatrixData_->worldInverseTranspose = Transpose(Inverse(worldMatrix));
}

void Object3d::Draw()
{
    auto* cmdList = object3dCommon_->GetDxCommon()->GetCommandList();
    auto* lightManager = LightManager::GetInstance();

    // アニメーターが存在する場合はCompute Shaderでスキニングを実行
    if (animator_) {
        object3dCommon_->PrepareCSObjectDraw();
        model_->CSDraw(animator_->GetSkinCluster());

        // 頂点バッファへの書き込み完了を待機するUAVバリアを発行
        D3D12_RESOURCE_BARRIER barrier = { };
        barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_UAV;
        barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
        barrier.UAV.pResource = animator_->GetSkinCluster().outputVerticesResource.Get();
        cmdList->ResourceBarrier(1, &barrier);
    }

    // グラフィックスパイプラインを設定
    object3dCommon_->PrepareObjectDraw();

    // 座標・カメラ定数バッファを設定
    cmdList->SetGraphicsRootConstantBufferView(1, transformationMatrixResource_->GetGPUVirtualAddress());
    cmdList->SetGraphicsRootConstantBufferView(4, cameraDataResourceModel_->GetGPUVirtualAddress());

    // 各種ライトの定数バッファを設定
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
#endif
}

#ifdef USE_IMGUI
void Object3d::DrawSkeleton()
{
    if (animator_) {
        // 最新のジョイント行列からデバッグ線頂点を更新して描画
        animator_->UpdateSkeletonLines();
        auto* cmdList = object3dCommon_->GetDxCommon()->GetCommandList();
        auto wvpAddress = transformationMatrixResource_->GetGPUVirtualAddress();
        animator_->DrawSkeleton(cmdList, wvpAddress);
    }
}
#endif

void Object3d::SetModel(Model* model)
{
    this->model_ = model;

    if (this->model_) {
        // スキンデータを持つモデルならアニメーターを生成、静的モデルなら解放
        if (!this->model_->GetModelData().skinClusterData.empty()) {
            animator_ = std::make_unique<Animator>();
            animator_->Initialize(object3dCommon_, this->model_->GetModelData());
        } else {
            animator_ = nullptr;
        }
    }
}

void Object3d::SetModel(const std::string& filePath)
{
    // モデルマネージャーから検索して設定
    model_ = ModelManager::GetInstance()->FindModel(filePath);
}

void Object3d::TransMatrixResourceInitialize()
{
    // 座標変換行列用定数バッファを生成して単位行列で初期化
    transformationMatrixResource_ = object3dCommon_->GetDxCommon()->CreateBufferResource(sizeof(TransformationMatrix));
    transformationMatrixResource_->Map(0, nullptr, reinterpret_cast<void**>(&transformationMatrixData_));
    transformationMatrixData_->WVP = MakeIdentity4x4();
    transformationMatrixData_->world = MakeIdentity4x4();
    transformationMatrixData_->worldInverseTranspose = MakeIdentity4x4();
}

void Object3d::CameraDataResourceInitialize()
{
    // GPU側カメラ情報用定数バッファを生成して初期座標を書き込み
    cameraDataResourceModel_ = object3dCommon_->GetDxCommon()->CreateBufferResource(sizeof(CameraForGPU));
    cameraDataResourceModel_->Map(0, nullptr, reinterpret_cast<void**>(&cameraForGPUData_));
    cameraForGPUData_->worldPosition = cameraTransform_.translate;
}
}