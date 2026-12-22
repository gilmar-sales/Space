#pragma once

#include <Freya/Freya.hpp>
#include <Freyr/Freyr.hpp>

#include <ShipImpostors.hpp>
#include <Systems/OctreeSystem.hpp>

#include <vector>

struct ModelComponent;

class RenderSystem final : public fr::System
{
  public:
    RenderSystem(const skr::Arc<fr::Registry>& registry, const skr::Arc<fra::Renderer>& renderer,
                 const skr::Arc<fra::Window>& window, const skr::Arc<fra::MeshPool>& meshPool,
                 const skr::Arc<fra::MaterialPool>& materialPool, const skr::Arc<OctreeSystem>& octreeSystem,
                 const skr::Arc<fr::ThreadPool>& threadPool, const skr::Arc<fra::EventManager>& eventManager);

    void PostUpdate(float dt) override;

  private:
    void BeginFrame();
    void SubmitScene();
    void SubmitHealthBars();
    bool SubmitImpostor(const ModelComponent& model, const TransformComponent& transform);
    void DrawPerformance();
    void EndFrame();

    friend class SpaceApp;

    std::optional<fr::Entity> mPlayer;
    fra::PerformanceWindow*   mPerformance {}; // owned by SpaceApp

    std::vector<Particle> mRenderables;
    std::uint32_t         mInstanceReserve { 30'000 };
    fra::Mat4             mViewProj { 1.0f };

    skr::Arc<fra::Renderer>     mRenderer;
    skr::Arc<fra::Window>       mWindow;
    skr::Arc<fra::MaterialPool> mMaterialPool;
    skr::Arc<fra::MeshPool>     mMeshPool;
    skr::Arc<OctreeSystem>      mOctreeSystem;
    skr::Arc<fr::ThreadPool>    mThreadPool;
    bool                        mEnabled;
    const ShipImpostors*        mImpostors {}; // owned by SpaceApp
    float                       mImpostorPixels { 16.f }; // 0 = off
    fra::Vec3                   mCameraPosition { 0.f };
    fra::Vec3                   mCameraRight { 1.f, 0.f, 0.f };
    fra::Vec3                   mCameraUp { 0.f, 1.f, 0.f };
};
