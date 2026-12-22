#pragma once

#include <Freya/Freya.hpp>

#include <array>
#include <vector>

/// Ship models pre-rendered from a grid of directions, so that ships which are
/// small on screen can be drawn as one textured billboard.
class ShipImpostors
{
  public:
    static constexpr int   Yaws      = 12;
    static constexpr int   Pitches   = 5;
    static constexpr float PitchStep = fra::Radians(30.f); // -60 to +60 degrees

    struct Model
    {
        const std::vector<fra::MeshHandle>* meshes {};
        fra::Vec3                           center { 0.f }; // model space
        float                               diameter {};    // model space
        std::array<std::uint32_t, Yaws * Pitches> textures {}; // bindless slots
    };

    struct View
    {
        std::uint32_t texture;
        fra::Vec3     up; // model-space direction of the image's top edge
    };

    /// Renders every view of one model. Submits frames, so call it between frames.
    void Bake(const skr::Arc<skr::ServiceProvider>& serviceProvider, fra::Renderer& renderer,
              const std::vector<fra::MeshHandle>& meshes, fra::MaterialHandle material);

    [[nodiscard]] const Model* Find(const std::vector<fra::MeshHandle>* meshes) const;

    /// Baked view closest to @p toCamera, a unit vector in model space.
    [[nodiscard]] static View Select(const Model& model, const fra::Vec3& toCamera);

  private:
    std::vector<Model> mModels;
};
