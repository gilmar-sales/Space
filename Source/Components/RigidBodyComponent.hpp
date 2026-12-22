#pragma once

#include "Containers/Octree.hpp"

#include <Freya/Math/Math.hpp>

struct RigidBodyComponent
{
    bool      isKinematic     = false;
    bool      kinematicIfStop = false;
    float     mass            = 1.0f;
    fra::Vec3 velocity        = fra::Vec3(0.0f);
    fra::Vec3 angularVelocity = fra::Vec3(0.0f); // local-space degrees per second

    void ApplyForce(const fra::Vec3& direction, float magnitude, float dt)
    {
        if (isKinematic)
            return;

        fra::Vec3 force = direction * magnitude;

        fra::Vec3 acceleration = force / mass;

        velocity += acceleration * dt;
    }
};
