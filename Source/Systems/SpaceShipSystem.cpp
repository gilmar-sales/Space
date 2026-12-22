#include "SpaceShipSystem.hpp"

#include "Components/RigidBodyComponent.hpp"
#include "Components/SpaceShipControlComponent.hpp"
#include "Components/TransformComponent.hpp"

#include <Freya/Math/Math.hpp>

#include <cmath>

void SpaceShipSystem::Update(float deltaTime)
{
    const float safeDt = fra::Max(deltaTime, 1.0e-6f);

    mRegistry->CreateMutation()->EachAsync(
        [deltaTime, safeDt](TransformComponent&        transform,
                            RigidBodyComponent&        rigidBody,
                            SpaceShipControlComponent& spaceShipControl) {
            if (spaceShipControl.throttle != 0.0f)
            {
                rigidBody.ApplyForce(transform.GetForwardDirection(),
                                     fra::Clamp(spaceShipControl.throttle, 0.0f, 1.0f) * MaxThrust *
                                         spaceShipControl.boostFactor,
                                     deltaTime);
            }

            const fra::Vec3 input {
                fra::Clamp(spaceShipControl.pitchInput, -1.0f, 1.0f),
                fra::Clamp(spaceShipControl.yawInput, -1.0f, 1.0f),
                fra::Clamp(spaceShipControl.rollInput, -1.0f, 1.0f),
            };

            const fra::Vec3 targetAngularVelocity = input * MaxAngularSpeed;
            const fra::Vec3 angularDelta          = targetAngularVelocity - rigidBody.angularVelocity;
            const float     maxAngularChange      = AngularAcceleration * deltaTime;

            if (fra::LengthSquared(angularDelta) > 1.0e-4f)
            {
                const float deltaLength = fra::Length(angularDelta);
                rigidBody.angularVelocity +=
                    angularDelta * fra::Min(1.0f, maxAngularChange / deltaLength);
            }

            if (fra::LengthSquared(input) < 1.0e-4f)
            {
                rigidBody.angularVelocity *= std::exp(-AngularDamping * deltaTime);
            }

            float angularSpeed = fra::Length(rigidBody.angularVelocity);
            if (angularSpeed > MaxAngularSpeed)
            {
                rigidBody.angularVelocity *= MaxAngularSpeed / angularSpeed;
                angularSpeed = MaxAngularSpeed;
            }

            if (angularSpeed > 1.0e-4f)
            {
                const fra::Vec3 worldAngularVelocity =
                    transform.GetRightDirection() * rigidBody.angularVelocity.x +
                    transform.GetUpDirection() * rigidBody.angularVelocity.y +
                    transform.GetForwardDirection() * rigidBody.angularVelocity.z;

                transform.Rotate(fra::Normalize(worldAngularVelocity), angularSpeed, deltaTime);
            }

            // Mouse: queued degrees this step. Rotate by exactly that amount so
            // look sensitivity is independent of simulation rate / frame time.
            if (spaceShipControl.pitchImpulse != 0.0f)
            {
                transform.Rotate(transform.GetRightDirection(),
                                 spaceShipControl.pitchImpulse / safeDt,
                                 safeDt);
                spaceShipControl.pitchImpulse = 0.0f;
            }

            if (spaceShipControl.yawImpulse != 0.0f)
            {
                transform.Rotate(transform.GetUpDirection(),
                                 spaceShipControl.yawImpulse / safeDt,
                                 safeDt);
                spaceShipControl.yawImpulse = 0.0f;
            }
        });
}
