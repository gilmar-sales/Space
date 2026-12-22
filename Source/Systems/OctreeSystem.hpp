#pragma once

#include <mutex>

#include <Freyr/Freyr.hpp>

#include "Components/RigidBodyComponent.hpp"

#include <Containers/Octree.hpp>

/**
 * Spatial index of the match.
 *
 * The trees are only written on the main thread (PreUpdate and Rebuild), while no worker is running. The parallel
 * phases query them, queue new kinematic bodies and hide destroyed ones.
 */
class OctreeSystem final : public fr::System
{
  public:
    explicit OctreeSystem(const skr::Arc<fr::Registry>& registry) : System(registry) {}

    ~OctreeSystem() override = default;

    /// Reindexes every body from scratch. Main thread only.
    void Rebuild();

    void PreUpdate(float deltaTime) override;

    void Query(const Particle& particle, std::vector<Particle>& found) const;

    void QueryKinematic(const Particle& particle, std::vector<Particle>& found) const;

    void Query(const Frustum& frustum, std::vector<Particle>& found) const;

    /// Thread-safe. The body joins the kinematic index on the next PreUpdate.
    void InsertKinematic(const Particle& particle);

    /// Thread-safe. Hides a kinematic body immediately.
    void Remove(fr::Entity entity);

  private:
    void BuildDynamicOctree();

    void MergeSettled();

    Octree mStaticOctree;  // kinematic bodies present at Rebuild
    Octree mSettledOctree; // bodies that became kinematic afterwards, cheap to rebuild
    Octree mDynamicOctree; // moving bodies, rebuilt every step

    std::mutex              mPendingMutex;
    std::vector<Particle>   mPendingInserts;
    std::vector<fr::Entity> mPendingRemovals;
};
