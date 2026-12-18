#pragma once

#include <Freyr/Freyr.hpp>

#include <AssetManager.hpp>
#include <Random.hpp>
#include "MatchSettings.hpp"

class SpawnSystem final : public fr::System
{
  public:
    explicit SpawnSystem(const skr::Arc<fr::Registry>& registry, const skr::Arc<AssetManager>& assetManager, const skr::Arc<Random>& random);

    void Spawn(const MatchSettings& settings);

  private:
    skr::Arc<AssetManager> mAssetManager;
    skr::Arc<Random>       mRandom;
};