#include "SpawnSystem.hpp"

#include "Components/AIControlledComponent.hpp"

#include "Components/HealthComponent.hpp"
#include "Components/LaserGunComponent.hpp"
#include "Components/ModelComponent.hpp"
#include "Components/PlayerComponent.hpp"
#include "Components/RigidBodyComponent.hpp"
#include "Components/SpaceShipControlComponent.hpp"
#include "Components/SphereColliderComponent.hpp"
#include "Components/SquadComponent.hpp"
#include "Components/TransformComponent.hpp"

SpawnSystem::SpawnSystem(const skr::Arc<fr::Registry>& registry, const skr::Arc<AssetManager>& assetManager,
                         const skr::Arc<Random>& random) : System(registry), mAssetManager(assetManager), mRandom(random)
{
}

void SpawnSystem::Spawn(const MatchSettings& settings)
{
    mRegistry->CreateArchetypeBuilder()
        .WithComponent(HealthComponent { .hitPoints = 1000, .maxHitPoints = 1000 })
        .WithComponent(
            ModelComponent { .meshes = &mAssetManager->GetMoonModel(), .material = mAssetManager->GetMoonMaterial() })
        .WithComponent(TransformComponent {})
        .WithComponent(SphereColliderComponent {})
        .WithComponent(RigidBodyComponent {})
        .ForEach<TransformComponent, SphereColliderComponent, RigidBodyComponent>(
            [this](TransformComponent& transform, SphereColliderComponent& sphereCollider,
                   RigidBodyComponent& rigidBody) {
                transform = { .position = mRandom->Position(-100'000, 100'000),
                              .rotation = glm::vec3(0.0),
                              .scale    = glm::vec3(mRandom->Float(50, 100)) };

                sphereCollider = { .radius = transform.scale.x, .offset = glm::vec3(0) };

                rigidBody = { .isKinematic = true, .mass = transform.scale.x * 5000.0f };
            })
        .WithEntities(30'000)
        .Build();

    mRegistry->CreateArchetypeBuilder()
        .WithComponent(HealthComponent { .hitPoints = 1000, .maxHitPoints = 1000 })
        .WithComponent(ModelComponent { .meshes   = &mAssetManager->GetJupiterModel(),
                                        .material = mAssetManager->GetJupiterMaterial() })
        .WithComponent(
            TransformComponent { .position = glm::vec3(0), .rotation = glm::vec3(0.0), .scale = glm::vec3(200) })
        .WithComponent(SphereColliderComponent { .radius = 10, .offset = glm::vec3(0) })
        .WithComponent(RigidBodyComponent {})
        .ForEach<TransformComponent, SphereColliderComponent, RigidBodyComponent>(
            [this](TransformComponent& transform, SphereColliderComponent& sphereCollider,
                   RigidBodyComponent& rigidBody) {
                transform = { .position = mRandom->Position(-100'000, 100'000),
                              .rotation = glm::vec3(0.0),
                              .scale    = glm::vec3(mRandom->Float(200.0f, 1000.0f)) };

                sphereCollider = { .radius = transform.scale.x, .offset = glm::vec3(0) };

                rigidBody = { .isKinematic = true, .mass = transform.scale.x * 5000.0f };
            })
        .WithEntities(15'000)
        .Build();

    mRegistry->CreateArchetypeBuilder()
        .WithComponent(HealthComponent { .hitPoints = 1000, .maxHitPoints = 1000 })
        .WithComponent(
            ModelComponent { .meshes = &mAssetManager->GetRock1Model(), .material = mAssetManager->GetRock1Material() })
        .WithComponent(
            TransformComponent { .position = glm::vec3(0), .rotation = glm::vec3(0.0), .scale = glm::vec3(1) })
        .WithComponent(SphereColliderComponent { .radius = 10, .offset = glm::vec3(0) })
        .WithComponent(RigidBodyComponent {})
        .ForEach<TransformComponent, SphereColliderComponent, RigidBodyComponent>(
            [this](TransformComponent& transform, SphereColliderComponent& sphereCollider,
                   RigidBodyComponent& rigidBody) {
                transform = { .position = mRandom->Position(-100'000, 100'000),
                              .rotation = glm::vec3(0.0),
                              .scale    = glm::vec3(mRandom->Float(1.0f, 100.0f)) };

                sphereCollider = { .radius = transform.scale.x, .offset = glm::vec3(0) };

                rigidBody = { .isKinematic = true, .mass = transform.scale.x * 5000.0f };
            })
        .WithEntities(15'000)
        .Build();

    mRegistry->CreateArchetypeBuilder()
        .WithComponent(HealthComponent { .hitPoints = 1000, .maxHitPoints = 1000 })
        .WithComponent(
            ModelComponent { .meshes = &mAssetManager->GetRock2Model(), .material = mAssetManager->GetRock2Material() })
        .WithComponent(TransformComponent { .position = glm::vec3(0),
                                            .rotation = glm::vec3(0.0),
                                            .scale    = glm::vec3(mRandom->Float(1.0f, 100.0f)) })
        .WithComponent(SphereColliderComponent { .radius = 10, .offset = glm::vec3(0) })
        .WithComponent(RigidBodyComponent {})
        .ForEach<TransformComponent, SphereColliderComponent, RigidBodyComponent>(
            [this](TransformComponent& transform, SphereColliderComponent& sphereCollider,
                   RigidBodyComponent& rigidBody) {
                transform = { .position = mRandom->Position(-100'000, 100'000),
                              .rotation = glm::vec3(0.0),
                              .scale    = glm::vec3(mRandom->Float(1.0f, 100.0f)) };

                sphereCollider = { .radius = transform.scale.x, .offset = glm::vec3(0) };

                rigidBody = { .isKinematic = true, .mass = transform.scale.x * 5000.0f };
            })
        .WithEntities(10'000)
        .Build();

    const float range = static_cast<float>(settings.spawnRange);
    const auto shipModel = [this](Squad team) {
        if (team == Squad::Ally)
            return ModelComponent { &mAssetManager->GetPlayerShipModel(), mAssetManager->GetPlayerShipMaterial() };
        return ModelComponent { &mAssetManager->GetEnemyShipModel(), mAssetManager->GetEnemyShipMaterial() };
    };

    mRegistry->CreateArchetypeBuilder()
        .WithComponent(PlayerComponent {})
        .WithComponent(SquadComponent { .squad = settings.playerTeam })
        .WithComponent(HealthComponent { .hitPoints = 1000, .maxHitPoints = 1000 })
        .WithComponent(shipModel(settings.playerTeam))
        .WithComponent(TransformComponent { .position = mRandom->Position(-range, range),
                                            .rotation = glm::vec3(0.0, 0, 0),
                                            .scale    = glm::vec3(3) })
        .WithComponent(SphereColliderComponent { .radius = 3, .offset = glm::vec3(0) })
        .WithComponent(RigidBodyComponent { .mass = 110.0f })
        .WithComponent(SpaceShipControlComponent {})
        .WithComponent(
            LaserGunComponent { .fireRate = 0.05f, .fireTime = 0, .energyCost = 5, .energySpent = 0, .maxEnergy = 100 })
        .WithEntities(1)
        .Build();

    for (const auto team : { Squad::Enemy, Squad::Ally })
    {
        const int count = settings.AiCount(team);
        if (count == 0)
            continue;

        mRegistry->CreateArchetypeBuilder()
            .WithComponent(SquadComponent { .squad = team })
            .WithComponent(AIControlledComponent { .behaviour = Behaviour::Patrol })
            .WithComponent(HealthComponent { .hitPoints = 1000, .maxHitPoints = 1000 })
            .WithComponent(shipModel(team))
            .WithComponent(
                TransformComponent { .position = glm::vec3(0), .rotation = glm::vec3(0.0, 0, 0), .scale = glm::vec3(3) })
            .WithComponent(SphereColliderComponent { .radius = 3, .offset = glm::vec3(0) })
            .WithComponent(RigidBodyComponent { .mass = 110.0f })
            .WithComponent(SpaceShipControlComponent { .throttle = 1.0f })
            .WithComponent(
                LaserGunComponent { .fireRate = 0.05f, .fireTime = 0, .energyCost = 5, .energySpent = 0, .maxEnergy = 80 })
            .WithEntities(count)
            .ForEach<TransformComponent>([this, range](auto, TransformComponent& transform) {
                transform.position = mRandom->Position(-range, range);
            })
            .Build();
    }
}
