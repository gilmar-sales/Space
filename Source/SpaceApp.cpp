#include "SpaceApp.hpp"

#include "AssetManager.hpp"
#include "Components/PlayerComponent.hpp"
#include "Systems/CollisionSystem.hpp"
#include "Systems/InputSystem.hpp"
#include "Systems/PlayerControlSystem.hpp"
#include "Systems/RenderSystem.hpp"
#include "Systems/SpawnSystem.hpp"

#include <Freya/Asset/ImpostorBaker.hpp>
#include <Freya/Asset/LightingTechniqueRegistry.hpp>
#include <Freya/Asset/MeshPool.hpp>
#include <SDL3/SDL.h>

#include <cmath>

#include <cstdio>
#include <format>
#include <print>
#include <stdexcept>

SpaceApp::SpaceApp(const skr::Arc<skr::ServiceProvider>& serviceProvider,
                   const skr::Arc<fr::Registry>&         registry) :
    AbstractApplication(serviceProvider), mRegistry(registry)
{
}

void SpaceApp::StartMatch()
{
    const auto sp = GetMainServiceProvider();

    // Systems are singletons, but the player and spatial index belong to this match.
    sp->GetService<SpawnSystem>()->Spawn(mSettings);

    const auto player = mRegistry->CreateQuery()->FindUnique<PlayerComponent>();
    sp->GetService<OctreeSystem>()->Rebuild();
    auto render = sp->GetService<RenderSystem>();
    render->mPlayer = player;
    render->mPerformance = &mPerformance;
    render->mEnabled = true;
    sp->GetService<InputSystem>()->mPlaying = true;
    sp->GetService<PlayerControlSystem>()->SetPlayer(player);
    (void)sp->GetService<CollisionSystem>();
    mRenderer->SetVSync(mSettings.vsync);
    // Exclude asset loading and world generation from the first simulation step.
    mWindow->Update();
    mPlaying = true;
}

void SpaceApp::ReturnToMenu()
{
    mPlaying = false;
    mSettings.vsync = mRenderer->GetVSync();
    const auto sp = GetMainServiceProvider();
    sp->GetService<InputSystem>()->mPlaying = false;
    sp->GetService<PlayerControlSystem>()->SetPlayer(std::nullopt);
    sp->GetService<RenderSystem>()->mPlayer.reset();
    mWindow->SetMouseGrab(false);

    // Freyr defers destruction. Flush before the next spawn can reuse entity IDs.
    for (const auto entity : mRegistry->CreateQuery()->EntitiesWith<>())
        mRegistry->DestroyEntity(entity);
    mRegistry->ExecuteTasks();
}

void SpaceApp::StartUp()
{
    auto lighting = GetMainServiceProvider()->GetService<fra::LightingTechniqueRegistry>();
    lighting->SetFragment("universe.frag.spv");
    mRenderer->RebuildSwapChain();

    auto textures = GetMainServiceProvider()->GetService<fra::TexturePool>();
    mFont = fra::FontAtlas::CreateMsdf(*textures, "./Resources/Fonts/NotoSans-Regular.ttf");
    if (!mFont.Valid())
        throw std::runtime_error("Unable to load the menu font");

    mSettings.vsync = mRenderer->GetVSync();
    mEventManager->Subscribe<fra::KeyPressedEvent>([this](const fra::KeyPressedEvent& event) {
        if (mPlaying && event.key == fra::KeyCode::Escape)
            mReturnRequested = true;

        // F4 cycles the impostor threshold: off, 8, 16, 32 pixels.
        if (mPlaying && event.key == fra::KeyCode::F4)
        {
            mImpostorPixels = mImpostorPixels >= 32.f ? 0.f : std::max(8.f, mImpostorPixels * 2.f);
            ApplyImpostors();
            std::println("Impostor threshold: {} px [F4]", mImpostorPixels);
        }
    });

    SDL_AddGamepadMappingsFromFile("./Resources/gamecontrollerdb.txt");

    auto gamepadCount = 0;
    auto gamepads     = SDL_GetGamepads(&gamepadCount);
    if (gamepadCount > 0)
    {
        auto gamepad = SDL_OpenGamepad(gamepads[0]);
        if (gamepad)
        {
            std::printf("Found gamepad %s\n", SDL_GetGamepadName(gamepad));
        }
    }
    SDL_free(gamepads);

    auto lights = GetMainServiceProvider()->GetService<fra::LightService>();
    auto key    = fra::MakeDirectionalLight(fra::Vec3(-0.35f, -1.0f, -0.25f),
                                            fra::Vec3(1.0f, 0.97f, 0.92f), 2.5f);
    lights->AddLight(key);

    const auto assets = GetMainServiceProvider()->GetService<AssetManager>();
    BakeImpostor(assets->GetPlayerShipModel(), assets->GetPlayerShipMaterial());
    BakeImpostor(assets->GetEnemyShipModel(), assets->GetEnemyShipMaterial());
    ApplyImpostors();
}

void SpaceApp::BakeImpostor(const std::vector<fra::MeshHandle>& meshes, fra::MaterialHandle material)
{
    std::vector<fra::ImpostorBakePart> parts;
    for (const auto mesh : meshes)
        parts.push_back({ .mesh = mesh, .material = material });

    fra::ImpostorBaker baker(GetMainServiceProvider());
    // Ships are seen from every side, unlike objects standing on the ground.
    if (const auto result = baker.Bake(parts, { .mode = fra::ImpostorMode::Sphere, .gridSize = 12 }))
        mImpostors.push_back({ &meshes, result->atlas });
}

void SpaceApp::ApplyImpostors()
{
    auto meshPool = GetMainServiceProvider()->GetService<fra::MeshPool>();
    for (const auto& [meshes, atlas] : mImpostors)
    {
        if (mImpostorPixels > 0.f)
            meshPool->SetImpostor(*meshes, atlas, mImpostorPixels);
        else
            meshPool->ClearImpostor(meshes->front());
    }
}

void SpaceApp::Update()
{
    if (mReturnRequested)
        ReturnToMenu();

    if (mPlaying)
        mRegistry->Update(mWindow->GetDeltaTime());
    else
        DrawMenu();
}

void SpaceApp::DrawMenu()
{
    mRenderer->BeginFrame();
    mRenderer->BeginSceneInstances();
    mRenderer->EndSceneInstances();
    mMenuYaw += mWindow->GetDeltaTime() * .012f;
    mRenderer->UpdateCamera(fra::Vec3(0), { std::sin(mMenuYaw), 0.f, -std::cos(mMenuYaw) },
                            { 0.f, 1.f, 0.f }, fra::Radians(55.f), 1.f, mRenderer->GetDrawDistance());

    auto& ui = mRenderer->GetUiContext();
    ui.Style().font = &mFont;
    ui.Begin(mWindow->GetDeltaTime(), { mWindow->GetWidth(), mWindow->GetHeight() });
    // Drain clicks and key presses accumulated while the cockpit had focus.
    if (mReturnRequested)
    {
        mReturnRequested = false;
        ui.End();
        mRenderer->EndFrame();
        return;
    }
    ui.PushStyleVar(fra::UiVar::FontSize, 28.f);
    ui.PushStyleVar(fra::UiVar::FontSizeSmall, 24.f);

    auto& draw = mRenderer->GetUiDraw();
    const auto size = ui.LogicalSize();
    const float x = size.x * .5f - 320.f;
    const float y = size.y * .5f - 370.f;
    constexpr fra::Vec4 cyan { .28f, .84f, 1.f, 1.f };
    constexpr fra::Vec4 muted { .65f, .76f, .88f, 1.f };
    constexpr fra::Vec4 green { .35f, .94f, .63f, 1.f };
    constexpr fra::Vec4 red { 1.f, .43f, .38f, 1.f };

    draw.Rect({ x - 48, y - 40, 736, 820 }, { .045f, .079f, .14f, 1.f }, 24, 2,
              { .14f, .24f, .36f, 1.f });
    draw.Text({ x, y, 640, 36 }, "S P A C E", mFont, 26, cyan);
    draw.Text({ x, y + 42, 640, 72 }, "Nova partida", mFont, 56, fra::Vec4(1));

    ui.PushParent({ x, y + 180, 640, 60 });
    ui.BeginColumns("teams", 2, nullptr);
    const auto teamButton = [&](Squad team, const char* name, fra::Vec4 color) {
        const bool selected = mSettings.playerTeam == team;
        ui.PushStyleColor(fra::UiCol::Button, selected ? color * fra::Vec4(.42f, .42f, .42f, 1.f)
                                                      : fra::Vec4(.1f, .15f, .22f, 1.f));
        if (ui.Button(name, { 312, 56 }))
            mSettings.playerTeam = team;
        ui.PopStyleColor();
    };
    teamButton(Squad::Ally, "Verde", green);
    ui.NextColumn();
    teamButton(Squad::Enemy, "Vermelha", red);
    ui.EndColumns();
    ui.PopParent();

    const bool isGreen = mSettings.playerTeam == Squad::Ally;
    draw.Text({ x, y + 134, 640, 36 }, isGreen ? "Sua equipe é a verde" : "Sua equipe é a vermelha",
              mFont, 26, isGreen ? green : red);

    const auto setting = [&](float top, const char* label, int& value, int min, int max, fra::Vec4 color) {
        ui.PushParent({ x, y + top + 38, 640, 40 });
        ui.PushStyleColor(fra::UiCol::SliderGrab, color);
        ui.SpinBox(label, &value, min, max, 1, { 640, 40 });
        ui.PopStyleColor();
        ui.PopParent();
        draw.Text({ x, y + top, 640, 34 }, std::format("{}    {}", label, value), mFont, 25, color);
    };
    setting(264, "Naves verdes", mSettings.greenShips, 1, 2000, green);
    setting(366, "Naves vermelhas", mSettings.redShips, 1, 2000, red);
    setting(468, "Dispersão inicial", mSettings.spawnRange, 250, 3000, cyan);

    ui.PushParent({ x, y + 568, 640, 180 });
    ui.Checkbox("Sincronização vertical", &mSettings.vsync, { 640, 34 });
    ui.LabelColored(std::format("{} naves no total, incluindo a sua", mSettings.greenShips + mSettings.redShips),
                    muted, 23);
    ui.PopParent();

    ui.PushParent({ x, y + 678, 640, 62 });
    float widths[] = { 184, 456 };
    ui.BeginColumns("actions", 2, widths);
    const bool quit = ui.Button("Sair", { 168, 62 });
    ui.NextColumn();
    ui.PushStyleColor(fra::UiCol::Button, { .03f, .38f, .57f, 1.f });
    const bool start = ui.Button("Iniciar partida", { 456, 62 });
    ui.PopStyleColor();
    ui.EndColumns();
    ui.PopParent();
    if (start)
    {
        draw.Rect({ x, y + 678, 640, 62 }, { .045f, .079f, .14f, 1.f });
        draw.Text({ x, y + 688, 640, 40 }, "Preparando a partida...", mFont, 28, cyan);
    }
    ui.PopStyleVar(2);
    mPerformance.Draw(ui, *mRenderer, mWindow->GetDeltaTime() * 1000.f);
    ui.End();
    mRenderer->EndFrame();

    if (quit)
        mWindow->Close();
    else if (start)
        StartMatch();
}

void SpaceApp::ShutDown()
{
}
