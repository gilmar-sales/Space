#pragma once

#include "MatchSettings.hpp"

#include <Freya/Freya.hpp>
#include <Freyr/Freyr.hpp>

#include <vector>

class SpaceApp final : public fra::AbstractApplication
{
  public:
    SpaceApp(const skr::Arc<skr::ServiceProvider>& serviceProvider,
             const skr::Arc<fr::Registry>&         registry);

    void StartUp() override;
    void Update() override;
    void ShutDown() override;

  private:
    // Freya 0.44+: Window / Renderer / EventManager are window-scoped.
    // Freyr resolves systems from a fresh child of the root provider, so
    // construct Freya-bound systems from the main window scope first — their
    // singleton instances are shared via the root singleton cache.
    void StartMatch();
    void ReturnToMenu();
    void DrawMenu();
    void BakeImpostor(const std::vector<fra::MeshHandle>& meshes, fra::MaterialHandle material);
    void ApplyImpostors();

    MatchSettings mSettings;
    fra::FontAtlas mFont;
    fra::PerformanceWindow mPerformance;

    struct ShipImpostor
    {
        const std::vector<fra::MeshHandle>* meshes;
        fra::ImpostorAtlas                  atlas;
    };
    std::vector<ShipImpostor> mImpostors;
    float                     mImpostorPixels = 16.f; // 0 = off
    float mMenuYaw = 0.f;
    bool mPlaying = false;
    bool mReturnRequested = false;

    skr::Arc<fr::Registry> mRegistry;
};
