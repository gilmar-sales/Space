#include "ShipImpostors.hpp"

#include <Freya/Asset/MeshPool.hpp>
#include <Freya/Core/UiModelPreview.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>

namespace
{
constexpr std::uint32_t Resolution = 64; // no mipmaps: keep close to the on-screen size
constexpr float         YawStep    = 2.f * std::numbers::pi_v<float> / ShipImpostors::Yaws;

/// Unit vector from the model to the camera, as UiModelPreview's orbit defines it.
fra::Vec3 Direction(float yaw, float pitch)
{
    return { std::cos(pitch) * std::sin(yaw), std::sin(pitch), std::cos(pitch) * std::cos(yaw) };
}

float Pitch(int index)
{
    return (index - ShipImpostors::Pitches / 2) * ShipImpostors::PitchStep;
}
} // namespace

void ShipImpostors::Bake(const skr::Arc<skr::ServiceProvider>& serviceProvider, fra::Renderer& renderer,
                         const std::vector<fra::MeshHandle>& meshes, fra::MaterialHandle material)
{
    auto meshPool    = serviceProvider->GetService<fra::MeshPool>();
    auto texturePool = serviceProvider->GetService<fra::TexturePool>();

    fra::UiModelPreview preview(serviceProvider, *texturePool, { Resolution, Resolution });

    fra::Vec3 min(std::numeric_limits<float>::max());
    fra::Vec3 max(std::numeric_limits<float>::lowest());
    for (const auto handle : meshes)
    {
        const auto& mesh = meshPool->GetMesh(handle);
        min = { std::min(min.x, mesh.aabbMin.x), std::min(min.y, mesh.aabbMin.y), std::min(min.z, mesh.aabbMin.z) };
        max = { std::max(max.x, mesh.aabbMax.x), std::max(max.y, mesh.aabbMax.y), std::max(max.z, mesh.aabbMax.z) };

        fra::Scene::Instance instance {};
        instance.mesh      = handle;
        instance.material  = material;
        instance.transform = fra::SceneTransform::FromMatrix(fra::Mat4(1.f));
        preview.PreviewScene().Add(instance);
    }

    Model model { .meshes = &meshes, .center = (min + max) * 0.5f, .diameter = fra::Length(max - min) };

    auto look       = preview.Look();
    look.background = fra::Vec4(0.f, 0.f, 0.f, 0.f);
    look.ssao       = false;
    look.bloom      = false;
    look.shadows    = false;
    preview.SetLook(look);

    auto orbit         = preview.Orbit();
    orbit.enabled      = false;
    orbit.orthographic = true;
    orbit.orthoHeight  = model.diameter;
    orbit.target       = model.center;
    orbit.distance     = model.diameter * 2.f;
    orbit.nearPlane    = model.diameter * 0.5f;
    orbit.farPlane     = model.diameter * 4.f;

    renderer.AddModelPreview(&preview);
    for (int pitch = 0; pitch < Pitches; ++pitch)
    {
        for (int yaw = 0; yaw < Yaws; ++yaw)
        {
            orbit.yawDeg   = yaw * 360.f / Yaws;
            orbit.pitchDeg = Pitch(pitch) * 180.f / std::numbers::pi_v<float>;
            preview.SetOrbit(orbit);

            renderer.BeginFrame();
            renderer.BeginSceneInstances();
            renderer.EndSceneInstances();
            renderer.EndFrame();

            model.textures[pitch * Yaws + yaw] =
                fra::TexturePool::BindlessIndex(preview.CaptureSnapshot(*texturePool));
        }
    }
    renderer.RemoveModelPreview(&preview);

    mModels.push_back(model);
}

const ShipImpostors::Model* ShipImpostors::Find(const std::vector<fra::MeshHandle>* meshes) const
{
    const auto it = std::ranges::find(mModels, meshes, &Model::meshes);
    return it != mModels.end() ? &*it : nullptr;
}

ShipImpostors::View ShipImpostors::Select(const Model& model, const fra::Vec3& toCamera)
{
    const float yawAngle   = std::atan2(toCamera.x, toCamera.z);
    const float pitchAngle = std::asin(std::clamp(toCamera.y, -1.f, 1.f));

    const int yaw   = (static_cast<int>(std::lround(yawAngle / YawStep)) + Yaws) % Yaws;
    const int pitch = std::clamp(static_cast<int>(std::lround(pitchAngle / PitchStep)) + Pitches / 2, 0, Pitches - 1);

    // Image up is world up made perpendicular to the baked view direction.
    const auto baked = Direction(yaw * YawStep, Pitch(pitch));
    return { model.textures[pitch * Yaws + yaw], fra::Normalize(fra::Vec3(0.f, 1.f, 0.f) - baked * baked.y) };
}
