#include "CollisionSystem.hpp"

#include "Events/CollisionEvent.hpp"

#include "Components/RigidBodyComponent.hpp"
#include "Components/SphereColliderComponent.hpp"
#include "Components/TransformComponent.hpp"

void CollisionSystem::Update(float deltaTime)
{
    mRegistry->CreateMutation()->EachAsync(
        [this, deltaTime = deltaTime](fr::Entity entity, TransformComponent& transform,
                                      SphereColliderComponent& sphereCollider, RigidBodyComponent& rigidBody) {
            if (rigidBody.isKinematic)
                return;

            // One buffer per worker, so queries do not allocate for every entity.
            thread_local std::vector<Particle> collisions;
            collisions.clear();

            auto particle = Particle { .entity = entity, .transform = transform, .sphereCollider = sphereCollider };

            mOctreeSystem->Query(particle, collisions);

            for (const auto& collision : collisions)
            {
                mRegistry->SendEvent<CollisionEvent>(
                    CollisionEvent { .target = collision.entity, .collisor = entity, .deltaTime = deltaTime });
            }
        });
}
