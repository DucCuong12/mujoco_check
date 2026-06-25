#pragma once

#include <iostream>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <unitree/dds_wrapper/common/unitree_joystick.hpp>
#include "joystick/joystick.h"
#include <memory>

namespace {

inline float normAxis(int value, int max_value)
{
    return static_cast<float>(value) / static_cast<float>(max_value);
}

inline float triggerAxisPositive(int value, int max_value)
{
    const float v = static_cast<float>(value) / static_cast<float>(max_value);
    if (v < 0.1f) {
        return 0.0f;
    }
    return std::min(1.0f, v);
}

// Triggers that rest at -32767 and rise toward +32767 when pressed (common on PS pads).
inline float triggerAxisBipolar(int value, int max_value)
{
    const float v = static_cast<float>(value) / static_cast<float>(max_value);
    if (v < -0.85f) {
        return 0.0f;
    }
    return std::clamp((v + 1.0f) * 0.5f, 0.0f, 1.0f);
}

inline float dualSenseLeftTrigger(const Joystick& js, int max_value)
{
    float lt = 0.0f;
    lt = std::max(lt, triggerAxisPositive(js.axis_[4], max_value));
    lt = std::max(lt, triggerAxisBipolar(js.axis_[2], max_value));
    lt = std::max(lt, triggerAxisBipolar(js.axis_[3], max_value));
    if (js.button_[6] || js.button_[8]) {
        lt = 1.0f;
    }
    return lt;
}

inline float dualSenseRightTrigger(const Joystick& js, int max_value)
{
    float rt = 0.0f;
    rt = std::max(rt, triggerAxisPositive(js.axis_[5], max_value));
    rt = std::max(rt, triggerAxisBipolar(js.axis_[4], max_value));
    if (js.button_[7] || js.button_[9]) {
        rt = 1.0f;
    }
    return rt;
}

inline void configureTriggers(unitree::common::UnitreeJoystick& joy)
{
    joy.LT.smooth = 1.0f;
    joy.RT.smooth = 1.0f;
    joy.LT.threshold = 0.15f;
    joy.RT.threshold = 0.15f;
    joy.LT.deadzone = 0.0f;
    joy.RT.deadzone = 0.0f;
}

// Analog sticks: large deadzone + no smoothing so release → command goes to zero immediately.
inline void configureSticks(unitree::common::UnitreeJoystick& joy)
{
    constexpr float kStickDeadzone = 0.20f;
    for (unitree::common::Axis* axis : {&joy.lx, &joy.ly, &joy.rx, &joy.ry}) {
        axis->deadzone = kStickDeadzone;
        axis->smooth = 1.0f;
    }
}

inline float stickAxis(int value, int max_value, float deadzone = 0.20f)
{
    const float v = static_cast<float>(value) / static_cast<float>(max_value);
    return std::fabs(v) < deadzone ? 0.0f : v;
}

inline bool hatUp(int value) { return value < -1000; }
inline bool hatDown(int value) { return value > 1000; }
inline bool hatLeft(int value) { return value < -1000; }
inline bool hatRight(int value) { return value > 1000; }

}
class XBoxJoystick : public unitree::common::UnitreeJoystick
{
public:
    XBoxJoystick(std::string device, int bits = 15)
	: unitree::common::UnitreeJoystick()
	{
		js_ = std::make_unique<Joystick>(device);
		if(!js_->isFound()) {
			std::cout << "Error: Joystick open failed." << std::endl;
			exit(1);
		}
        max_value_ = 1 << (bits - 1);
        configureTriggers(*this);
        configureSticks(*this);
	}

    void update() override
    {
        js_->getState();
        back(js_->button_[6]);
        start(js_->button_[7]);
        LB(js_->button_[4]);
        RB(js_->button_[5]);
        A(js_->button_[0]);
        B(js_->button_[1]); 
        X(js_->button_[2]);
        Y(js_->button_[3]);
        up(hatUp(js_->axis_[7]) || js_->button_[11]);
        down(hatDown(js_->axis_[7]) || js_->button_[12]);
        left(hatLeft(js_->axis_[6]) || js_->button_[13]);
        right(hatRight(js_->axis_[6]) || js_->button_[14]);
        LT(triggerAxisPositive(js_->axis_[2], max_value_));
        RT(triggerAxisPositive(js_->axis_[5], max_value_));
        lx(stickAxis(js_->axis_[0], max_value_));
        ly(-stickAxis(js_->axis_[1], max_value_));
        rx(stickAxis(js_->axis_[3], max_value_));
        ry(-stickAxis(js_->axis_[4], max_value_));
    }
private:
	std::unique_ptr<Joystick> js_;
	int max_value_;
};


// PS5 DualSense on Linux (hid-playstation): L2/R2 are axes 4/5, not 2/5 like Xbox.
class DualSenseJoystick : public unitree::common::UnitreeJoystick
{
public:
    DualSenseJoystick(std::string device, int bits = 15)
	: unitree::common::UnitreeJoystick()
	{
		js_ = std::make_unique<Joystick>(device);
		if(!js_->isFound()) {
			std::cout << "Error: Joystick open failed." << std::endl;
			exit(1);
		}
        max_value_ = 1 << (bits - 1);
        configureTriggers(*this);
        configureSticks(*this);
	}

    void update() override
    {
        js_->getState();
        LT(dualSenseLeftTrigger(*js_, max_value_));
        RT(dualSenseRightTrigger(*js_, max_value_));
        back(0);
        start(js_->button_[9]);
        LB(js_->button_[4]);
        RB(js_->button_[5]);
        A(js_->button_[0]);
        B(js_->button_[1]);
        X(js_->button_[2]);
        Y(js_->button_[3]);
        up(hatUp(js_->axis_[7]) || js_->button_[11]);
        down(hatDown(js_->axis_[7]) || js_->button_[12]);
        left(hatLeft(js_->axis_[6]) || js_->button_[13]);
        right(hatRight(js_->axis_[6]) || js_->button_[14]);
        lx(stickAxis(js_->axis_[0], max_value_));
        ly(-stickAxis(js_->axis_[1], max_value_));
        rx(stickAxis(js_->axis_[2], max_value_));
        ry(-stickAxis(js_->axis_[3], max_value_));
    }
private:
	std::unique_ptr<Joystick> js_;
	int max_value_;
};


class SwitchJoystick : public unitree::common::UnitreeJoystick
{
public:
    SwitchJoystick(std::string device, int bits = 15)
	: unitree::common::UnitreeJoystick()
	{
		js_ = std::make_unique<Joystick>(device);
		if(!js_->isFound()) {
			std::cout << "Error: Joystick open failed." << std::endl;
			exit(1);
		}
        max_value_ = 1 << (bits - 1);
        configureTriggers(*this);
        configureSticks(*this);
	}

    void update() override
    {
        js_->getState();
        back(js_->button_[10]);
        start(js_->button_[11]);
        LB(js_->button_[6]);
        RB(js_->button_[7]);
        A(js_->button_[0]);
        B(js_->button_[1]); 
        X(js_->button_[3]);
        Y(js_->button_[4]);
        up(js_->axis_[7] < 0);
        down(js_->axis_[7] > 0);
        left(js_->axis_[6] < 0);
        right(js_->axis_[6] > 0);
        LT(js_->axis_[5] > 0);
        RT(js_->axis_[4] > 0);
        lx(stickAxis(js_->axis_[0], max_value_));
        ly(-stickAxis(js_->axis_[1], max_value_));
        rx(stickAxis(js_->axis_[2], max_value_));
        ry(-stickAxis(js_->axis_[3], max_value_));
    }
private:
	std::unique_ptr<Joystick> js_;
	int max_value_;
};