#pragma once

#include <Freyr/Freyr.hpp>

#include "Components/RigidBodyComponent.hpp"

#include <Containers/Octree.hpp>

class OctreeSystem final : public fr::System
{
  public:
    explicit OctreeSystem(const skr::Arc<fr::Registry>& registry) :
        System(registry), mAllocator(new ArenaAllocator()), mKinematicAllocator(new ArenaAllocator()), mOctree(nullptr),
        mKinematicOctree(nullptr), mEntries()
    {
    }

    void Rebuild()
    {
        mEntries.clear();
        mKinematicOctree = nullptr;
        BuildOctree();
    }

    ~OctreeSystem() override = default;

    void PreUpdate(float deltaTime) override;

    void Query(Particle& particle, std::vector<Particle>& found) const;

    void QueryKinematic(Particle& particle, std::vector<Particle>& found) const;

    void Query(const Frustum& frustum, std::vector<Particle>& found) const
    {
        if (mKinematicOctree != nullptr)
            mKinematicOctree->Query(frustum, found);

        if (mOctree != nullptr)
            mOctree->Query(frustum, found);
    }

    std::optional<Particle> FindFirst(Particle& particle, std::function<bool(const Particle&)> predicate) const
    {
        if (mOctree != nullptr)
            return mOctree->FindFirst(particle, std::forward<decltype(predicate)>(predicate));

        return std::nullopt;
    }

    void Insert(const Particle& particle)
    {
        if (mOctree != nullptr)
            mOctree->Insert(particle);
    }

    void InsertKinematic(const Particle& particle)
    {
        if (mKinematicOctree != nullptr)
        {
            const Entry entry = { .entity = particle.entity, .node = mKinematicOctree->Insert(particle) };
            mEntries.insert(entry);
        }
    }

    void Remove(fr::Entity entity)
    {
        if (!mEntries.contains(entity))
            return;

        const auto entry = mEntries[entity];

        entry.node->Remove(entity);

        mEntries.remove(entry);
    }

  private:
    void BuildOctree();

    struct Entry
    {
        fr::Entity entity;
        Octree*    node;

        operator size_t() const { return entity; }
    };

    fr::SparseSet<Entry> mEntries;

    ArenaAllocator* mKinematicAllocator;
    Octree*         mKinematicOctree;

    ArenaAllocator* mAllocator;
    Octree*         mOctree;
};
