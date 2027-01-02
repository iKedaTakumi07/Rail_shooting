#define NOMINMAX

#include "GPUParticleManager.h"
#include "../3d/Camera.h"
#include "../base/DirectXCommon.h"
#include "../base/Logger.h"
#include "../base/Math.h"
#include "../base/SrvManager.h"
#include "../base/TextureManager.h"
#include "../base/WinApp.h"
#include "../scene/SceneManager.h"
#include "CameraManager.h"
#include <algorithm>
#include <memory>
#include <numbers>
#include <string.h>

namespace MyEngine {
std::unique_ptr<GPUParticleManager> GPUParticleManager::instance_ = nullptr;

GPUParticleManager* GPUParticleManager::GetInstance()
{
    if (instance_ == nullptr) {
        instance_ = std::make_unique<GPUParticleManager>(ConstructorKey());
    }
    return instance_.get();
}

void GPUParticleManager::Initialize(DirectXCommon* DirectXCollision, SrvManager* srvManager)
{
    dxCommon_ = DirectXCollision;
    this->srvManager_ = srvManager;
    this->winApp_ = WinApp::GetInstance();

    // グラフィックスパイプラインを初期化
    GraphicsPipelineInitialize(dxCommon_);

    // 各種Compute Shaderパイプラインを初期化
    CSPipelineInitialize(dxCommon_);
    CSEmitPipelineInitialize(dxCommon_);
    CSUpdatePipelineInitialize(dxCommon_);

    // 共通リソースおよびメッシュを初期化
    ResourceInitialize();
}

void GPUParticleManager::Update()
{
    camera_ = CameraManager::GetInstance()->GetActiveCamera();
    if (!camera_) {
        return;
    }

    float deltaTime = SceneManager::GetInstance()->GetDeltaTime();
    PreFrameData_->deltaTime = deltaTime;
    PreFrameData_->time += deltaTime;

    // 各エミッターの射出フラグを更新
    for (auto& emitter : emitters_) {
        if (!emitter.active || !emitter.mappedData) {
            continue;
        }

        if (emitter.emitDurationTimer > 0.0f) {
            // 指定時間の継続射出モード
            emitter.emitDurationTimer -= deltaTime;
            emitter.mappedData->frequencyTime += deltaTime;
            if (emitter.mappedData->frequency <= emitter.mappedData->frequencyTime) {
                emitter.mappedData->frequencyTime -= emitter.mappedData->frequency;
                emitter.mappedData->emit = 1;
            } else {
                emitter.mappedData->emit = 0;
            }

            if (emitter.emitDurationTimer <= 0.0f) {
                emitter.emitDurationTimer = -1.0f;
            }
        } else if (emitter.autoEmit) {
            // 常時オート射出モード
            emitter.mappedData->frequencyTime += deltaTime;
            if (emitter.mappedData->frequency <= emitter.mappedData->frequencyTime) {
                emitter.mappedData->frequencyTime -= emitter.mappedData->frequency;
                emitter.mappedData->emit = 1;
            } else {
                emitter.mappedData->emit = 0;
            }
        } else {
            // 単発射出モード（1フレームだけ射出後に停止）
            if (emitter.emitDurationTimer == 0.0f && emitter.mappedData->emit == 1) {
                emitter.emitDurationTimer = -1.0f;
            } else if (emitter.emitDurationTimer < 0.0f) {
                emitter.mappedData->emit = 0;
                emitter.emitDurationTimer = 0.0f;
            }
        }
    }

    // ビュープロジェクション行列およびビルボード行列を算出
    const Matrix4x4& viewProjection = camera_->GetViewProjectionMatrix();
    Matrix4x4 backToFrontMatrix = MakeRotateYMatrix(std::numbers::pi_v<float>);
    Matrix4x4 billboardMatrix = Multiply(backToFrontMatrix, camera_->GetWorldMatrix());
    billboardMatrix.m[3][0] = 0.0f;
    billboardMatrix.m[3][1] = 0.0f;
    billboardMatrix.m[3][2] = 0.0f;

    // ビュー定数バッファを更新
    PerView* perViewData = nullptr;
    perViewResource_->Map(0, nullptr, reinterpret_cast<void**>(&perViewData));
    perViewData->viewProjection = viewProjection;
    perViewData->billboardMatrix = billboardMatrix;
    perViewResource_->Unmap(0, nullptr);

    // 射出および更新のCompute Shaderを実行
    PrepareCSEmit();
    CSEmit();

    PrepareCSUpdate();
    CSUpdate();
}

void GPUParticleManager::Draw()
{
    auto* commandList = dxCommon_->GetCommandList();

    // 共通ルートシグネチャ・ビュー定数バッファ・テクスチャテーブルを設定
    commandList->SetGraphicsRootSignature(rootSignature_.Get());
    commandList->SetGraphicsRootConstantBufferView(1, perViewResource_->GetGPUVirtualAddress());
    srvManager_->SetGraphicsRootDescriptorTable(3, 0);

    // 全グループを描画
    for (const auto& [groupName, group] : groups_) {
        assert(group.textureIndex != 0 && "GPUParticleGroup textureIndex is 0! Texture loading failed or points to OffscreenSurface.");

        // ブレンドモードに応じたPSOを設定
        size_t blendIdx = static_cast<size_t>(group.blendMode);
        commandList->SetPipelineState(graphicsPipelineStates_[blendIdx].Get());

        // マテリアルCBVとパーティクルStructuredBuffer SRVを設定
        commandList->SetGraphicsRootConstantBufferView(0, group.materialResource->GetGPUVirtualAddress());
        srvManager_->SetGraphicsRootDescriptorTable(2, group.instancingSrvIndex);

        // グループに対応するメッシュでインスタンシング描画
        auto meshIt = meshes_.find(group.meshType);
        if (meshIt != meshes_.end()) {
            const auto& mesh = meshIt->second;
            commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
            commandList->IASetVertexBuffers(0, 1, &mesh->GetVertexBufferView());
            commandList->DrawInstanced(mesh->GetVertexCount(), group.maxParticles, 0, 0);
        }
    }
}

void GPUParticleManager::ParticleGroupClrea()
{
    // GPU使用中のリソースを遅延解放リストへ退避
    for (auto& [name, group] : groups_) {
        if (group.materialResource) {
            deferredReleaseResources_.push_back(std::move(group.materialResource));
        }
        if (group.particleResource) {
            deferredReleaseResources_.push_back(std::move(group.particleResource));
        }
        if (group.freeCounterResource) {
            deferredReleaseResources_.push_back(std::move(group.freeCounterResource));
        }
        if (group.freeListResource) {
            deferredReleaseResources_.push_back(std::move(group.freeListResource));
        }
    }
    for (auto& emitter : emitters_) {
        if (emitter.bufferResource) {
            deferredReleaseResources_.push_back(std::move(emitter.bufferResource));
        }
    }

    groups_.clear();
    emitters_.clear();
}

void GPUParticleManager::CreateParticleGroup(const std::string& name, const std::string& textureFilePath, ParticleMeshType meshType, BlendMode blendMode, const Vector4& color, bool useBillboard)
{
    // すでに登録済みの場合はスキップ
    if (groups_.find(name) != groups_.end()) {
        return;
    }

    // テクスチャを読み込んでSRVインデックスを取得
    TextureManager::GetInstance()->LoadTexture(textureFilePath);
    TextureManager::GetInstance()->FlushUploads();

    uint32_t texIndex = TextureManager::GetInstance()->GetSrvIndex(textureFilePath);
    assert(texIndex != 0 && "Texture SrvIndex returned 0. Ensure the file path is correct and loaded.");

    GPUParticleGroup group;
    group.name = name;
    group.textureFilePath = textureFilePath;
    group.textureIndex = texIndex;
    group.blendMode = blendMode;
    group.meshType = meshType;
    group.color = color;
    group.useClampSampler = (meshType == ParticleMeshType::kRing) ? 1 : 0;
    group.useBillboard = useBillboard;
    group.maxParticles = 1024;

    // マテリアル定数バッファを生成・初期化
    group.materialResource = dxCommon_->CreateBufferResource(sizeof(ParticleMaterial));
    group.materialResource->Map(0, nullptr, reinterpret_cast<void**>(&group.mappedMaterialData));
    group.mappedMaterialData->color = color;
    group.mappedMaterialData->enableLighting = false;
    group.mappedMaterialData->uvTransform = MakeIdentity4x4();
    group.mappedMaterialData->useClampSampler = group.useClampSampler;
    group.mappedMaterialData->useBillboard = group.useBillboard ? 1 : 0;

    // パーティクル配列用UAVバッファとSRVを生成
    auto* device = dxCommon_->GetDevice();
    size_t particleBufferSize = sizeof(Particle) * group.maxParticles;
    D3D12_HEAP_PROPERTIES heapProps { D3D12_HEAP_TYPE_DEFAULT };
    D3D12_RESOURCE_DESC resDesc { };
    resDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    resDesc.Width = particleBufferSize;
    resDesc.Height = 1;
    resDesc.DepthOrArraySize = 1;
    resDesc.MipLevels = 1;
    resDesc.Format = DXGI_FORMAT_UNKNOWN;
    resDesc.SampleDesc.Count = 1;
    resDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    resDesc.Flags = D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;

    device->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &resDesc, D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(&group.particleResource));

    group.instancingSrvIndex = srvManager_->Allocate();
    srvManager_->CreateSRVforStructuredBuffer(group.instancingSrvIndex, group.particleResource.Get(), group.maxParticles, sizeof(Particle));

    // フリーカウンターおよびフリーリスト用UAVバッファを生成
    D3D12_RESOURCE_DESC counterResDesc = resDesc;
    counterResDesc.Width = sizeof(int32_t);
    device->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &counterResDesc, D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(&group.freeCounterResource));

    D3D12_RESOURCE_DESC listResDesc = resDesc;
    listResDesc.Width = sizeof(int32_t) * group.maxParticles;
    device->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &listResDesc, D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(&group.freeListResource));

    // Compute Shaderでパーティクルバッファを初期化
    PrepareCSInitialize();
    CSInitialize(group);

    groups_[name] = std::move(group);
}

size_t GPUParticleManager::AddEmitter(const std::string& groupName,
    const Vector3& position,
    float radius,
    uint32_t count,
    float frequency,
    float particleLifeTime,
    const Vector3& gravity,
    const Vector3& acceleration,
    float airResistance)
{
    auto it = groups_.find(groupName);
    assert(it != groups_.end() && "Particle group not found!");

    // エミッター定数バッファを確保・マップしゼロクリア
    GPUEmitterInstance newEmitter;
    newEmitter.groupName = groupName;
    newEmitter.autoEmit = true;
    newEmitter.bufferResource = dxCommon_->CreateBufferResource(sizeof(EmitterSphereData));
    newEmitter.bufferResource->Map(0, nullptr, reinterpret_cast<void**>(&newEmitter.mappedData));
    std::memset(newEmitter.mappedData, 0, sizeof(EmitterSphereData));

    // 基本パラメータを設定
    newEmitter.mappedData->translate = position;
    newEmitter.mappedData->radius = radius;
    newEmitter.mappedData->count = count;
    newEmitter.mappedData->frequency = frequency;
    newEmitter.mappedData->frequencyTime = 0.0f;
    newEmitter.mappedData->emit = 0;
    newEmitter.mappedData->textureIndex = it->second.textureIndex;
    newEmitter.mappedData->gravity = gravity;
    newEmitter.mappedData->acceleration = acceleration;
    newEmitter.mappedData->airResistance = airResistance;
    newEmitter.mappedData->particleLifeTime = particleLifeTime;

    // 射出範囲および形状のデフォルト設定
    newEmitter.mappedData->minEmitOffset = Vector3(-1.0f, -1.0f, -1.0f);
    newEmitter.mappedData->maxEmitOffset = Vector3(1.0f, 1.0f, 1.0f);
    newEmitter.mappedData->emitType = 0;

    // 速度・スケール・回転・色のデフォルト範囲設定
    newEmitter.mappedData->minVelocity = Vector3(-1.0f, 0.5f, -1.0f);
    newEmitter.mappedData->maxVelocity = Vector3(1.0f, 2.0f, 1.0f);
    newEmitter.mappedData->minSpeed = 1.0f;
    newEmitter.mappedData->maxSpeed = 2.0f;

    newEmitter.mappedData->minStartScale = Vector3(0.3f, 0.3f, 0.3f);
    newEmitter.mappedData->maxStartScale = Vector3(0.5f, 0.5f, 0.5f);
    newEmitter.mappedData->minEndScale = Vector3(0.0f, 0.0f, 0.0f);
    newEmitter.mappedData->maxEndScale = Vector3(0.0f, 0.0f, 0.0f);

    newEmitter.mappedData->minStartRotation = Vector3(0.0f, 0.0f, -3.14f);
    newEmitter.mappedData->maxStartRotation = Vector3(0.0f, 0.0f, 3.14f);
    newEmitter.mappedData->minEndRotation = Vector3(0.0f, 0.0f, -6.28f);
    newEmitter.mappedData->maxEndRotation = Vector3(0.0f, 0.0f, 6.28f);

    newEmitter.mappedData->minStartColor = Vector4(1.0f, 1.0f, 1.0f, 1.0f);
    newEmitter.mappedData->maxStartColor = Vector4(1.0f, 1.0f, 1.0f, 1.0f);
    newEmitter.mappedData->minEndColor = Vector4(1.0f, 1.0f, 1.0f, 1.0f);
    newEmitter.mappedData->maxEndColor = Vector4(1.0f, 1.0f, 1.0f, 1.0f);

    emitters_.push_back(std::move(newEmitter));
    return emitters_.size() - 1;
}

void GPUParticleManager::SetEmitterAutoEmit(size_t emitterIndex, bool autoEmit)
{
    if (emitterIndex < emitters_.size()) {
        emitters_[emitterIndex].autoEmit = autoEmit;
    }
}

void GPUParticleManager::TriggerOneShot(size_t emitterIndex, uint32_t count)
{
    TriggerEmitForDuration(emitterIndex, 0.0f, count);
}

void GPUParticleManager::TriggerEmitForDuration(size_t emitterIndex, float duration, uint32_t count)
{
    if (emitterIndex < emitters_.size() && emitters_[emitterIndex].mappedData) {
        auto& emitter = emitters_[emitterIndex];

        if (count > 0) {
            emitter.mappedData->count = count;
        }

        if (duration > 0.0f) {
            // 指定時間の継続射出（即時1回目を許可）
            emitter.emitDurationTimer = duration;
            emitter.mappedData->frequencyTime = emitter.mappedData->frequency;
        } else {
            // 当該フレーム限定の単発即時射出
            emitter.emitDurationTimer = 0.0f;
            emitter.mappedData->frequencyTime = emitter.mappedData->frequency;
            emitter.mappedData->emit = 1;
        }
    }
}

void GPUParticleManager::SetEmitterPosition(size_t emitterIndex, const Vector3& position)
{
    if (emitterIndex < emitters_.size() && emitters_[emitterIndex].mappedData) {
        emitters_[emitterIndex].mappedData->translate = position;
    }
}

void GPUParticleManager::SetEmitterPhysics(size_t emitterIndex, const Vector3& gravity, const Vector3& accel, float drag)
{
    if (emitterIndex < emitters_.size() && emitters_[emitterIndex].mappedData) {
        emitters_[emitterIndex].mappedData->gravity = gravity;
        emitters_[emitterIndex].mappedData->acceleration = accel;
        emitters_[emitterIndex].mappedData->airResistance = drag;
    }
}

void GPUParticleManager::SetEmitterParticleLifeTime(size_t emitterIndex, float lifeTime)
{
    if (emitterIndex < emitters_.size() && emitters_[emitterIndex].mappedData) {
        emitters_[emitterIndex].mappedData->particleLifeTime = lifeTime;
    }
}

void GPUParticleManager::SetEmitterCount(size_t emitterIndex, uint32_t count)
{
    if (emitterIndex < emitters_.size() && emitters_[emitterIndex].mappedData) {
        emitters_[emitterIndex].mappedData->count = count;
    }
}

void GPUParticleManager::SetEmitterFrequency(size_t emitterIndex, float frequency)
{
    if (emitterIndex < emitters_.size() && emitters_[emitterIndex].mappedData) {
        emitters_[emitterIndex].mappedData->frequency = (std::max(0.001f, frequency));
    }
}

void GPUParticleManager::SetEmitterSpeedRange(size_t emitterIndex, float minSpeed, float maxSpeed, const Vector3& minVel, const Vector3& maxVel)
{
    if (emitterIndex < emitters_.size() && emitters_[emitterIndex].mappedData) {
        auto* data = emitters_[emitterIndex].mappedData;
        data->minSpeed = minSpeed;
        data->maxSpeed = maxSpeed;
        data->minVelocity = minVel;
        data->maxVelocity = maxVel;
    }
}

void GPUParticleManager::SetEmitterScaleRange(size_t emitterIndex, const Vector3& minStartScale, const Vector3& maxStartScale, const Vector3& minEndScale, const Vector3& maxEndScale)
{
    if (emitterIndex < emitters_.size() && emitters_[emitterIndex].mappedData) {
        auto* data = emitters_[emitterIndex].mappedData;
        data->minStartScale = minStartScale;
        data->maxStartScale = maxStartScale;
        data->minEndScale = minEndScale;
        data->maxEndScale = maxEndScale;
    }
}

void GPUParticleManager::SetEmitterEmitBox(size_t emitterIndex, const Vector3& minOffset, const Vector3& maxOffset, int32_t emitType)
{
    if (emitterIndex < emitters_.size() && emitters_[emitterIndex].mappedData) {
        auto* data = emitters_[emitterIndex].mappedData;
        data->minEmitOffset = minOffset;
        data->maxEmitOffset = maxOffset;
        data->emitType = emitType;
    }
}

void GPUParticleManager::PrepareCSInitialize()
{
    dxCommon_->GetCommandList()->SetComputeRootSignature(csInitRootSignature_.Get());
    dxCommon_->GetCommandList()->SetPipelineState(csInitPipelineState_.Get());
}

void GPUParticleManager::CSInitialize(GPUParticleGroup& group)
{
    auto* cmdList = dxCommon_->GetCommandList();

    // パーティクル・フリーカウンター・フリーリストのUAVを設定して初期化CSを実行
    cmdList->SetComputeRootUnorderedAccessView(0, group.particleResource->GetGPUVirtualAddress());
    cmdList->SetComputeRootUnorderedAccessView(1, group.freeCounterResource->GetGPUVirtualAddress());
    cmdList->SetComputeRootUnorderedAccessView(2, group.freeListResource->GetGPUVirtualAddress());
    cmdList->Dispatch(1, 1, 1);

    // 書き込み完了を待機するUAVバリアを発行
    D3D12_RESOURCE_BARRIER barrier = { };
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_UAV;
    barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
    barrier.UAV.pResource = group.particleResource.Get();
    cmdList->ResourceBarrier(1, &barrier);
}

void GPUParticleManager::PrepareCSEmit()
{
    dxCommon_->GetCommandList()->SetComputeRootSignature(csEmitRootSignature_.Get());
    dxCommon_->GetCommandList()->SetPipelineState(csEmitPipelineState_.Get());
}

void GPUParticleManager::CSEmit()
{
    auto* cmdList = dxCommon_->GetCommandList();

    std::unordered_map<std::string, bool> transitionedToUAV;

    for (const auto& emitter : emitters_) {
        if (!emitter.active || emitter.mappedData->emit == 0) {
            continue;
        }

        auto groupIt = groups_.find(emitter.groupName);
        if (groupIt == groups_.end()) {
            continue;
        }
        auto& group = groupIt->second;

        if (!transitionedToUAV[emitter.groupName]) {
            D3D12_RESOURCE_BARRIER barrier = { };
            barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
            barrier.Transition.pResource = group.particleResource.Get();
            barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;
            barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
            barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
            cmdList->ResourceBarrier(1, &barrier);

            transitionedToUAV[emitter.groupName] = true;
        }

        // UAVおよびCBVを設定して射出CSをディスパッチ
        cmdList->SetComputeRootUnorderedAccessView(0, group.particleResource->GetGPUVirtualAddress());
        cmdList->SetComputeRootUnorderedAccessView(1, group.freeCounterResource->GetGPUVirtualAddress());
        cmdList->SetComputeRootUnorderedAccessView(2, group.freeListResource->GetGPUVirtualAddress());
        cmdList->SetComputeRootConstantBufferView(3, emitter.bufferResource->GetGPUVirtualAddress());
        cmdList->SetComputeRootConstantBufferView(4, randomResource_->GetGPUVirtualAddress());

        UINT totalThreadsNeeded = (emitter.mappedData->count + 3) / 4;
        UINT threadGroupCountX = (totalThreadsNeeded + 63) / 64;
        cmdList->Dispatch(threadGroupCountX, 1, 1);

        // 書き込み完了を待機するUAVバリアを発行
        D3D12_RESOURCE_BARRIER uavBarrier = { };
        uavBarrier.Type = D3D12_RESOURCE_BARRIER_TYPE_UAV;
        uavBarrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
        uavBarrier.UAV.pResource = group.particleResource.Get();
        cmdList->ResourceBarrier(1, &uavBarrier);
    }
}

void GPUParticleManager::PrepareCSUpdate()
{
    dxCommon_->GetCommandList()->SetComputeRootSignature(csUpdateRootSignature_.Get());
    dxCommon_->GetCommandList()->SetPipelineState(csUpdatePipelineState_.Get());
}

void GPUParticleManager::CSUpdate()
{
    auto* cmdList = dxCommon_->GetCommandList();

    for (auto& [groupName, group] : groups_) {
        // UAVおよびフレーム情報CBVを設定して更新CSをディスパッチ
        cmdList->SetComputeRootUnorderedAccessView(0, group.particleResource->GetGPUVirtualAddress());
        cmdList->SetComputeRootUnorderedAccessView(1, group.freeCounterResource->GetGPUVirtualAddress());
        cmdList->SetComputeRootUnorderedAccessView(2, group.freeListResource->GetGPUVirtualAddress());
        cmdList->SetComputeRootConstantBufferView(3, randomResource_->GetGPUVirtualAddress());

        UINT totalThreadsNeeded = (group.maxParticles + 3) / 4;
        UINT threadGroupCountX = (totalThreadsNeeded + 63) / 64;
        cmdList->Dispatch(threadGroupCountX, 1, 1);

        // 描画時にSRVとして読むため状態を遷移
        D3D12_RESOURCE_BARRIER transitionToSRV = { };
        transitionToSRV.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        transitionToSRV.Transition.pResource = group.particleResource.Get();
        transitionToSRV.Transition.StateBefore = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
        transitionToSRV.Transition.StateAfter = D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;
        transitionToSRV.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        cmdList->ResourceBarrier(1, &transitionToSRV);
    }
}

void GPUParticleManager::RootSignatureInitialize(DirectXCommon* dxcommon)
{
    D3D12_ROOT_SIGNATURE_DESC descriptionRootSignature { };
    descriptionRootSignature.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;

    // インスタンシングSRV用ディスクリプタレンジの設定
    D3D12_DESCRIPTOR_RANGE descriptorRangeForInstancing[1] = { };
    descriptorRangeForInstancing[0].BaseShaderRegister = 0;
    descriptorRangeForInstancing[0].NumDescriptors = 1;
    descriptorRangeForInstancing[0].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
    descriptorRangeForInstancing[0].OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

    // バインドレステクスチャSRV用ディスクリプタレンジの設定
    D3D12_DESCRIPTOR_RANGE descriptorRange[1] = { };
    descriptorRange[0].BaseShaderRegister = 0;
    descriptorRange[0].NumDescriptors = 256;
    descriptorRange[0].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
    descriptorRange[0].OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

    // ルートパラメータの設定（0:マテリアルCBV, 1:ビューCBV, 2:インスタンシングSRV, 3:テクスチャSRVテーブル）
    D3D12_ROOT_PARAMETER rootParameters[4] = { };
    rootParameters[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
    rootParameters[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
    rootParameters[0].Descriptor.ShaderRegister = 0; // b0

    rootParameters[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
    rootParameters[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;
    rootParameters[1].Descriptor.ShaderRegister = 1;

    rootParameters[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    rootParameters[2].ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;
    rootParameters[2].DescriptorTable.pDescriptorRanges = descriptorRangeForInstancing;
    rootParameters[2].DescriptorTable.NumDescriptorRanges = _countof(descriptorRangeForInstancing);

    rootParameters[3].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    rootParameters[3].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    rootParameters[3].DescriptorTable.pDescriptorRanges = descriptorRange;
    rootParameters[3].DescriptorTable.NumDescriptorRanges = _countof(descriptorRange);

    // 静的サンプラーの設定（s0: WRAP, s1: V方向CLAMP）
    D3D12_STATIC_SAMPLER_DESC staticSamplers[2] = { };
    staticSamplers[0].Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
    staticSamplers[0].AddressU = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    staticSamplers[0].AddressV = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    staticSamplers[0].AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    staticSamplers[0].ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER;
    staticSamplers[0].MaxLOD = D3D12_FLOAT32_MAX;
    staticSamplers[0].ShaderRegister = 0;
    staticSamplers[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

    staticSamplers[1].Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
    staticSamplers[1].AddressU = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    staticSamplers[1].AddressV = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    staticSamplers[1].AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    staticSamplers[1].ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER;
    staticSamplers[1].MaxLOD = D3D12_FLOAT32_MAX;
    staticSamplers[1].ShaderRegister = 1;
    staticSamplers[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

    descriptionRootSignature.pStaticSamplers = staticSamplers;
    descriptionRootSignature.NumStaticSamplers = _countof(staticSamplers);
    descriptionRootSignature.pParameters = rootParameters;
    descriptionRootSignature.NumParameters = _countof(rootParameters);

    // ルートシグネチャをシリアライズして生成
    Microsoft::WRL::ComPtr<ID3DBlob> signatureBlob = nullptr;
    Microsoft::WRL::ComPtr<ID3DBlob> errorBlob = nullptr;
    HRESULT hr = D3D12SerializeRootSignature(&descriptionRootSignature, D3D_ROOT_SIGNATURE_VERSION_1, &signatureBlob, &errorBlob);
    if (FAILED(hr)) {
        Logger::Log(reinterpret_cast<char*>(errorBlob->GetBufferPointer()));
        assert(false);
    }

    rootSignature_ = nullptr;
    hr = dxcommon->GetDevice()->CreateRootSignature(0, signatureBlob->GetBufferPointer(), signatureBlob->GetBufferSize(), IID_PPV_ARGS(&rootSignature_));
    assert(SUCCEEDED(hr));
}

void GPUParticleManager::GraphicsPipelineInitialize(DirectXCommon* dxcommon)
{
    RootSignatureInitialize(dxcommon);

    // 入力レイアウトの設定（POSITION, TEXCOORD, COLOR）
    D3D12_INPUT_ELEMENT_DESC inputElementDescs[3] = { };
    inputElementDescs[0].SemanticName = "POSITION";
    inputElementDescs[0].SemanticIndex = 0;
    inputElementDescs[0].Format = DXGI_FORMAT_R32G32B32A32_FLOAT;
    inputElementDescs[0].AlignedByteOffset = D3D12_APPEND_ALIGNED_ELEMENT;

    inputElementDescs[1].SemanticName = "TEXCOORD";
    inputElementDescs[1].SemanticIndex = 0;
    inputElementDescs[1].Format = DXGI_FORMAT_R32G32_FLOAT;
    inputElementDescs[1].AlignedByteOffset = D3D12_APPEND_ALIGNED_ELEMENT;

    inputElementDescs[2].SemanticName = "COLOR";
    inputElementDescs[2].SemanticIndex = 0;
    inputElementDescs[2].Format = DXGI_FORMAT_R32G32B32A32_FLOAT;
    inputElementDescs[2].AlignedByteOffset = D3D12_APPEND_ALIGNED_ELEMENT;

    D3D12_INPUT_LAYOUT_DESC inputLayoutDesc { };
    inputLayoutDesc.pInputElementDescs = inputElementDescs;
    inputLayoutDesc.NumElements = _countof(inputElementDescs);

    // ラスタライザステートの設定（カリングなし・ソリッド描画）
    D3D12_RASTERIZER_DESC rasterizerDesc { };
    rasterizerDesc.CullMode = D3D12_CULL_MODE_NONE;
    rasterizerDesc.FillMode = D3D12_FILL_MODE_SOLID;

    // 頂点・ピクセルシェーダーをコンパイル
    Microsoft::WRL::ComPtr<IDxcBlob> vertexShaderBlob = dxcommon->CompileShader(L"resources/shaders/Particle.VS.hlsl", L"vs_6_0");
    assert(vertexShaderBlob != nullptr);
    Microsoft::WRL::ComPtr<IDxcBlob> pixeShaderBlob = dxcommon->CompileShader(L"resources/shaders/Particle.PS.hlsl", L"ps_6_0");
    assert(pixeShaderBlob != nullptr);

    // ベースPSO記述子を設定
    D3D12_GRAPHICS_PIPELINE_STATE_DESC graphicsPipelineStateDesc { };
    graphicsPipelineStateDesc.pRootSignature = rootSignature_.Get();
    graphicsPipelineStateDesc.InputLayout = inputLayoutDesc;
    graphicsPipelineStateDesc.VS = { vertexShaderBlob->GetBufferPointer(), vertexShaderBlob->GetBufferSize() };
    graphicsPipelineStateDesc.PS = { pixeShaderBlob->GetBufferPointer(), pixeShaderBlob->GetBufferSize() };
    graphicsPipelineStateDesc.RasterizerState = rasterizerDesc;
    graphicsPipelineStateDesc.NumRenderTargets = 1;
    graphicsPipelineStateDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
    graphicsPipelineStateDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    graphicsPipelineStateDesc.SampleDesc.Count = 1;
    graphicsPipelineStateDesc.SampleMask = D3D12_DEFAULT_SAMPLE_MASK;

    // 深度ステンシルステートの設定（深度テスト有効・書き込み無効）
    D3D12_DEPTH_STENCIL_DESC depthStencilDesc { };
    depthStencilDesc.DepthEnable = true;
    depthStencilDesc.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;
    depthStencilDesc.DepthFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;
    graphicsPipelineStateDesc.DepthStencilState = depthStencilDesc;
    graphicsPipelineStateDesc.DSVFormat = DXGI_FORMAT_D24_UNORM_S8_UINT;

    // 各ブレンドモードごとのPSOを生成
    for (uint32_t i = 0; i < static_cast<uint32_t>(BlendMode::kCount); ++i) {
        D3D12_BLEND_DESC blendDesc { };
        blendDesc.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
        blendDesc.RenderTarget[0].BlendEnable = true;

        switch (static_cast<BlendMode>(i)) {
        case kBlendModeNone:
            blendDesc.RenderTarget[0].BlendEnable = false;
            break;
        case kBlendModeNormal:
            blendDesc.RenderTarget[0].SrcBlend = D3D12_BLEND_SRC_ALPHA;
            blendDesc.RenderTarget[0].BlendOp = D3D12_BLEND_OP_ADD;
            blendDesc.RenderTarget[0].DestBlend = D3D12_BLEND_INV_SRC_ALPHA;
            blendDesc.RenderTarget[0].SrcBlendAlpha = D3D12_BLEND_ONE;
            blendDesc.RenderTarget[0].BlendOpAlpha = D3D12_BLEND_OP_ADD;
            blendDesc.RenderTarget[0].DestBlendAlpha = D3D12_BLEND_ZERO;
            break;
        case kBlendModeAdd:
            blendDesc.RenderTarget[0].SrcBlend = D3D12_BLEND_SRC_ALPHA;
            blendDesc.RenderTarget[0].BlendOp = D3D12_BLEND_OP_ADD;
            blendDesc.RenderTarget[0].DestBlend = D3D12_BLEND_ONE;
            blendDesc.RenderTarget[0].SrcBlendAlpha = D3D12_BLEND_ONE;
            blendDesc.RenderTarget[0].BlendOpAlpha = D3D12_BLEND_OP_ADD;
            blendDesc.RenderTarget[0].DestBlendAlpha = D3D12_BLEND_ZERO;
            break;
        case kBlendModeSubtract:
            blendDesc.RenderTarget[0].SrcBlend = D3D12_BLEND_SRC_ALPHA;
            blendDesc.RenderTarget[0].BlendOp = D3D12_BLEND_OP_REV_SUBTRACT;
            blendDesc.RenderTarget[0].DestBlend = D3D12_BLEND_ONE;
            blendDesc.RenderTarget[0].SrcBlendAlpha = D3D12_BLEND_ONE;
            blendDesc.RenderTarget[0].BlendOpAlpha = D3D12_BLEND_OP_ADD;
            blendDesc.RenderTarget[0].DestBlendAlpha = D3D12_BLEND_ZERO;
            break;
        case kBlendModeMultily:
            blendDesc.RenderTarget[0].SrcBlend = D3D12_BLEND_ZERO;
            blendDesc.RenderTarget[0].BlendOp = D3D12_BLEND_OP_ADD;
            blendDesc.RenderTarget[0].DestBlend = D3D12_BLEND_SRC_COLOR;
            blendDesc.RenderTarget[0].SrcBlendAlpha = D3D12_BLEND_DEST_ALPHA;
            blendDesc.RenderTarget[0].BlendOpAlpha = D3D12_BLEND_OP_ADD;
            blendDesc.RenderTarget[0].DestBlendAlpha = D3D12_BLEND_ZERO;
            break;
        case kBlendModeScreen:
            blendDesc.RenderTarget[0].SrcBlend = D3D12_BLEND_INV_DEST_COLOR;
            blendDesc.RenderTarget[0].BlendOp = D3D12_BLEND_OP_ADD;
            blendDesc.RenderTarget[0].DestBlend = D3D12_BLEND_ONE;
            blendDesc.RenderTarget[0].SrcBlendAlpha = D3D12_BLEND_ONE;
            blendDesc.RenderTarget[0].BlendOpAlpha = D3D12_BLEND_OP_ADD;
            blendDesc.RenderTarget[0].DestBlendAlpha = D3D12_BLEND_ZERO;
            break;
        default:
            break;
        }

        graphicsPipelineStateDesc.BlendState = blendDesc;
        HRESULT hr = dxcommon->GetDevice()->CreateGraphicsPipelineState(&graphicsPipelineStateDesc, IID_PPV_ARGS(&graphicsPipelineStates_[i]));
        assert(SUCCEEDED(hr));
    }
}

void GPUParticleManager::CSRootSignatureInitialize(DirectXCommon* dxcommon)
{
    D3D12_ROOT_SIGNATURE_DESC descriptionRootSignature { };
    descriptionRootSignature.Flags = D3D12_ROOT_SIGNATURE_FLAG_NONE;

    // 初期化CS用ルートパラメータ（u0:パーティクル, u1:カウンター, u2:フリーリスト）
    D3D12_ROOT_PARAMETER rootParameters[3] = { };
    rootParameters[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_UAV;
    rootParameters[0].Descriptor.ShaderRegister = 0;
    rootParameters[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

    rootParameters[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_UAV;
    rootParameters[1].Descriptor.ShaderRegister = 1;
    rootParameters[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

    rootParameters[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_UAV;
    rootParameters[2].Descriptor.ShaderRegister = 2;
    rootParameters[2].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

    descriptionRootSignature.pParameters = rootParameters;
    descriptionRootSignature.NumParameters = _countof(rootParameters);

    Microsoft::WRL::ComPtr<ID3DBlob> signatureBlob = nullptr;
    Microsoft::WRL::ComPtr<ID3DBlob> errorBlob = nullptr;
    HRESULT hr = D3D12SerializeRootSignature(&descriptionRootSignature, D3D_ROOT_SIGNATURE_VERSION_1, &signatureBlob, &errorBlob);
    if (FAILED(hr)) {
        Logger::Log(reinterpret_cast<char*>(errorBlob->GetBufferPointer()));
        assert(false);
    }

    csInitRootSignature_ = nullptr;
    dxcommon->GetDevice()->CreateRootSignature(0, signatureBlob->GetBufferPointer(), signatureBlob->GetBufferSize(), IID_PPV_ARGS(&csInitRootSignature_));
}

void GPUParticleManager::CSPipelineInitialize(DirectXCommon* dxcommon)
{
    CSRootSignatureInitialize(dxcommon);

    // 初期化用Compute ShaderをコンパイルしてPSOを生成
    Microsoft::WRL::ComPtr<IDxcBlob> computeShaderBlob = dxcommon->CompileShader(L"resources/shaders/InitializeParticle.CS.hlsl", L"cs_6_0");
    assert(computeShaderBlob != nullptr);

    D3D12_COMPUTE_PIPELINE_STATE_DESC computePipelineStateDesc { };
    computePipelineStateDesc.CS = {
        .pShaderBytecode = computeShaderBlob->GetBufferPointer(),
        .BytecodeLength = computeShaderBlob->GetBufferSize()
    };
    computePipelineStateDesc.pRootSignature = csInitRootSignature_.Get();

    csInitPipelineState_ = nullptr;
    dxcommon->GetDevice()->CreateComputePipelineState(&computePipelineStateDesc, IID_PPV_ARGS(&csInitPipelineState_));
}

void GPUParticleManager::CSEmitRootSignatureInitialize(DirectXCommon* dxcommon)
{
    D3D12_ROOT_SIGNATURE_DESC descriptionRootSignature { };
    descriptionRootSignature.Flags = D3D12_ROOT_SIGNATURE_FLAG_NONE;

    // 射出CS用ルートパラメータ（u0-u2:UAV, b0:エミッター, b1:フレーム情報）
    D3D12_ROOT_PARAMETER rootParameters[5] = { };
    rootParameters[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_UAV;
    rootParameters[0].Descriptor.ShaderRegister = 0;
    rootParameters[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

    rootParameters[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_UAV;
    rootParameters[1].Descriptor.ShaderRegister = 1;
    rootParameters[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

    rootParameters[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_UAV;
    rootParameters[2].Descriptor.ShaderRegister = 2;
    rootParameters[2].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

    rootParameters[3].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
    rootParameters[3].Descriptor.ShaderRegister = 0;
    rootParameters[3].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

    rootParameters[4].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
    rootParameters[4].Descriptor.ShaderRegister = 1;
    rootParameters[4].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

    descriptionRootSignature.pParameters = rootParameters;
    descriptionRootSignature.NumParameters = _countof(rootParameters);

    Microsoft::WRL::ComPtr<ID3DBlob> signatureBlob = nullptr;
    Microsoft::WRL::ComPtr<ID3DBlob> errorBlob = nullptr;
    HRESULT hr = D3D12SerializeRootSignature(&descriptionRootSignature, D3D_ROOT_SIGNATURE_VERSION_1, &signatureBlob, &errorBlob);
    if (FAILED(hr)) {
        Logger::Log(reinterpret_cast<char*>(errorBlob->GetBufferPointer()));
        assert(false);
    }

    csEmitRootSignature_ = nullptr;
    dxcommon->GetDevice()->CreateRootSignature(0, signatureBlob->GetBufferPointer(), signatureBlob->GetBufferSize(), IID_PPV_ARGS(&csEmitRootSignature_));
}

void GPUParticleManager::CSEmitPipelineInitialize(DirectXCommon* dxcommon)
{
    CSEmitRootSignatureInitialize(dxcommon);

    // 射出用Compute ShaderをコンパイルしてPSOを生成
    Microsoft::WRL::ComPtr<IDxcBlob> computeShaderBlob = dxcommon->CompileShader(L"resources/shaders/EmitParticle.CS.hlsl", L"cs_6_0");
    assert(computeShaderBlob != nullptr);

    D3D12_COMPUTE_PIPELINE_STATE_DESC computePipelineStateDesc { };
    computePipelineStateDesc.CS = {
        .pShaderBytecode = computeShaderBlob->GetBufferPointer(),
        .BytecodeLength = computeShaderBlob->GetBufferSize()
    };
    computePipelineStateDesc.pRootSignature = csEmitRootSignature_.Get();

    csEmitPipelineState_ = nullptr;
    dxcommon->GetDevice()->CreateComputePipelineState(&computePipelineStateDesc, IID_PPV_ARGS(&csEmitPipelineState_));
}

void GPUParticleManager::CSUpdateRootSignatureInitialize(DirectXCommon* dxcommon)
{
    D3D12_ROOT_SIGNATURE_DESC descriptionRootSignature { };
    descriptionRootSignature.Flags = D3D12_ROOT_SIGNATURE_FLAG_NONE;

    // 更新CS用ルートパラメータ（u0-u2:UAV, b0:フレーム情報）
    D3D12_ROOT_PARAMETER rootParameters[4] = { };
    rootParameters[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_UAV;
    rootParameters[0].Descriptor.ShaderRegister = 0;
    rootParameters[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

    rootParameters[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_UAV;
    rootParameters[1].Descriptor.ShaderRegister = 1;
    rootParameters[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

    rootParameters[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_UAV;
    rootParameters[2].Descriptor.ShaderRegister = 2;
    rootParameters[2].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

    rootParameters[3].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
    rootParameters[3].Descriptor.ShaderRegister = 0;
    rootParameters[3].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

    descriptionRootSignature.pParameters = rootParameters;
    descriptionRootSignature.NumParameters = _countof(rootParameters);

    Microsoft::WRL::ComPtr<ID3DBlob> signatureBlob = nullptr;
    Microsoft::WRL::ComPtr<ID3DBlob> errorBlob = nullptr;
    HRESULT hr = D3D12SerializeRootSignature(&descriptionRootSignature, D3D_ROOT_SIGNATURE_VERSION_1, &signatureBlob, &errorBlob);
    if (FAILED(hr)) {
        Logger::Log(reinterpret_cast<char*>(errorBlob->GetBufferPointer()));
        assert(false);
    }

    csUpdateRootSignature_ = nullptr;
    dxcommon->GetDevice()->CreateRootSignature(0, signatureBlob->GetBufferPointer(), signatureBlob->GetBufferSize(), IID_PPV_ARGS(&csUpdateRootSignature_));
}

void GPUParticleManager::CSUpdatePipelineInitialize(DirectXCommon* dxcommon)
{
    CSUpdateRootSignatureInitialize(dxcommon);

    // 更新用Compute ShaderをコンパイルしてPSOを生成
    Microsoft::WRL::ComPtr<IDxcBlob> computeShaderBlob = dxcommon->CompileShader(L"resources/shaders/UpdateParticle.CS.hlsl", L"cs_6_0");
    assert(computeShaderBlob != nullptr);

    D3D12_COMPUTE_PIPELINE_STATE_DESC computePipelineStateDesc { };
    computePipelineStateDesc.CS = {
        .pShaderBytecode = computeShaderBlob->GetBufferPointer(),
        .BytecodeLength = computeShaderBlob->GetBufferSize()
    };
    computePipelineStateDesc.pRootSignature = csUpdateRootSignature_.Get();

    csUpdatePipelineState_ = nullptr;
    dxcommon->GetDevice()->CreateComputePipelineState(&computePipelineStateDesc, IID_PPV_ARGS(&csUpdatePipelineState_));
}

void GPUParticleManager::ResourceInitialize()
{
    auto* device = dxCommon_->GetDevice();

    // 各形状メッシュを生成してコンテナへ登録
    meshes_[ParticleMeshType::kPlane] = std::make_unique<PlaneMesh>(device);
    meshes_[ParticleMeshType::kRing] = std::make_unique<RingMesh>(device, 32, 1.0f, 0.2f);
    meshes_[ParticleMeshType::kSphere] = std::make_unique<SphereMesh>(device, 16, 32, 1.0f);
    meshes_[ParticleMeshType::kCylinder] = std::make_unique<CylinderMesh>(device, 32, 1.0f, 1.0f, 3.0f);
    meshes_[ParticleMeshType::kTorus] = std::make_unique<TorusMesh>(device, 24, 12, 0.5f, 0.2f);
    meshes_[ParticleMeshType::kCone] = std::make_unique<ConeMesh>(device, 32, 1.0f, 2.0f);
    meshes_[ParticleMeshType::kHalfCone] = std::make_unique<HalfConeMesh>(device, 32, 1.0f, 2.0f);
    meshes_[ParticleMeshType::kLine] = std::make_unique<LineMesh>(device, 0.06f, 1.0f);
    meshes_[ParticleMeshType::kBox] = std::make_unique<BoxMesh>(device, 1.0f, 1.0f, 1.0f);

    // カメラビュー定数バッファおよびフレーム情報バッファを生成
    perViewResource_ = dxCommon_->CreateBufferResource(sizeof(PerView));
    randomResource_ = dxCommon_->CreateBufferResource(sizeof(PreFrame));
    randomResource_->Map(0, nullptr, reinterpret_cast<void**>(&PreFrameData_));
    PreFrameData_->time = 0;
    PreFrameData_->deltaTime = 0;
}
}