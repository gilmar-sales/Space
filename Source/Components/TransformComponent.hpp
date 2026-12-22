#pragma once

#include <Freya/Math/Math.hpp>

static constexpr fra::Vec3 WORLD_FORWARD { 0.0f, 0.0f, 1.0f };
static constexpr fra::Vec3 WORLD_RIGHT { 1.0f, 0.0f, 0.0f };
static constexpr fra::Vec3 WORLD_UP { 0.0f, 1.0f, 0.0f };

struct TransformComponent
{
    fra::Vec3 position { 0.0f };
    fra::Quat rotation { fra::Quat::Identity() };
    fra::Vec3 scale { 1.0f };

    [[nodiscard]] fra::Vec3 GetForwardDirection() const { return fra::Inverse(rotation) * WORLD_FORWARD; }
    [[nodiscard]] fra::Vec3 GetRightDirection() const { return fra::Inverse(rotation) * WORLD_RIGHT; }
    [[nodiscard]] fra::Vec3 GetUpDirection() const { return fra::Inverse(rotation) * WORLD_UP; }

    [[nodiscard]] fra::Mat4 GetModel() const
    {
        return fra::Translate(fra::Mat4::Identity(), position) * fra::ToMat4(fra::Inverse(rotation)) *
               fra::Scale(fra::Mat4::Identity(), scale);
    }

    void Rotate(const fra::Vec3& axis, const float angleDegPerSec, const float deltaTime)
    {
        const float deltaAngle = fra::Radians(angleDegPerSec) * deltaTime;

        rotation = fra::Normalize(rotation * fra::AngleAxis(deltaAngle, axis));
    }

    void Reset()
    {
        position = fra::Vec3(0.0f);
        rotation = fra::Quat::Identity();
        scale    = fra::Vec3(1.0f);
    }
};
