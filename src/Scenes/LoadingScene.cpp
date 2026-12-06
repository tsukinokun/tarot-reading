//----------------------------------------------------------------------------
//! @file   LoadingScene.cpp
//! @brief  起動時の読み込み画面の実装
//! @note   手本は ChronoSort の LoadingScene。裏のスレッドで読み、テクスチャは 1 フレームの予算の範囲で GPU へ送る。
//!         ここで読んでおけば、以後の画面の LoadAsset はキャッシュを引くだけになり、遊んでいる途中で止まらない。
//----------------------------------------------------------------------------
#include <Scenes/LoadingScene.hpp>

#include <Game/AssetManifest.hpp>
#include <Game/Localization.hpp>
#include <UI/Ornate.hpp>
#include <UI/UIMotion.hpp>

#include <Tsukino/BuiltIn/ECS/Component/FontComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/SpriteComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/UIRectComponent.hpp>
#include <Tsukino/Core/Log.hpp>
#include <Tsukino/Engine/Asset/AssetLoadQueue.hpp>
#include <Tsukino/Engine/Asset/AssetManager.hpp>
#include <Tsukino/Engine/Asset/Material/MaterialAsset.hpp>
#include <Tsukino/Engine/Asset/Texture/TextureAsset.hpp>
#include <Tsukino/EngineIntegration/EngineAPI.hpp>
#include <Tsukino/EngineIntegration/EngineContext.hpp>
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>
#include <Tsukino/Renderer/RenderResources.hpp>
#include <Tsukino/Renderer/Renderer.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>

namespace Tarot {

    using namespace Tsukino::EngineIntegration;
    using namespace Tsukino::BuiltIn::ECS;
    using UI::TextStyle;

    namespace {
        constexpr float kMinimumSeconds = 0.8f;      // 一瞬で消えて点滅に見えないよう、最低限出しておく時間
        constexpr float kUploadBudget   = 0.004f;    // 1 フレームで GPU 転送に使ってよい時間（秒）
        constexpr float kLoadShare      = 0.85f;     // 進み具合のうち、裏読みが占める割合（残りが GPU 転送）
        constexpr float kLineWidth      = 200.0f;    // 進み具合の線の長さ
        const hlslpp::float2 kPaper(474.0f, 268.0f); // 紙の左上
    }    // namespace

    LoadingScene::LoadingScene(SceneFactory next)
        : m_next(std::move(next)) {}

    LoadingScene::~LoadingScene() = default;

    void LoadingScene::OnInitialize(EngineAPI&) {
        AddDefaultSystems(m_scene);
        AddDefaultUISystems(m_scene);
        UI::AddUIMotionSystems(m_scene);
        AddUICamera(m_scene, hlslpp::float2(1280, 720));
        auto& context = GetEngineContext(m_scene);
        context.renderer->SetClearColor(0.004f, 0.003f, 0.006f, 1.0f);

        // この画面の素材（小さな紙と光の玉と書体）だけは同期で読む
        m_glow = UI::Image(m_scene, UI::Images::kEmber, hlslpp::float2(kPaper.x + 30.0f, kPaper.y - 150.0f), 2, entt::null, false, 4.6f);
        m_scene.GetRegistry().GetComponent<SpriteComponent>(m_glow).tintColor = UI::Srgb(1.0f, 0.62f, 0.3f, 0.5f);

        auto paper = UI::Image(m_scene, UI::Images::kPanelSmall, kPaper, 10);
        UI::Label(m_scene, Text("loading.message"), hlslpp::float2(56, 50), TextStyle::Heading, paper, 20, 0.0f, 0.44f);
        // 墨の線（左端を基準に伸ばす）
        auto track = CreateUIPanel(m_scene, hlslpp::float2(56, 108), hlslpp::float2(kLineWidth, 3), UI::Srgb(0.55f, 0.42f, 0.3f, 0.35f), paper, 20);
        (void)track;
        m_line    = CreateUIPanel(m_scene, hlslpp::float2(56, 107), hlslpp::float2(1, 5), UI::Srgb(0.22f, 0.12f, 0.08f), paper, 21);
        m_percent = UI::Label(m_scene, "0%", hlslpp::float2(56 + kLineWidth + 10, 98), TextStyle::Whisper, paper, 21, 0.0f, 0.38f);
        UI::AddFloat(m_scene, paper, 3, false, 2.0f);

        // 裏で読む
        m_queue = std::make_unique<Tsukino::Asset::AssetLoadQueue>(*context.assetManager);
        const auto paths = CollectStartupAssets();
        for(const auto& path : paths) {
            m_queue->Enqueue(Tsukino::Core::Path(path));
        }
        m_queue->Start();
        Tsukino::Core::Log::Info("[Loading] " + std::to_string(paths.size()) + " assets");
    }

    void LoadingScene::OnUpdate(EngineAPI& api, float deltaTime) {
        m_elapsed += deltaTime;

        for(const auto& handle : m_queue->TakeLoaded()) {
            m_pendingUploads.push_back(handle);
        }
        UploadTextures(kUploadBudget);

        const size_t total    = m_uploaded + m_pendingUploads.size();
        const float  upload   = total > 0 ? static_cast<float>(m_uploaded) / static_cast<float>(total) : 1.0f;
        const float  progress = m_queue->IsFinished() ? kLoadShare + (1.0f - kLoadShare) * upload : m_queue->Progress() * kLoadShare;
        m_shown += (progress - m_shown) * std::min(1.0f, deltaTime * 8.0f);

        auto& registry = m_scene.GetRegistry();
        registry.GetComponent<UIRectComponent>(m_line).size = hlslpp::float2(std::max(1.0f, kLineWidth * m_shown), 5.0f);
        registry.GetComponent<FontComponent>(m_percent).text = std::to_string(static_cast<int>(std::round(m_shown * 100.0f))) + "%";
        // 光の玉を蝋燭のようにゆらす
        const float flicker = 0.42f + 0.08f * std::sin(m_elapsed * 7.3f) + 0.05f * std::sin(m_elapsed * 13.1f + 1.7f);
        registry.GetComponent<SpriteComponent>(m_glow).tintColor = UI::Srgb(1.0f, 0.62f, 0.3f, flicker);

        const bool done = m_queue->IsFinished() && m_pendingUploads.empty();
        if(done && !m_leaving && m_elapsed >= kMinimumSeconds && m_shown > 0.98f) {
            m_leaving = true;
            Tsukino::Core::Log::Info("[Loading] finished in " + std::to_string(m_elapsed) + "s");
            MarkStartupLoaded();
            api.ChangeScene(m_next());
            return;
        }
        m_scene.Update(deltaTime);
    }

    void LoadingScene::UploadTextures(float budgetSeconds) {
        auto& context = GetEngineContext(m_scene);
        auto& assets  = *context.assetManager;
        auto& gpu     = context.renderer->GetResources();

        auto upload = [&](const Tsukino::Asset::AssetHandle& handle) {
            if(!handle.IsValid()) {
                return;
            }
            const auto asset = assets.Get(handle);
            if(asset && asset->GetType() == Tsukino::Asset::AssetType::Texture) {
                // 初回の取得で GPU に送られ、以降の描画はキャッシュを引く
                gpu.UploadTexture(*std::static_pointer_cast<Tsukino::Asset::TextureAsset>(asset));
            }
        };

        const auto start = std::chrono::steady_clock::now();
        while(!m_pendingUploads.empty()) {
            const auto handle = m_pendingUploads.front();
            m_pendingUploads.pop_front();
            ++m_uploaded;
            const auto asset = assets.Get(handle);
            if(asset && asset->GetType() == Tsukino::Asset::AssetType::Material) {
                const auto material = std::static_pointer_cast<Tsukino::Asset::MaterialAsset>(asset);
                upload(material->albedoHandle);
                upload(material->normalHandle);
                upload(material->metallicRoughnessHandle);
                upload(material->emissiveHandle);
                upload(material->aoHandle);
            } else {
                upload(handle);
            }
            if(std::chrono::duration<float>(std::chrono::steady_clock::now() - start).count() >= budgetSeconds) {
                break;
            }
        }
    }

}    // namespace Tarot
