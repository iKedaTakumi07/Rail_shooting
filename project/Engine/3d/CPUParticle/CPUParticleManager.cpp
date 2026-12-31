#include "CPUParticleManager.h"
#include "../../base/DirectXCommon.h"
#include "../../base/Logger.h"
#include "../../base/SrvManager.h"
#include "../../base/TextureManager.h"
#include "../../scene/SceneManager.h"
#include "../Camera.h"
#include "../CameraManager.h"
#include "../IParticleMesh.h"
#include <cassert>
#include <numbers>
#include <string>

namespace MyEngine {
CPUParticle MakeNewParticle(std::mt19937& randomEngine, const Transform& translate, const EmitterParam& param)
{
    // 指定範囲からランダムな浮動小数点数を生成するラムダ
    auto randomFloat = [&](float min, float max) {
        std::uniform_real_distribution<float> dist(min, max);
        return dist(randomEngine);
    };

    CPUParticle particle;

    // 開始・終了サイズをランダムに設定
    particle.transform.scale = {
        randomFloat(param.minScale.x, param.maxScale.x),
        randomFloat(param.minScale.y, param.maxScale.y),
        randomFloat(param.minScale.z, param.maxScale.z)
    };
    particle.startScale = particle.transform.scale;

    particle.endScale = {
        randomFloat(param.minEndScale.x, param.maxEndScale.x),
        randomFloat(param.minEndScale.y, param.maxEndScale.y),
        randomFloat(param.minEndScale.z, param.maxEndScale.z)
    };

    // 回転角をランダムに設定
    particle.transform.rotate = {
        randomFloat(param.minRotate.x, param.maxRotate.x),
        randomFloat(param.minRotate.y, param.maxRotate.y),
        randomFloat(param.minRotate.z, param.maxRotate.z)
    };

    // 発生座標を設定
    particle.transform.translate = translate.translate;

    // 速度をランダムに設定
    particle.velocity = {
        randomFloat(param.minVelocity.x, param.maxVelocity.x),
        randomFloat(param.minVelocity.y, param.maxVelocity.y),
        randomFloat(param.minVelocity.z, param.maxVelocity.z)
    };

    // 開始色・終了色をランダムに設定
    particle.startColor = {
        randomFloat(param.minStartColor.x, param.maxStartColor.x),
        randomFloat(param.minStartColor.y, param.maxStartColor.y),
        randomFloat(param.minStartColor.z, param.maxStartColor.z),
        randomFloat(param.minStartColor.w, param.maxStartColor.w)
    };
    particle.endColor = {
        randomFloat(param.minEndColor.x, param.maxEndColor.x),
        randomFloat(param.minEndColor.y, param.maxEndColor.y),
        randomFloat(param.minEndColor.z, param.maxEndColor.z),
        randomFloat(param.minEndColor.w, param.maxEndColor.w)
    };
    particle.color = particle.startColor;

    // 寿命および無限寿命フラグを設定
    particle.lifeTime = randomFloat(param.minLifeTime, param.maxLifeTime);
    particle.currentTime = 0.0f;
    particle.isInfinite = param.isInfinite;

    return particle;
}

std::unique_ptr<CPUParticleManager> CPUParticleManager::instance_ = nullptr;

CPUParticleManager* CPUParticleManager::GetInstance()
{
    if (instance_ == nullptr) {
        instance_ = std::make_unique<CPUParticleManager>(ConstructorKey());
    }
    return instance_.get();
}

void CPUParticleManager::Finalize()
{
}

void CPUParticleManager::Initialize(DirectXCommon* DirectXCollision, SrvManager* srvManager)
{
    dxCommon_ = DirectXCollision;
    this->srvManager_ = srvManager;
    this->winApp_ = WinApp::GetInstance();

    // ランダムエンジンを初期化
    std::random_device seedGenerator;
    randomEngine_ = std::mt19937(seedGenerator());

    // グラフィックスパイプラインを生成
    GraphicsPipelineInitialize(dxCommon_);
}

void CPUParticleManager::Update()
{
    // アクティブカメラとビュー行列を取得
    camera_ = CameraManager::GetInstance()->GetActiveCamera();
    Matrix4x4 viewMatrix = Inverse(camera_->GetWorldMatrix());
    const float deltaTime = SceneManager::GetInstance()->GetDeltaTime();

    // ビルボード行列を作成（平行移動成分を打ち消し）
    Matrix4x4 backToFrontMatrix = MakeRotateYMatrix(std::numbers::pi_v<float>);
    Matrix4x4 billboardMatrix = Multiply(backToFrontMatrix, camera_->GetWorldMatrix());
    billboardMatrix.m[3][0] = 0.0f;
    billboardMatrix.m[3][1] = 0.0f;
    billboardMatrix.m[3][2] = 0.0f;

    // 全パーティクルグループを更新
    for (auto& [name, group] : particleGroups_) {
        // UVスクロールオフセットを進める
        group.uvOffset.x += group.uvScrollSpeed.x * deltaTime;
        group.uvOffset.y += group.uvScrollSpeed.y * deltaTime;

        // マテリアル用定数バッファへ書き込み
        ParticleMaterial* materialData = nullptr;
        group.materialResource->Map(0, nullptr, reinterpret_cast<void**>(&materialData));

        materialData->color = Vector4(1.0f, 1.0f, 1.0f, 1.0f);
        materialData->enableLighting = false;
        materialData->uvTransform = MakeTranslateMatrix({ group.uvOffset.x, group.uvOffset.y, 0.0f });

        // メッシュ形状に応じてサンプラーモードを切り替え
        if (group.meshType == ParticleMeshType::kPlane) {
            materialData->useClampSampler = 0;
        } else {
            materialData->useClampSampler = 1;
        }
        group.materialResource->Unmap(0, nullptr);

        // インスタンス数をリセットし、インスタンシングバッファをMap
        group.instanceCount = 0;
        ParticleForGPU* instancingData = nullptr;
        group.instancingResource->Map(0, nullptr, reinterpret_cast<void**>(&instancingData));

        // グループ内の全パーティクルを更新
        for (auto it = group.particles.begin(); it != group.particles.end();) {
            CPUParticle& particle = *it;

            // 有限寿命かつ寿命到達時は削除
            if (!particle.isInfinite && particle.currentTime >= particle.lifeTime) {
                it = group.particles.erase(it);
                continue;
            }

            // 位置を更新
            particle.transform.translate += particle.velocity * deltaTime;

            // 色とスケールを補間（有限寿命の場合）
            Vector4 finalColor = particle.startColor;
            if (!particle.isInfinite) {
                float t = particle.currentTime / particle.lifeTime;
                if (t > 1.0f) {
                    t = 1.0f;
                }
                finalColor = Lerp(particle.startColor, particle.endColor, t);
                particle.transform.scale = Lerp(particle.startScale, particle.endScale, t);
            }

            // 経過時間を加算
            particle.currentTime += deltaTime;

            // ワールド行列およびWVP行列を算出
            Matrix4x4 worldMatrix = MakeAffineMatrix(particle.transform.scale, particle.transform.rotate, particle.transform.translate);
            if (useBillboard_) {
                worldMatrix = Multiply(worldMatrix, billboardMatrix);
            }
            Matrix4x4 projectionMatrix = MakePrespectiveFovMatrix(0.45f, float(winApp_->kClientWidth) / float(winApp_->kClientHeight), 0.1f, 100.0f);
            Matrix4x4 worldViewProjectionMatrix = Multiply(worldMatrix, Multiply(viewMatrix, projectionMatrix));

            // インスタンシングデータを書き込み
            instancingData[group.instanceCount].world = worldMatrix;
            instancingData[group.instanceCount].WVP = worldViewProjectionMatrix;
            instancingData[group.instanceCount].color = finalColor;

            group.instanceCount++;
            ++it;
        }

        group.instancingResource->Unmap(0, nullptr);
    }
}

void CPUParticleManager::Draw()
{
    auto* commandList = dxCommon_->GetCommandList();

    // ルートシグネチャとプリミティブトポロジを設定
    commandList->SetGraphicsRootSignature(rootSignature_.Get());
    commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    BlendMode currentBoundBlendMode = static_cast<BlendMode>(-1);

    // 全パーティクルグループを描画
    for (auto& [name, group] : particleGroups_) {
        // 生存パーティクルがないグループはスキップ
        if (group.instanceCount == 0) {
            continue;
        }

        // ブレンドモードが切り替わった場合のみPSOを変更
        if (group.blendMode != currentBoundBlendMode) {
            size_t modeIndex = static_cast<size_t>(group.blendMode);
            commandList->SetPipelineState(graphicsPipelineStates_[modeIndex].Get());
            currentBoundBlendMode = group.blendMode;
        }

        // 頂点バッファ・マテリアルCBV・各SRVを設定
        commandList->IASetVertexBuffers(0, 1, &group.mesh->GetVertexBufferView());
        commandList->SetGraphicsRootConstantBufferView(0, group.materialResource->GetGPUVirtualAddress());
        srvManager_->SetGraphicsRootDescriptorTable(1, group.instancingSrvIndex);
        srvManager_->SetGraphicsRootDescriptorTable(2, group.textureSrvIndex);

        // グループ単位でインスタンシング描画を実行
        commandList->DrawInstanced(group.mesh->GetVertexCount(), group.instanceCount, 0, 0);
    }
}

void CPUParticleManager::RootSignatureInitialize(DirectXCommon* dxcommon)
{
    // ルートシグネチャ記述子の設定
    D3D12_ROOT_SIGNATURE_DESC descriptionRootSignature { };
    descriptionRootSignature.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;

    // インスタンシングSRV用ディスクリプタレンジの設定
    D3D12_DESCRIPTOR_RANGE descriptorRangeForInstancing[1] = { };
    descriptorRangeForInstancing[0].BaseShaderRegister = 0;
    descriptorRangeForInstancing[0].NumDescriptors = 1;
    descriptorRangeForInstancing[0].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
    descriptorRangeForInstancing[0].OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

    // テクスチャSRV用ディスクリプタレンジの設定
    D3D12_DESCRIPTOR_RANGE descriptorRange[1] = { };
    descriptorRange[0].BaseShaderRegister = 0;
    descriptorRange[0].NumDescriptors = 1;
    descriptorRange[0].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
    descriptorRange[0].OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

    // ルートパラメータの設定（0:マテリアルCBV, 1:インスタンシングSRV, 2:テクスチャSRV, 3:ピクセル用追加CBV）
    D3D12_ROOT_PARAMETER rootParameters[4] = { };
    rootParameters[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
    rootParameters[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    rootParameters[0].Descriptor.ShaderRegister = 0;

    rootParameters[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    rootParameters[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;
    rootParameters[1].DescriptorTable.pDescriptorRanges = descriptorRangeForInstancing;
    rootParameters[1].DescriptorTable.NumDescriptorRanges = _countof(descriptorRangeForInstancing);

    rootParameters[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    rootParameters[2].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    rootParameters[2].DescriptorTable.pDescriptorRanges = descriptorRange;
    rootParameters[2].DescriptorTable.NumDescriptorRanges = _countof(descriptorRange);

    rootParameters[3].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
    rootParameters[3].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    rootParameters[3].Descriptor.ShaderRegister = 1;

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

    HRESULT hr;

    // ルートシグネチャをシリアライズしてバイナリ化
    Microsoft::WRL::ComPtr<ID3DBlob> signatureBlob = nullptr;
    Microsoft::WRL::ComPtr<ID3DBlob> errorBlob = nullptr;
    hr = D3D12SerializeRootSignature(&descriptionRootSignature, D3D_ROOT_SIGNATURE_VERSION_1, &signatureBlob, &errorBlob);
    if (FAILED(hr)) {
        Logger::Log(reinterpret_cast<char*>(errorBlob->GetBufferPointer()));
        assert(false);
    }

    // バイナリを元にルートシグネチャを生成
    rootSignature_ = nullptr;
    hr = dxcommon->GetDevice()->CreateRootSignature(0, signatureBlob->GetBufferPointer(), signatureBlob->GetBufferSize(), IID_PPV_ARGS(&rootSignature_));
    assert(SUCCEEDED(hr));
}

void CPUParticleManager::GraphicsPipelineInitialize(DirectXCommon* dxcommon)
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

    // 頂点・ピクセルシェーダーのコンパイル
    Microsoft::WRL::ComPtr<IDxcBlob> vertexShaderBlob = dxcommon->CompileShader(L"resources/shaders/CPUParticle.VS.hlsl", L"vs_6_0");
    assert(vertexShaderBlob != nullptr);

    Microsoft::WRL::ComPtr<IDxcBlob> pixeShaderBlob = dxcommon->CompileShader(L"resources/shaders/CPUParticle.PS.hlsl", L"ps_6_0");
    assert(pixeShaderBlob != nullptr);

    // 深度ステンシル設定（パーティクル描画のため深度書き込みは無効）
    D3D12_DEPTH_STENCIL_DESC depthStencilDesc { };
    depthStencilDesc.DepthEnable = true;
    depthStencilDesc.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;
    depthStencilDesc.DepthFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;

    // 全ブレンドモード共通のベースPSO記述子を作成
    D3D12_GRAPHICS_PIPELINE_STATE_DESC basePsoDesc { };
    basePsoDesc.pRootSignature = rootSignature_.Get();
    basePsoDesc.InputLayout = inputLayoutDesc;
    basePsoDesc.VS = { vertexShaderBlob->GetBufferPointer(), vertexShaderBlob->GetBufferSize() };
    basePsoDesc.PS = { pixeShaderBlob->GetBufferPointer(), pixeShaderBlob->GetBufferSize() };
    basePsoDesc.RasterizerState = rasterizerDesc;
    basePsoDesc.NumRenderTargets = 1;
    basePsoDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
    basePsoDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    basePsoDesc.SampleDesc.Count = 1;
    basePsoDesc.SampleMask = D3D12_DEFAULT_SAMPLE_MASK;
    basePsoDesc.DepthStencilState = depthStencilDesc;
    basePsoDesc.DSVFormat = DXGI_FORMAT_D24_UNORM_S8_UINT;

    // 各ブレンドモードごとのPSOを生成
    for (size_t i = 0; i < static_cast<size_t>(BlendMode::kCount); ++i) {
        BlendMode mode = static_cast<BlendMode>(i);
        D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc = basePsoDesc;

        D3D12_RENDER_TARGET_BLEND_DESC& renderTarget = psoDesc.BlendState.RenderTarget[0];
        renderTarget.RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
        renderTarget.BlendEnable = true;
        renderTarget.SrcBlendAlpha = D3D12_BLEND_ONE;
        renderTarget.BlendOpAlpha = D3D12_BLEND_OP_ADD;
        renderTarget.DestBlendAlpha = D3D12_BLEND_ZERO;

        switch (mode) {
        case BlendMode::kBlendModeNone:
            renderTarget.BlendEnable = false;
            break;
        case BlendMode::kBlendModeNormal:
            renderTarget.SrcBlend = D3D12_BLEND_SRC_ALPHA;
            renderTarget.BlendOp = D3D12_BLEND_OP_ADD;
            renderTarget.DestBlend = D3D12_BLEND_INV_SRC_ALPHA;
            break;
        case BlendMode::kBlendModeAdd:
            renderTarget.SrcBlend = D3D12_BLEND_SRC_ALPHA;
            renderTarget.BlendOp = D3D12_BLEND_OP_ADD;
            renderTarget.DestBlend = D3D12_BLEND_ONE;
            break;
        case BlendMode::kBlendModeSubtract:
            renderTarget.SrcBlend = D3D12_BLEND_SRC_ALPHA;
            renderTarget.BlendOp = D3D12_BLEND_OP_REV_SUBTRACT;
            renderTarget.DestBlend = D3D12_BLEND_ONE;
            break;
        case BlendMode::kBlendModeMultily:
            renderTarget.SrcBlend = D3D12_BLEND_ZERO;
            renderTarget.BlendOp = D3D12_BLEND_OP_ADD;
            renderTarget.DestBlend = D3D12_BLEND_SRC_COLOR;
            break;
        case BlendMode::kBlendModeScreen:
            renderTarget.SrcBlend = D3D12_BLEND_INV_DEST_COLOR;
            renderTarget.BlendOp = D3D12_BLEND_OP_ADD;
            renderTarget.DestBlend = D3D12_BLEND_ONE;
            break;
        default:
            assert(false);
            break;
        }

        HRESULT hr = dxcommon->GetDevice()->CreateGraphicsPipelineState(&psoDesc, IID_PPV_ARGS(&graphicsPipelineStates_[i]));
        assert(SUCCEEDED(hr));
    }
}

void CPUParticleManager::CreateParticleGroup(const std::string& name, const std::string& textureFilePath, const ParticleMeshType& meshType, const BlendMode& blendMode)
{
    // すでに同名グループが登録済みの場合はスキップ
    if (particleGroups_.contains(name)) {
        return;
    }

    ParticleGroup group { };
    group.meshType = meshType;
    group.blendMode = blendMode;

    // 指定された形状タイプに応じてメッシュを生成
    if (meshType == ParticleMeshType::kPlane) {
        group.mesh = std::make_unique<PlaneMesh>(dxCommon_->GetDevice());
    } else if (meshType == ParticleMeshType::kRing) {
        group.mesh = std::make_unique<RingMesh>(dxCommon_->GetDevice());
    } else if (meshType == ParticleMeshType::kCylinder) {
        group.mesh = std::make_unique<CylinderMesh>(dxCommon_->GetDevice());
    } else if (meshType == ParticleMeshType::kTorus) {
        group.mesh = std::make_unique<TorusMesh>(dxCommon_->GetDevice());
    } else if (meshType == ParticleMeshType::kCone) {
        group.mesh = std::make_unique<ConeMesh>(dxCommon_->GetDevice());
    } else if (meshType == ParticleMeshType::kHalfCone) {
        group.mesh = std::make_unique<HalfConeMesh>(dxCommon_->GetDevice());
    }

    // テクスチャパスとSRVインデックスを設定
    group.material.textureFilePath = textureFilePath;
    uint32_t textureSrvIndex = TextureManager::GetInstance()->GetSrvIndex(textureFilePath);
    group.textureSrvIndex = textureSrvIndex;
    group.material.textureIndex = textureSrvIndex;

    // インスタンシング用リソースおよびStructuredBuffer用SRVを作成
    group.instancingResource = dxCommon_->CreateBufferResource(sizeof(ParticleForGPU) * kMaxInstanceCount);
    group.instancingSrvIndex = srvManager_->Allocate();
    srvManager_->CreateSRVforStructuredBuffer(group.instancingSrvIndex, group.instancingResource.Get(), kMaxInstanceCount, sizeof(ParticleForGPU));

    // マテリアル用定数バッファを作成して初期値を書き込み
    group.materialResource = dxCommon_->CreateBufferResource(sizeof(ParticleMaterial));
    ParticleMaterial* materialData = nullptr;
    group.materialResource->Map(0, nullptr, reinterpret_cast<void**>(&materialData));

    materialData->color = Vector4(1.0f, 1.0f, 1.0f, 1.0f);
    materialData->enableLighting = false;
    materialData->uvTransform = MakeIdentity4x4();
    materialData->useClampSampler = (meshType == ParticleMeshType::kPlane) ? 0 : 1;

    group.materialResource->Unmap(0, nullptr);

    // グループをコンテナへ登録
    particleGroups_.emplace(name, std::move(group));
}

void CPUParticleManager::Emit(const std::string& name, const Transform& transform, uint32_t count, const EmitterParam& param)
{
    auto it = particleGroups_.find(name);
    assert(it != particleGroups_.end());

    ParticleGroup& group = it->second;

    // 指定個数分のパーティクルを生成して追加
    for (uint32_t i = 0; i < count; ++i) {
        CPUParticle particle = MakeNewParticle(randomEngine_, transform, param);
        group.particles.push_back(particle);
    }
}

void CPUParticleManager::SetGroupScrollSpeed(const std::string& name, const Vector2& speed)
{
    auto it = particleGroups_.find(name);
    if (it != particleGroups_.end()) {
        it->second.uvScrollSpeed = speed;
    }
}
}