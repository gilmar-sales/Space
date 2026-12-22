#include "OctreeSystem.hpp"

#include <unordered_set>

void OctreeSystem::Rebuild()
{
    // Make the entities created by the spawner visible to the queries below.
    mRegistry->ExecuteTasks();

    mPendingInserts.clear();
    mPendingRemovals.clear();
    mStaticOctree.Clear();
    mSettledOctree.Clear();
    mSettledOctree.Build();

    mRegistry->CreateMutation()->Each([this](fr::Entity entity, TransformComponent& transform,
                                             SphereColliderComponent& sphereCollider, RigidBodyComponent& rigidBody) {
        if (rigidBody.isKinematic)
            mStaticOctree.Add({ .entity = entity, .transform = transform, .sphereCollider = sphereCollider });
    });
    mStaticOctree.Build();

    BuildDynamicOctree();
}

void OctreeSystem::PreUpdate(float deltaTime)
{
    MergeSettled();
    BuildDynamicOctree();
}

void OctreeSystem::BuildDynamicOctree()
{
    mDynamicOctree.Clear();

    mRegistry->CreateMutation()->Each([this](fr::Entity entity, TransformComponent& transform,
                                             SphereColliderComponent& sphereCollider, RigidBodyComponent& rigidBody) {
        if (!rigidBody.isKinematic)
            mDynamicOctree.Add({ .entity = entity, .transform = transform, .sphereCollider = sphereCollider });
    });

    mDynamicOctree.Build();
}

void OctreeSystem::MergeSettled()
{
    if (!mPendingInserts.empty())
    {
        const auto removed = std::unordered_set<fr::Entity>(mPendingRemovals.begin(), mPendingRemovals.end());

        std::vector<Particle> settled;
        mSettledOctree.CopyTo(settled);

        mSettledOctree.Clear();

        for (const auto& particle : settled)
            mSettledOctree.Add(particle);

        for (const auto& particle : mPendingInserts)
        {
            if (!removed.contains(particle.entity))
                mSettledOctree.Add(particle);
        }

        mSettledOctree.Build();
        mPendingInserts.clear();
    }

    mPendingRemovals.clear();
}

void OctreeSystem::Query(const Particle& particle, std::vector<Particle>& found) const
{
    QueryKinematic(particle, found);
    mDynamicOctree.Query(particle, found);
}

void OctreeSystem::QueryKinematic(const Particle& particle, std::vector<Particle>& found) const
{
    mStaticOctree.Query(particle, found);
    mSettledOctree.Query(particle, found);
}

void OctreeSystem::Query(const Frustum& frustum, std::vector<Particle>& found) const
{
    mStaticOctree.Query(frustum, found);
    mSettledOctree.Query(frustum, found);
    mDynamicOctree.Query(frustum, found);
}

void OctreeSystem::InsertKinematic(const Particle& particle)
{
    const auto lock = std::scoped_lock(mPendingMutex);
    mPendingInserts.push_back(particle);
}

void OctreeSystem::Remove(const fr::Entity entity)
{
    mStaticOctree.Remove(entity);
    mSettledOctree.Remove(entity);

    const auto lock = std::scoped_lock(mPendingMutex);
    mPendingRemovals.push_back(entity);
}
