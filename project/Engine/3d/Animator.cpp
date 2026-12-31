#include "Animator.h"
#include "../base/DirectXCommon.h"
#include "../base/SrvManager.h"
#include "../scene/SceneManager.h"
#include "Object3dCommon.h"
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <cassert>
#include <cmath>

namespace MyEngine {
void Animator::Initialize(Object3dCommon* object3dCommon, const ModelData& modelData)
{
    object3dCommon_ = object3dCommon;

    // スケルトンとスキンクラスターの初期構築
    skeleton_ = CreateSkeleton(modelData.rootNode);
    auto device = object3dCommon_->GetDxCommon()->GetDevice();
    skinCluster_ = CreateSkinCluster(device, skeleton_, modelData);

#ifdef USE_IMGUI
    InitializeSkeletonBuffer();
#endif
    isSkinClusterDirty_ = true;
}

void Animator::Update(float deltaTime)
{
    // 再生中であれば再生時刻を進めてジョイントへアニメーションを適用
    if (isAnimating_ && currentAnimation_) {
        animationTime_ += deltaTime;
        if (isLoop_) {
            animationTime_ = std::fmod(animationTime_, currentAnimation_->duration);
        } else {
            if (animationTime_ >= currentAnimation_->duration) {
                animationTime_ = currentAnimation_->duration;
                isAnimating_ = false;
            }
        }
        ApplyAnimation(skeleton_, *currentAnimation_, animationTime_);
        isSkinClusterDirty_ = true;
    }

    // 姿勢変化時のみスケルトンとスキンクラスターの行列を更新
    if (isSkinClusterDirty_) {
        UpdateSkeleton(skeleton_);
        UpdateSkinCluster(skinCluster_, skeleton_);
        isSkinClusterDirty_ = false;
    }

#ifdef USE_IMGUI
    UpdateSkeletonLines();
#endif
}

void Animator::UpdateSkeleton(Skeleton& skeleton)
{
    // 全ジョイントのローカル行列とスケルトン空間行列を親から順に更新
    for (Joint& joint : skeleton.joints) {
        joint.localMatrix = MakeAffineMatrix(joint.transform.scale, joint.transform.rotate, joint.transform.translate);
        if (joint.parent) {
            joint.skeletonSpaceMatrix = joint.localMatrix * skeleton.joints[*joint.parent].skeletonSpaceMatrix;
        } else {
            joint.skeletonSpaceMatrix = joint.localMatrix;
        }
    }
}

void Animator::UpdateSkinCluster(SkinCluster& skinCluster, Skeleton& skeleton)
{
    for (size_t jointIndex = 0; jointIndex < skeleton.joints.size(); ++jointIndex) {
        assert(jointIndex < skinCluster.inverseBindPoseMatrices.size());

        // 逆バインドポーズ行列と現在のスケルトン空間行列からパレット行列を算出
        Matrix4x4 currentPaletteMatrix = skinCluster.inverseBindPoseMatrices[jointIndex] * skeleton.joints[jointIndex].skeletonSpaceMatrix;

        // 前回フレームから変化がない場合は転送をスキップ
        if (AreMatricesEqual(currentPaletteMatrix, skinCluster.lastPaletteMatrices[jointIndex])) {
            continue;
        }

        // GPUバッファへパレット行列および法線変換用の逆転置行列を書き込み
        skinCluster.mappedPalette[jointIndex].skeletonSpaceMatrix = currentPaletteMatrix;
        skinCluster.mappedPalette[jointIndex].skeletonSpaceInverseTransposeMatrix = Transpose(Inverse(currentPaletteMatrix));

        // 比較用の過去行列を更新
        skinCluster.lastPaletteMatrices[jointIndex] = currentPaletteMatrix;
    }
}

Animation Animator::LoadAinmationFile(const std::string& directoryPath, const std::string& filename)
{
    Animation animation;

    // Assimpでファイルを読み込み、先頭のアニメーションを取得
    Assimp::Importer importer;
    std::string filePath = directoryPath + "/" + filename;
    const aiScene* scene = importer.ReadFile(filePath.c_str(), 0);
    assert(scene->mNumAnimations != 0);
    aiAnimation* animationAssimp = scene->mAnimations[0];
    // 時間の単位を秒に変換
    animation.duration = float(animationAssimp->mDuration / animationAssimp->mTicksPerSecond);

    // 各ノードのアニメーションチャンネルを解析
    for (uint32_t channelIndex = 0; channelIndex < animationAssimp->mNumChannels; ++channelIndex) {
        aiNodeAnim* nodeAnimatonAssimp = animationAssimp->mChannels[channelIndex];
        NodeAnimation& nodeAnimation = animation.nodeAnimations[nodeAnimatonAssimp->mNodeName.C_Str()];

        // 平行移動キーフレームの読み込み（右手系から左手系へ変換）
        for (uint32_t keyIndex = 0; keyIndex < nodeAnimatonAssimp->mNumPositionKeys; ++keyIndex) {
            aiVectorKey& keyAssimp = nodeAnimatonAssimp->mPositionKeys[keyIndex];
            keyframeVector3 keyframe;
            keyframe.time = float(keyAssimp.mTime / animationAssimp->mTicksPerSecond);
            keyframe.value = { -keyAssimp.mValue.x, keyAssimp.mValue.y, keyAssimp.mValue.z };
            nodeAnimation.translate.keyframes.push_back(keyframe);
        }

        // 回転キーフレームの読み込み（右手系から左手系へ変換）
        for (uint32_t keyIndex = 0; keyIndex < nodeAnimatonAssimp->mNumRotationKeys; ++keyIndex) {
            aiQuatKey& keyAssimp = nodeAnimatonAssimp->mRotationKeys[keyIndex];
            keyframeQuaternion keyframe;
            keyframe.time = float(keyAssimp.mTime / animationAssimp->mTicksPerSecond);
            keyframe.value = {
                keyAssimp.mValue.x,
                -keyAssimp.mValue.y,
                -keyAssimp.mValue.z,
                keyAssimp.mValue.w
            };
            nodeAnimation.rotate.keyframes.push_back(keyframe);
        }

        // スケールキーフレームの読み込み
        for (uint32_t keyIndex = 0; keyIndex < nodeAnimatonAssimp->mNumScalingKeys; ++keyIndex) {
            aiVectorKey& keyAssimp = nodeAnimatonAssimp->mScalingKeys[keyIndex];
            keyframeVector3 keyframe;
            keyframe.time = float(keyAssimp.mTime / animationAssimp->mTicksPerSecond);
            keyframe.value = { keyAssimp.mValue.x, keyAssimp.mValue.y, keyAssimp.mValue.z };
            nodeAnimation.scale.keyframes.push_back(keyframe);
        }
    }

    return animation;
}

void Animator::LoadAnimation(const std::string& directoryPath, const std::string& filename, const std::string& animName)
{
    // 同名アニメーションがすでに登録されている場合はスキップ
    if (animation_.find(animName) != animation_.end()) {
        return;
    }

    // アニメーションファイルを読み込んで登録
    animation_[animName] = LoadAinmationFile(directoryPath, filename);
}

void Animator::PlayAnimation(const std::string& animName, bool loop)
{
    auto it = animation_.find(animName);
    assert(it != animation_.end() && "指定されたアニメーションはロードされていません。");

    // 再生状態と対象アニメーションを設定
    currentAnimation_ = &it->second;
    currentAnimationName_ = animName;
    animationTime_ = 0.0f;
    isAnimating_ = true;
    isLoop_ = loop;
    isSkinClusterDirty_ = true;
}

void Animator::StopAnimation()
{
    isAnimating_ = false;
    currentAnimation_ = nullptr;
    currentAnimationName_ = "";
    animationTime_ = 0.0f;
}

void Animator::ApplyAnimation(Skeleton& skeleton, const Animation& animation, float animationTime)
{
    // 各ジョイントに対応するアニメーションチャンネルがあれば補間値を適用
    for (Joint& joint : skeleton.joints) {
        if (auto it = animation.nodeAnimations.find(joint.name); it != animation.nodeAnimations.end()) {
            const NodeAnimation& rootNodeAnimaiton = (*it).second;
            joint.transform.translate = CalculateValue(rootNodeAnimaiton.translate.keyframes, animationTime);
            joint.transform.rotate = CalculateValue(rootNodeAnimaiton.rotate.keyframes, animationTime);
            joint.transform.scale = CalculateValue(rootNodeAnimaiton.scale.keyframes, animationTime);
        }
    }
}

Skeleton Animator::CreateSkeleton(const Node& rootNode)
{
    Skeleton skeleton;
    skeleton.root = CreateJoint(rootNode, { }, skeleton.joints);

    // 名前からジョイントインデックスを引けるマップを構築
    for (const Joint& joint : skeleton.joints) {
        skeleton.jointMap.emplace(joint.name, joint.index);
    }

    return skeleton;
}

int32_t Animator::CreateJoint(const Node& node, const std::optional<int32_t>& parent, std::vector<Joint>& joints)
{
    Joint joint;
    joint.name = node.name;
    joint.localMatrix = node.localMatrix;
    joint.skeletonSpaceMatrix = MakeIdentity4x4();
    joint.transform = node.transfrom;
    joint.index = int32_t(joints.size());
    joint.parent = parent;
    joints.push_back(joint);

    // 子ノードを再帰的にジョイント化し、子インデックスを登録
    for (const Node& child : node.childrem) {
        int32_t childIndex = CreateJoint(child, joint.index, joints);
        joints[joint.index].childern.push_back(childIndex);
    }

    return joint.index;
}

SkinCluster Animator::CreateSkinCluster(const Microsoft::WRL::ComPtr<ID3D12Device>& device, const Skeleton& skeleton, const ModelData& modelData)
{
    SkinCluster skinCluster;

    // マトリクスパレット用リソースの確保とマップ
    skinCluster.paletteResource = object3dCommon_->GetDxCommon()->CreateBufferResource(sizeof(WellForGPU) * skeleton.joints.size());
    WellForGPU* mappedPalette = nullptr;
    skinCluster.paletteResource->Map(0, nullptr, reinterpret_cast<void**>(&mappedPalette));
    skinCluster.mappedPalette = { mappedPalette, skeleton.joints.size() };

    uint32_t srvIndex = object3dCommon_->GetSrvManager()->Allocate();
    skinCluster.paletteSrvHandel.first = object3dCommon_->GetSrvManager()->GetCPUDescriptorHandle(srvIndex);
    skinCluster.paletteSrvHandel.second = object3dCommon_->GetSrvManager()->GetGPUDescriptorHandle(srvIndex);
    object3dCommon_->GetSrvManager()->CreateSRVforStructuredBuffer(
        srvIndex,
        skinCluster.paletteResource.Get(),
        static_cast<UINT>(skeleton.joints.size()),
        sizeof(WellForGPU));

    // パレット用SRVを作成
    D3D12_SHADER_RESOURCE_VIEW_DESC paletteSrvDesc { };
    paletteSrvDesc.Format = DXGI_FORMAT_UNKNOWN;
    paletteSrvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    paletteSrvDesc.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;
    paletteSrvDesc.Buffer.FirstElement = 0;
    paletteSrvDesc.Buffer.Flags = D3D12_BUFFER_SRV_FLAG_NONE;
    paletteSrvDesc.Buffer.NumElements = UINT(skeleton.joints.size());
    paletteSrvDesc.Buffer.StructureByteStride = sizeof(WellForGPU);
    device->CreateShaderResourceView(skinCluster.paletteResource.Get(), &paletteSrvDesc, skinCluster.paletteSrvHandel.first);

    // 頂点インフルエンス用リソースの確保とゼロ初期化
    skinCluster.influenceResource = object3dCommon_->GetDxCommon()->CreateBufferResource(sizeof(VertexInfluence) * modelData.vertices.size());
    VertexInfluence* mappedInfluence = nullptr;
    skinCluster.influenceResource->Map(0, nullptr, reinterpret_cast<void**>(&mappedInfluence));
    std::memset(mappedInfluence, 0, sizeof(VertexInfluence) * modelData.vertices.size());
    skinCluster.mappedInfluence = { mappedInfluence, modelData.vertices.size() };

    // インフルエンス用VBVの作成
    skinCluster.influenceResourceView.BufferLocation = skinCluster.influenceResource->GetGPUVirtualAddress();
    skinCluster.influenceResourceView.SizeInBytes = UINT(sizeof(VertexInfluence) * modelData.vertices.size());
    skinCluster.influenceResourceView.StrideInBytes = sizeof(VertexInfluence);

    // 逆バインドポーズ行列とキャッシュ用行列を単位行列で初期化
    skinCluster.inverseBindPoseMatrices.resize(skeleton.joints.size());
    skinCluster.lastPaletteMatrices.resize(skeleton.joints.size());
    for (size_t i = 0; i < skeleton.joints.size(); ++i) {
        skinCluster.inverseBindPoseMatrices[i] = MakeIdentity4x4();
        skinCluster.lastPaletteMatrices[i] = MakeIdentity4x4();
    }

    // モデルのスキンクラスター情報を解析し、逆バインドポーズ行列と頂点ウェイトを設定
    for (const auto& JointWeightData : modelData.skinClusterData) {
        auto it = skeleton.jointMap.find(JointWeightData.first);
        if (it == skeleton.jointMap.end()) {
            continue;
        }
        skinCluster.inverseBindPoseMatrices[(*it).second] = JointWeightData.second.inverseBindPoseMatrix;
        for (const auto& VertexWeight : JointWeightData.second.vertexWeights) {
            auto& currentInfluence = skinCluster.mappedInfluence[VertexWeight.vertexIndex];
            for (uint32_t index = 0; index < kNumMaxInfluence; index++) {
                if (currentInfluence.weights[index] == 0.0f) {
                    currentInfluence.weights[index] = VertexWeight.weight;
                    currentInfluence.jointIndices[index] = (*it).second;
                    break;
                }
            }
        }
    }

    // Compute Shaderスキニング出力用のUAV頂点バッファを作成
    uint32_t numVertices = static_cast<uint32_t>(modelData.vertices.size());
    UINT sizeInBytes = sizeof(VertexData) * numVertices;

    D3D12_HEAP_PROPERTIES uploadHeapProps { };
    uploadHeapProps.Type = D3D12_HEAP_TYPE_DEFAULT;

    D3D12_RESOURCE_DESC resDesc { };
    resDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    resDesc.Width = sizeInBytes;
    resDesc.Height = 1;
    resDesc.DepthOrArraySize = 1;
    resDesc.MipLevels = 1;
    resDesc.Format = DXGI_FORMAT_UNKNOWN;
    resDesc.SampleDesc.Count = 1;
    resDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    resDesc.Flags = D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;

    HRESULT hr = device->CreateCommittedResource(
        &uploadHeapProps,
        D3D12_HEAP_FLAG_NONE,
        &resDesc,
        D3D12_RESOURCE_STATE_COMMON,
        nullptr,
        IID_PPV_ARGS(&skinCluster.outputVerticesResource));
    assert(SUCCEEDED(hr));

    skinCluster.outputVerticesBufferView.BufferLocation = skinCluster.outputVerticesResource->GetGPUVirtualAddress();
    skinCluster.outputVerticesBufferView.SizeInBytes = sizeInBytes;
    skinCluster.outputVerticesBufferView.StrideInBytes = sizeof(VertexData);

    return skinCluster;
}

#ifdef USE_IMGUI
void Animator::InitializeSkeletonBuffer()
{
    // 最大100本分のボーン線分を格納する頂点バッファをアップロードヒープに作成
    uint32_t maxLines = 100;
    uint32_t bufferSize = sizeof(LineVertex) * maxLines * 2;

    D3D12_HEAP_PROPERTIES heapProps { };
    heapProps.Type = D3D12_HEAP_TYPE_UPLOAD;

    D3D12_RESOURCE_DESC resDesc { };
    resDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    resDesc.Width = bufferSize;
    resDesc.Height = 1;
    resDesc.DepthOrArraySize = 1;
    resDesc.MipLevels = 1;
    resDesc.Format = DXGI_FORMAT_UNKNOWN;
    resDesc.SampleDesc.Count = 1;
    resDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

    auto device = object3dCommon_->GetDxCommon()->GetDevice();
    device->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &resDesc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&skeletonVertexBuffer_));

    skeletonVertexBufferView_.BufferLocation = skeletonVertexBuffer_->GetGPUVirtualAddress();
    skeletonVertexBufferView_.SizeInBytes = (UINT)bufferSize;
    skeletonVertexBufferView_.StrideInBytes = sizeof(LineVertex);
}

void Animator::UpdateSkeletonLines()
{
    if (skeleton_.joints.empty()) {
        return;
    }

    skeletonVertexBuffer_->Map(0, nullptr, reinterpret_cast<void**>(&lineVertices_));

    // 親子関係にあるジョイント同士を結ぶ線分頂点を生成
    skeletonLineCount_ = 0;
    for (const Joint& joint : skeleton_.joints) {
        if (joint.parent) {
            const Matrix4x4& parentMat = skeleton_.joints[*joint.parent].skeletonSpaceMatrix;
            Vector3 parentPos = { parentMat.m[3][0], parentMat.m[3][1], parentMat.m[3][2] };

            const Matrix4x4& childMat = joint.skeletonSpaceMatrix;
            Vector3 childPos = { childMat.m[3][0], childMat.m[3][1], childMat.m[3][2] };

            lineVertices_[skeletonLineCount_ * 2 + 0].position = { parentPos.x, parentPos.y, parentPos.z, 1.0f };
            lineVertices_[skeletonLineCount_ * 2 + 1].position = { childPos.x, childPos.y, childPos.z, 1.0f };
            skeletonLineCount_++;
        }
    }

    skeletonVertexBuffer_->Unmap(0, nullptr);
}

void Animator::DrawSkeleton(ID3D12GraphicsCommandList* cmdList, D3D12_GPU_VIRTUAL_ADDRESS wvpAddress)
{
    if (skeletonLineCount_ == 0) {
        return;
    }

    // 頂点バッファおよびWVP行列定数バッファを設定して線分を描画
    cmdList->IASetVertexBuffers(0, 1, &skeletonVertexBufferView_);
    cmdList->SetGraphicsRootConstantBufferView(0, wvpAddress);
    cmdList->DrawInstanced(skeletonLineCount_ * 2, 1, 0, 0);
}
#endif
}