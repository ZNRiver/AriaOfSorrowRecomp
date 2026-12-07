#include "input/input_manager.hpp"

#include <SDL.h>
#include <algorithm>
#include <cmath>

namespace aos {

InputManager::~InputManager() {
    Shutdown();
}

void InputManager::Initialize() {
    OpenFirstAvailableController();
}

void InputManager::Shutdown() {
    CloseController();
}

void InputManager::OpenFirstAvailableController() {
    CloseController();
    int count = SDL_NumJoysticks();
    for (int i = 0; i < count; ++i) {
        if (SDL_IsGameController(i)) {
            SDL_GameController* gc = SDL_GameControllerOpen(i);
            if (gc && SDL_GameControllerGetAttached(gc)) {
                controller_ = gc;
                SDL_Joystick* joy = SDL_GameControllerGetJoystick(controller_);
                controllerInstanceId_ = SDL_JoystickInstanceID(joy);
                break;
            } else if (gc) {
                SDL_GameControllerClose(gc);
            }
        }
    }
}

void InputManager::OpenControllerByDeviceIndex(int deviceIndex) {
    if (deviceIndex < 0 || deviceIndex >= SDL_NumJoysticks()) return;
    if (!SDL_IsGameController(deviceIndex)) return;

    SDL_JoystickID newId = SDL_JoystickGetDeviceInstanceID(deviceIndex);
    if (controller_ && SDL_GameControllerGetAttached(controller_) && newId == controllerInstanceId_) {
        return;
    }

    SDL_GameController* gc = SDL_GameControllerOpen(deviceIndex);
    if (gc && SDL_GameControllerGetAttached(gc)) {
        CloseController();
        controller_ = gc;
        SDL_Joystick* joy = SDL_GameControllerGetJoystick(controller_);
        controllerInstanceId_ = SDL_JoystickInstanceID(joy);
    } else if (gc) {
        SDL_GameControllerClose(gc);
    }
}

void InputManager::SwitchToInstanceId(SDL_JoystickID instanceId) {
    if (controller_ && SDL_GameControllerGetAttached(controller_) && controllerInstanceId_ == instanceId) {
        return;
    }
    int count = SDL_NumJoysticks();
    for (int i = 0; i < count; ++i) {
        if (SDL_IsGameController(i) && SDL_JoystickGetDeviceInstanceID(i) == instanceId) {
            OpenControllerByDeviceIndex(i);
            return;
        }
    }
}

void InputManager::Update() {
    SDL_GameControllerUpdate();

    if (controller_ && !SDL_GameControllerGetAttached(controller_)) {
        OpenFirstAvailableController();
    } else if (!controller_) {
        int count = SDL_NumJoysticks();
        for (int i = 0; i < count; ++i) {
            if (SDL_IsGameController(i)) {
                OpenControllerByDeviceIndex(i);
                if (controller_) break;
            }
        }
    }
}

bool InputManager::HasController() const {
    return controller_ != nullptr && SDL_GameControllerGetAttached(controller_) == SDL_TRUE;
}

void InputManager::CloseController() {
    if (controller_) {
        SDL_GameControllerClose(controller_);
        controller_ = nullptr;
        controllerInstanceId_ = -1;
    }
}

bool InputManager::ProcessEvent(const SDL_Event& event, InputConfig& config) {
    switch (event.type) {
        case SDL_CONTROLLERDEVICEADDED:
            OpenControllerByDeviceIndex(event.cdevice.which);
            return false;

        case SDL_JOYDEVICEADDED:
            if (SDL_IsGameController(event.jdevice.which)) {
                OpenControllerByDeviceIndex(event.jdevice.which);
            }
            return false;

        case SDL_CONTROLLERDEVICEREMOVED:
            if (controller_ && event.cdevice.which == controllerInstanceId_) {
                OpenFirstAvailableController();
            }
            return false;

        case SDL_JOYDEVICEREMOVED:
            if (controller_ && event.jdevice.which == controllerInstanceId_) {
                OpenFirstAvailableController();
            }
            return false;

        case SDL_KEYDOWN:
            if (rebinding_) {
                if (event.key.keysym.scancode == SDL_SCANCODE_ESCAPE) {
                    CancelRebind();
                    return true;
                }
                if (!rebindGamepad_) {
                    config.bindings[rebindAction_].keyboardScancode = static_cast<int>(event.key.keysym.scancode);
                    CancelRebind();
                    return true;
                }
            }
            return false;

        case SDL_CONTROLLERBUTTONDOWN:
            SwitchToInstanceId(event.cbutton.which);
            if (rebinding_ && rebindGamepad_) {
                config.bindings[rebindAction_].gamepadButton = static_cast<int>(event.cbutton.button);
                CancelRebind();
                return true;
            }
            return false;

        case SDL_CONTROLLERAXISMOTION:
            if (std::abs(event.caxis.value) > 12000) {
                SwitchToInstanceId(event.caxis.which);
            }
            return false;

        default:
            return false;
    }
}

void InputManager::BeginRebind(const std::string& actionId, bool forGamepad) {
    rebinding_ = true;
    rebindAction_ = actionId;
    rebindGamepad_ = forGamepad;
}

void InputManager::CancelRebind() {
    rebinding_ = false;
    rebindAction_.clear();
    rebindGamepad_ = false;
}

void InputManager::ClearTouchStates() {
    activeTouchActions_.clear();
}

void InputManager::SetTouchActionState(const std::string& actionId, bool held) {
    if (held) {
        activeTouchActions_.insert(actionId);
    } else {
        activeTouchActions_.erase(actionId);
    }
}

bool InputManager::IsActionHeld(const std::string& actionId, const InputConfig& config) const {
    if (activeTouchActions_.count(actionId) > 0) {
        return true;
    }

    auto it = config.bindings.find(actionId);
    if (it == config.bindings.end()) return false;

    const ActionBinding& binding = it->second;

    if (binding.keyboardScancode > 0) {
        int numKeys = 0;
        const Uint8* state = SDL_GetKeyboardState(&numKeys);
        if (binding.keyboardScancode < numKeys && state[binding.keyboardScancode] != 0) {
            return true;
        }
    }

    if (controller_ && binding.gamepadButton >= 0) {
        auto btn = static_cast<SDL_GameControllerButton>(binding.gamepadButton);
        if (SDL_GameControllerGetButton(controller_, btn) != 0) {
            return true;
        }
    }

    return false;
}

float InputManager::ApplyDeadzone(int16_t rawValue, float deadzone) {
    float norm = std::clamp(static_cast<float>(rawValue) / 32767.0f, -1.0f, 1.0f);
    float mag = std::fabs(norm);
    if (mag < deadzone) return 0.0f;
    float scaled = (mag - deadzone) / std::max(0.001f, 1.0f - deadzone);
    return (norm < 0.0f) ? -scaled : scaled;
}

StickState InputManager::GetLeftStick(const InputConfig& config) const {
    if (!controller_) return {};
    StickState st;
    st.x = ApplyDeadzone(SDL_GameControllerGetAxis(controller_, SDL_CONTROLLER_AXIS_LEFTX), config.leftStickDeadzone);
    st.y = ApplyDeadzone(SDL_GameControllerGetAxis(controller_, SDL_CONTROLLER_AXIS_LEFTY), config.leftStickDeadzone);
    return st;
}

std::string InputManager::GetControllerName() const {
    if (!controller_) return "";
    const char* name = SDL_GameControllerName(controller_);
    return name ? std::string(name) : "Generic Gamepad";
}

void InputManager::TestRumble(const InputConfig& config) {
    if (!controller_ || !config.rumbleEnabled) return;
    SDL_GameControllerRumble(controller_, 0x8000, 0xA000, 260);
}

const std::vector<ActionDefinition>& InputManager::GetActionDefinitions() {
    static const std::vector<ActionDefinition> defs = {
        { "up",           "input.action.up" },
        { "down",         "input.action.down" },
        { "left",         "input.action.left" },
        { "right",        "input.action.right" },
        { "a",            "input.action.a" },
        { "b",            "input.action.b" },
        { "l",            "input.action.l" },
        { "r",            "input.action.r" },
        { "start",        "input.action.start" },
        { "select",       "input.action.select" }
    };
    return defs;
}

std::string InputManager::GetKeyName(int scancode) {
    if (scancode <= 0) return "---";
    const char* name = SDL_GetScancodeName(static_cast<SDL_Scancode>(scancode));
    return (name && name[0] != '\0') ? std::string(name) : "---";
}

std::string InputManager::GetGamepadButtonName(int button) {
    if (button < 0) return "---";
    switch (static_cast<SDL_GameControllerButton>(button)) {
        case SDL_CONTROLLER_BUTTON_A:             return "A / Cross";
        case SDL_CONTROLLER_BUTTON_B:             return "B / Circle";
        case SDL_CONTROLLER_BUTTON_X:             return "X / Square";
        case SDL_CONTROLLER_BUTTON_Y:             return "Y / Triangle";
        case SDL_CONTROLLER_BUTTON_BACK:          return "Select / Back";
        case SDL_CONTROLLER_BUTTON_GUIDE:         return "Guide";
        case SDL_CONTROLLER_BUTTON_START:         return "Start / Options";
        case SDL_CONTROLLER_BUTTON_LEFTSTICK:     return "L3";
        case SDL_CONTROLLER_BUTTON_RIGHTSTICK:    return "R3";
        case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:  return "L1 / LB";
        case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: return "R1 / RB";
        case SDL_CONTROLLER_BUTTON_DPAD_UP:       return "D-Pad Up";
        case SDL_CONTROLLER_BUTTON_DPAD_DOWN:     return "D-Pad Down";
        case SDL_CONTROLLER_BUTTON_DPAD_LEFT:     return "D-Pad Left";
        case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:    return "D-Pad Right";
        default: {
            const char* name = SDL_GameControllerGetStringForButton(static_cast<SDL_GameControllerButton>(button));
            return (name && name[0] != '\0') ? std::string(name) : "Button";
        }
    }
}

} // namespace aos
