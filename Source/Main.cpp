#include "SpaceApp.hpp"

#include <Freya/Freya.hpp>
#include <Freyr/Freyr.hpp>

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

#include "Systems/AIControlSystem.hpp"
#include "Systems/CollisionSystem.hpp"
#include "Systems/DecaySystem.hpp"
#include "Systems/InputSystem.hpp"
#include "Systems/LaserGunSystem.hpp"
#include "Systems/PhysicsSystem.hpp"
#include "Systems/PlayerControlSystem.hpp"
#include "Systems/RenderSystem.hpp"
#include "Systems/SpaceShipSystem.hpp"
#include "Systems/SpawnSystem.hpp"

#include "Random.hpp"

int main(int argc, char const *argv[]) {
    auto builder =
            skr::ApplicationBuilder()
            .WithExtension<skr::LoggingExtension>([](skr::LoggingExtension &logging) {
                logging.AddConsoleSink().AddFileSink("Space.log");
            })
            .WithExtension<fr::FreyrExtension>([](fr::FreyrExtension &freyr) {
                freyr
                        .WithOptions([](fr::FreyrOptionsBuilder &options) {
                            options.WithArchetypeChunkCapacity(512).WithAllPhysicalCores();
                        })
                        .WithComponent<ModelComponent>()
                        .WithComponent<TransformComponent>()
                        .WithComponent<SphereColliderComponent>()
                        .WithComponent<RigidBodyComponent>()
                        .WithComponent<HealthComponent>()
                        .WithComponent<SquadComponent>()
                        .WithComponent<PlayerComponent>()
                        .WithComponent<SpaceShipControlComponent>()
                        .WithComponent<LaserGunComponent>()
                        .WithComponent<AIControlledComponent>()
                        .WithPipeline([](fr::PipelineBuilder &pipeline) {
                            pipeline.WithName("Physics")
                                    .WithRate(60.0f)
                                    .WithSystem<OctreeSystem>()
                                    .WithSystem<CollisionSystem>()
                                    .WithSystem<SpaceShipSystem>()
                                    .WithSystem<PhysicsSystem>()
                                    .WithSystem<DecaySystem>();
                        })
                        .WithPipeline([](fr::PipelineBuilder &pipeline) {
                            pipeline.WithName("Main")
                                    .WithSystem<SpawnSystem>()
                                    .WithSystem<InputSystem>()
                                    .WithSystem<PlayerControlSystem>()
                                    .WithSystem<LaserGunSystem>()
                                    .WithSystem<RenderSystem>();
                        })
                        .WithPipeline([](fr::PipelineBuilder &pipeline) {
                            pipeline.WithName("AI::Think").WithRate(10.0f).WithSystem<AIControlSystem>();
                        });
            })
            .WithExtension<fra::FreyaExtension>([](fra::FreyaExtension &freya) {
                freya.WithOptions([](fra::EngineOptionsBuilder &freyaOptions) {
                    freyaOptions.SetTitle("Space")
                            .SetWidth(1920)
                            .SetHeight(1080)
                            .SetDrawDistance(20'000.0f)
                            .SetEnableSsao(false)
                            .SetVSync(false)
                            .SetFullscreen(false)
                            .SetMeshLodPixelRef(96.0f)
                            .SetMeshLodStep(1.6f)
                            .WithReverseZ();
                });
            });

    builder.GetServiceCollection()->AddSingleton<AssetManager>();
    builder.GetServiceCollection()->AddTransient<Random>();

    auto app = builder.Build<SpaceApp>();

    app->Run();

    return 0;
}
