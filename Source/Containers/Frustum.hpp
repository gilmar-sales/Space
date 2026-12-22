#pragma once

#include <Freya/Math/Math.hpp>

struct Plane
{
    fra::Vec3 normal;   // Normal vector to the plane
    float     distance; // Distance from the origin
};

struct Frustum
{
    Plane planes[6];

    Frustum(const fra::Mat4& viewProjMatrix);

    bool SphereIntersect(const fra::Vec3& position, float radius) const;
    bool PointInFrustum(const fra::Vec3& point) const;
};