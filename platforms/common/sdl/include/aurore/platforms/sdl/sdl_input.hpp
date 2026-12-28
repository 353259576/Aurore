// SPDX-FileCopyrightText: borealis contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <map>

#include <aurore/core/input.hpp>

#include <aurore/platforms/sdl/sdl.hpp>

namespace aurore
{

// Input manager for GLFW gamepad and keyboard
class SDLInputManager : public InputManager
{
  public:
    explicit SDLInputManager(SDL_Window* window);

    ~SDLInputManager();

    short getControllersConnectedCount() override;

    void updateUnifiedControllerState(ControllerState* state) override;

    void updateControllerState(ControllerState* state, int controller) override;

    bool getKeyboardKeyState(AuroreKeyboardScancode state) override;

    void updateTouchStates(std::vector<RawTouchState>* states) override;

    // A finger down, moved or lifted, as SDL reports it between two frames
    void updateTouchState(SDL_FingerID fingerId, float x, float y, bool pressed);

    void updateMouseStates(RawMouseState* state) override;

    void sendRumble(unsigned short controller, unsigned short lowFreqMotor, unsigned short highFreqMotor) override;

    void runloopStart() override;

    void setPointerLock(bool lock) override;
    void setPointerShape(PointerShape shape) override;

    void updateMouseMotion(SDL_MouseMotionEvent event);

    void updateMouseWheel(SDL_MouseWheelEvent event);

    void updateControllerSensorsUpdate(SDLGamepadSensorEvent event);

    void updateKeyboardState(SDL_KeyboardEvent event);

    /// Starts the SDL joystick/gamepad subsystem and enumerates connected controllers.
    /// Kept out of the constructor so window creation and the first frame don't wait
    /// for HID enumeration (hundreds of milliseconds on desktop).
    void startGamepadSupport();

  private:
    struct TouchFingerState
    {
        float x         = 0;
        float y         = 0;
        bool pressed    = false;
        bool reported   = false;
    };

    Point scrollOffset;
    Point wheelNotches; // since the last frame, as reported
    Point pointerOffset;
    Point pointerOffsetBuffer;
    bool pointerLocked = false;
    bool touchEventsSeen = false;
    std::map<int, TouchFingerState> touchFingers;
    bool gamepadSupportStarted = false;

    SDL_Window* window = nullptr;
};

};
