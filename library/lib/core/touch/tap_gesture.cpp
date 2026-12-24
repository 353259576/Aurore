// SPDX-FileCopyrightText: 2021 XITRIX
// SPDX-License-Identifier: Apache-2.0

#include <aurore.hpp>

#include <cmath>

namespace aurore
{

TapGestureRecognizer::TapGestureRecognizer(View* view, TapGestureConfig config)
{
    this->tapEvent.subscribe([view, config](TapGestureStatus status, Sound* soundToPlay)
        {
        if (status.state != GestureState::INTERRUPTED && status.state != GestureState::FAILED)
            Application::giveFocus(view);
        for (auto& action : view->getActions())
        {
            if (action->getType() != ACTION_GAMEPAD || action->getButton() != BUTTON_A)
                continue;

            if (action->isAvailable())
            {
                if (config.highlightOnSelect)
                    view->playClickAnimation(status.state != GestureState::UNSURE);

                switch (status.state)
                {
                    case GestureState::UNSURE:
                        // On touch there's no hover: the press-down would otherwise
                        // play a focus sound right before the release click. Skip it.
                        if (Application::getInputType() != InputType::TOUCH)
                            *soundToPlay = config.unsureSound;
                        break;
                    case GestureState::FAILED:
                    case GestureState::INTERRUPTED:
                        *soundToPlay = config.failedSound;
                        break;
                    case GestureState::END:
                        *soundToPlay = action->getActionListener()(view) ? action->getSound() : SOUND_CLICK_ERROR;
                        break;
                    default:
                        break;
                }
            }
        } });
}

TapGestureRecognizer::TapGestureRecognizer(View* view, std::function<void()> respond, TapGestureConfig config)
{
    this->tapEvent.subscribe([view, respond, config](TapGestureStatus status, Sound* soundToPlay)
        {
        if (status.state != GestureState::INTERRUPTED && status.state != GestureState::FAILED)
            Application::giveFocus(view);
        if (config.highlightOnSelect)
            view->playClickAnimation(status.state != GestureState::UNSURE);

        switch (status.state)
        {
            case GestureState::UNSURE:
                // On touch there's no hover: the press-down would otherwise
                // play a focus sound right before the release click. Skip it.
                if (Application::getInputType() != InputType::TOUCH)
                    *soundToPlay = config.unsureSound;
                break;
            case GestureState::FAILED:
            case GestureState::INTERRUPTED:
                *soundToPlay = config.failedSound;
                break;
            case GestureState::END:
                *soundToPlay = config.endSound;
                respond();
                break;
            default:
                break;
        } });
}

TapGestureRecognizer::TapGestureRecognizer(TapGestureEvent::Callback respond)
{
    tapEvent.subscribe(respond);
}

GestureState TapGestureRecognizer::recognitionLoop(TouchState touch, MouseState mouse, View* view, Sound* soundToPlay)
{
    TouchPhase phase = touch.phase;
    Point position   = touch.position;
    const bool mouseInput = phase == TouchPhase::NONE;

    if (mouseInput)
    {
        position = mouse.position;
        phase    = mouse.leftButton;
    }

    if (!enabled || phase == TouchPhase::NONE)
        return GestureState::FAILED;

    // If not first touch frame and state is
    // INTERRUPTED or FAILED, stop recognition
    if (phase != TouchPhase::START)
    {
        if (this->state == GestureState::INTERRUPTED || this->state == GestureState::FAILED)
        {
            if (this->state != lastState)
                this->tapEvent.fire(getCurrentStatus(), soundToPlay);

            lastState = this->state;
            return this->state;
        }
    }

    switch (phase)
    {
        case TouchPhase::START:
            this->state         = forceRecognision ? GestureState::START : GestureState::UNSURE;
            this->position      = position;
            this->startPosition = position;
            this->fromMouse     = mouseInput;
            this->tapEvent.fire(getCurrentStatus(), soundToPlay);
            break;
        case TouchPhase::STAY:
            if (this->fromMouse)
            {
                // A mouse pointer that leaves the view cancels the click
                Rect frame = view->getFrame();
                if (!frame.pointInside(position))
                {
                    this->state = GestureState::FAILED;
                    this->tapEvent.fire(getCurrentStatus(), soundToPlay);
                }
            }
            else if (fabs(position.x - this->startPosition.x) > TOUCH_SLOP ||
                     fabs(position.y - this->startPosition.y) > TOUCH_SLOP)
            {
                // A finger that wandered off is a drag, not a tap. Small
                // drift past a small view's edge still taps it.
                this->state = GestureState::FAILED;
                this->tapEvent.fire(getCurrentStatus(), soundToPlay);
            }
            break;
        case TouchPhase::END:
            this->state = GestureState::END;
            this->tapEvent.fire(getCurrentStatus(), soundToPlay);
            break;
        case TouchPhase::NONE:
            this->state = GestureState::FAILED;
            break;
    }

    lastState = this->state;
    return this->state;
}

TapGestureStatus TapGestureRecognizer::getCurrentStatus()
{
    return TapGestureStatus {
        .state    = this->state,
        .position = this->position,
    };
}

};
