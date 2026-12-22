#pragma once

#include <cstdint>
#include <vector>

#include <Freya/Freya.hpp>
#include <Freya/Math/Math.hpp>
#include <Freyr/Freyr.hpp>

#include "Components/SphereColliderComponent.hpp"
#include "Components/TransformComponent.hpp"

#include "Frustum.hpp"

struct Particle
{
    fr::Entity              entity;
    TransformComponent      transform;
    SphereColliderComponent sphereCollider;

    [[nodiscard]] bool Intersect(const Particle& other) const
    {
        const auto offset = transform.position - other.transform.position;
        const auto reach  = sphereCollider.radius + other.sphereCollider.radius;

        return fra::Dot(offset, offset) <= reach * reach;
    }
};

/**
 * Octree built in one pass from a batch of particles.
 *
 * Each node is bounded by the union of the spheres it holds, so large objects are never missed, there is no fixed
 * world size and no particle can fall outside the tree.
 *
 * Threading: Clear/Add/Build require exclusive access. After Build the tree is immutable, so any number of threads
 * may call Query, including while others call Remove.
 */
class Octree
{
  public:
    void Clear();

    void Add(const Particle& particle);

    void Build();

    /// Hides the entity from queries. It is dropped from storage on the next Clear or Compact.
    void Remove(fr::Entity entity);

    /// Drops the removed particles from storage, keeping the rest for the next Build. Needs exclusive access.
    void Compact();

    void Query(const Particle& particle, std::vector<Particle>& found) const;

    void Query(const Frustum& frustum, std::vector<Particle>& found) const;

    void Draw(const skr::Arc<fra::Renderer>& renderer, const std::vector<fra::MeshHandle>& meshIds) const;

    void PushInstanceData(std::vector<fra::Mat4>& instanceData) const;

  private:
    static constexpr std::uint32_t LeafCapacity = 8;
    static constexpr std::uint32_t MaxDepth     = 24; // bounds recursion when many particles share a position
    static constexpr std::uint32_t StackSize    = MaxDepth * 7 + 1;

    struct Node
    {
        fra::Vec3     min;
        fra::Vec3     max;
        std::uint32_t first      = 0; // range in mItems
        std::uint32_t count      = 0;
        std::uint32_t firstChild = 0; // children are contiguous in mNodes
        std::uint32_t childCount = 0;
    };

    void BuildNode(std::uint32_t nodeIndex, std::uint32_t depth);

    bool IsVisible(std::uint32_t item) const;

    template <typename TOverlaps, typename TAccepts>
    void Traverse(TOverlaps&& overlaps, TAccepts&& accepts, std::vector<Particle>& found) const;

    std::vector<Particle> mItems;
    std::vector<Node>     mNodes;

    std::vector<std::uint32_t>        mIndexByEntity; // item index + 1, 0 when absent
    mutable std::vector<std::uint8_t> mVisible;       // accessed through std::atomic_ref
};
