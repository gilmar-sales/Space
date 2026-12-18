#include "PlayerControlSystem.hpp"

#include "Components/LaserGunComponent.hpp"
#include <Components/PlayerComponent.hpp>
#include <Components/SpaceShipControlComponent.hpp>

namespace
{
constexpr float GAMEPAD_ROTATION_SCALE = 0.5f;
} // namespace

PlayerControlSystem::PlayerControlSystem(const skr::Arc<fr::Registry>& registry, const skr::Arc<fra::EventManager>& eventManger) :
    System(registry)
{
    eventManger->Subscribe<fra::MouseButtonPressedEvent>([this](fra::MouseButtonPressedEvent& event) {
        switch (event.button)
        {
            case fra::MouseButton::Left: {
                WithPlayer<LaserGunComponent>([](LaserGunComponent& laserGun) {
                    laserGun.triggered = true;
                });
                break;
            }
            default:
                break;
        };
    });

    eventManger->Subscribe<fra::MouseButtonReleasedEvent>([this](fra::MouseButtonReleasedEvent& event) {
        switch (event.button)
        {
            case fra::MouseButton::Left: {
                WithPlayer<LaserGunComponent>([](LaserGunComponent& laserGun) {
                    laserGun.triggered = false;
                });
                break;
            }
            default:
                break;
        };
    });

    eventManger->Subscribe<fra::KeyPressedEvent>([this](const fra::KeyPressedEvent& keyPressedEvent) {
        WithPlayer<SpaceShipControlComponent>([&](SpaceShipControlComponent& spaceShipControl) {
            switch (keyPressedEvent.key)
            {
                case fra::KeyCode::W:
                    spaceShipControl.throttle = 1.0f;
                    break;
                case fra::KeyCode::A:
                    spaceShipControl.rollInput = -1.0f;
                    break;
                case fra::KeyCode::D:
                    spaceShipControl.rollInput = 1.0f;
                    break;
                case fra::KeyCode::LShift:
                    spaceShipControl.boostFactor = BoostFactor;
                    break;
                default:
                    break;
            }
        });
    });

    eventManger->Subscribe<fra::KeyReleasedEvent>([this](const fra::KeyReleasedEvent& keyReleasedEvent) {
        WithPlayer<SpaceShipControlComponent>([&](SpaceShipControlComponent& spaceShipControl) {
            switch (keyReleasedEvent.key)
            {
                case fra::KeyCode::W:
                    spaceShipControl.throttle = 0;
                    break;
                case fra::KeyCode::A:
                case fra::KeyCode::D:
                    spaceShipControl.rollInput = 0;
                    break;
                case fra::KeyCode::LShift:
                    spaceShipControl.boostFactor = 1.0f;
                    break;
                default:
                    break;
            }
        });
    });

    eventManger->Subscribe<fra::GamepadButtonPressedEvent>(
        [this](const fra::GamepadButtonPressedEvent& gamepadButtonPressedEvent) {
            WithPlayer<SpaceShipControlComponent>([&](SpaceShipControlComponent& spaceShipControl) {
                switch (gamepadButtonPressedEvent.button)
                {
                    case fra::GamepadButton::GamepadButtonSouth:
                        spaceShipControl.boostFactor = BoostFactor;
                        break;
                    case fra::GamepadButton::GamepadButtonLeftShoulder:
                        WithPlayer<LaserGunComponent>([](LaserGunComponent& laserGun) {
                            laserGun.triggered = true;
                        });
                        break;
                    default: {
                        break;
                    }
                }
            });
        });

    eventManger->Subscribe<fra::GamepadButtonReleasedEvent>(
        [this](const fra::GamepadButtonReleasedEvent& gamepadButtonReleasedEvent) {
            WithPlayer<SpaceShipControlComponent>([&](SpaceShipControlComponent& spaceShipControl) {
                switch (gamepadButtonReleasedEvent.button)
                {
                    case fra::GamepadButton::GamepadButtonSouth:
                        spaceShipControl.boostFactor = 1.0f;
                        break;
                    case fra::GamepadButton::GamepadButtonLeftShoulder:
                        WithPlayer<LaserGunComponent>([](LaserGunComponent& laserGun) {
                            laserGun.triggered = false;
                        });
                        break;
                    default: {
                        break;
                    }
                }
            });
        });

    eventManger->Subscribe<fra::GamepadAxisMotionEvent>([this](const fra::GamepadAxisMotionEvent& keyPressedEvent) {
        WithPlayer<SpaceShipControlComponent>([&](SpaceShipControlComponent& spaceShipControl) {
            switch (keyPressedEvent.axis)
            {
                case fra::GamepadAxis::GamepadAxisRightTrigger:
                    spaceShipControl.throttle = static_cast<float>(1.0f * keyPressedEvent.value);
                    break;
                case fra::GamepadAxis::GamepadAxisLeftX:
                    spaceShipControl.yawInput =
                        static_cast<float>(keyPressedEvent.value) * GAMEPAD_ROTATION_SCALE;
                    break;
                case fra::GamepadAxis::GamepadAxisLeftY:
                    spaceShipControl.pitchInput =
                        -static_cast<float>(keyPressedEvent.value) * GAMEPAD_ROTATION_SCALE;
                    break;
                case fra::GamepadAxis::GamepadAxisRightX:
                    spaceShipControl.rollInput =
                        static_cast<float>(keyPressedEvent.value) * GAMEPAD_ROTATION_SCALE;
                    break;
                default:
                    break;
            }
        });
    });

    eventManger->Subscribe<fra::MouseMoveEvent>([this](const fra::MouseMoveEvent& mouseMoveEvent) {
        WithPlayer<SpaceShipControlComponent>([&](SpaceShipControlComponent& spaceShipControl) {
            // Accumulate degrees; SpaceShipSystem consumes them once per sim step
            // as an angular impulse so net turn matches mouse travel across dt.
            spaceShipControl.yawImpulse +=
                static_cast<float>(mouseMoveEvent.deltaX) * MouseDegreesPerPixel;
            spaceShipControl.pitchImpulse +=
                -static_cast<float>(mouseMoveEvent.deltaY) * MouseDegreesPerPixel;
        });
    });
}
