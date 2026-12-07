#pragma once

#include "core/config.hpp"

#include <SDL_events.h>
#include <SDL_gamecontroller.h>

#include <string>
#include <unordered_set>
#include <vector>

namespace aos {

struct ActionDefinition {
    std::string id;
    std::string labelKey;
};

struct StickState {
    float x = 0.0f;
    float y = 0.0f;
};

class InputManager {
public:
    InputManager() = default;
    ~InputManager();

    void Initialize();
    void Shutdown();
    void Update();

    bool ProcessEvent(const SDL_Event& event, InputConfig& config);

    bool IsActionHeld(const std::string& actionId, const InputConfig& config) const;
    StickState GetLeftStick(const InputConfig& config) const;

    void ClearTouchStates();
    void SetTouchActionState(const std::string& actionId, bool held);

    void BeginRebind(const std::string& actionId, bool forGamepad);
    void CancelRebind();
    bool IsRebinding() const { return rebinding_; }
    const std::string& RebindingAction() const { return rebindAction_; }
    bool IsRebindingGamepad() const { return rebindGamepad_; }

    bool HasController() const;
    std::string GetControllerName() const;
    void TestRumble(const InputConfig& config);

    static const std::vector<ActionDefinition>& GetActionDefinitions();
    static std::string GetKeyName(int scancode);
    static std::string GetGamepadButtonName(int button);

private:
    void OpenFirstAvailableController();
    void OpenControllerByDeviceIndex(int deviceIndex);
    void SwitchToInstanceId(SDL_JoystickID instanceId);
    void CloseController();
    static float ApplyDeadzone(int16_t rawValue, float deadzone);

    SDL_GameController* controller_ = nullptr;
    SDL_JoystickID controllerInstanceId_ = -1;

    bool rebinding_ = false;
    bool rebindGamepad_ = false;
    std::string rebindAction_;
    std::unordered_set<std::string> activeTouchActions_;
};

} // namespace aos
