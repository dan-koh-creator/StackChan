/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */
#include "default.h"
#include <hal/hal.h>
#include <cmath>

using namespace uitk;
using namespace uitk::lvgl_cpp;
using namespace stackchan::avatar;

static const Vector2i _eye_pos        = Vector2i(-70, -16);
static const Vector2i _eye_min_offset = Vector2i(-16, -16);
static const Vector2i _eye_max_offset = Vector2i(16, 16);
static const Vector2i _eye_size_limit = Vector2i(8, 32);

// Rotation changes bigger than this (0.1 degree units) are hidden behind a blink
static const float _swap_rotation_threshold = 600.0f;

static float normalise_rotation(int rotation)
{
    // Accept both 0~3600 and signed input, return -1800~1800
    int r = rotation % 3600;
    if (r > 1800) {
        r -= 3600;
    } else if (r < -1800) {
        r += 3600;
    }
    return (float)r;
}

static float mapf(float v, float in_min, float in_max, float out_min, float out_max)
{
    if (v < in_min) v = in_min;
    if (v > in_max) v = in_max;
    return out_min + (v - in_min) * (out_max - out_min) / (in_max - in_min);
}

DefaultEyes::DefaultEyes(lv_obj_t* parent, lv_color_t primaryColor, lv_color_t secondaryColor, bool isLeftEye)
{
    _is_left_eye = isLeftEye;

    _container = std::make_unique<Container>(parent);
    _container->setRadius(0);
    _container->setAlign(LV_ALIGN_CENTER);
    _container->setBorderWidth(0);
    _container->setBgOpa(0);
    _container->removeFlag(LV_OBJ_FLAG_SCROLLABLE);
    _container->setPadding(0, 0, 0, 0);
    _container->setTransformPivot(_eye_size_limit.y / 2, _eye_size_limit.y / 2);
    _container->setSize(_eye_size_limit.y, _eye_size_limit.y);

    _eye = std::make_unique<Container>(_container->get());
    _eye->setRadius(LV_RADIUS_CIRCLE);
    _eye->align(LV_ALIGN_CENTER, 0, 0);
    _eye->setBorderWidth(0);
    _eye->setBgColor(primaryColor);
    _eye->removeFlag(LV_OBJ_FLAG_SCROLLABLE);

    _eyelid = std::make_unique<Container>(_container->get());
    _eyelid->setRadius(0);
    _eyelid->align(LV_ALIGN_CENTER, 0, 0);
    _eyelid->setBorderWidth(0);
    _eyelid->setBgColor(secondaryColor);
    _eyelid->removeFlag(LV_OBJ_FLAG_SCROLLABLE);

    Feature::setSize(0);
    Feature::setWeight(100);
    render(true);
}

DefaultEyes::~DefaultEyes()
{
    _eyelid.reset();
    _eye.reset();
    _container.reset();
}

void DefaultEyes::setPosition(const Vector2i& position)
{
    Element::setPosition(position);
    _gaze_x.target = (float)_position.x;
    _gaze_y.target = (float)_position.y;
}

void DefaultEyes::setWeight(int weight)
{
    Feature::setWeight(weight);
    // Lid target is resolved in _update() so a pending blink-swap can hold it closed
}

void DefaultEyes::setRotation(int rotation)
{
    Element::setRotation(rotation);

    float target = normalise_rotation(rotation);
    if (std::fabs(target - _rot.value) > _swap_rotation_threshold) {
        _swap_pending    = true;
        _swap_rot_target = target;
    } else {
        _swap_pending = false;
        _rot.target   = target;
    }
}

void DefaultEyes::setSize(int size)
{
    Feature::setSize(size);
    _scale.target = (float)(_size + _emo_size);
}

void DefaultEyes::setEmotion(const Emotion& emotion)
{
    if (getIgnoreEmotion()) {
        return;
    }

    // weight, rotation (mirrored for the right eye), size offset, gaze offset
    struct Style {
        int weight;
        int rotation;
        int size;
        int dx;
        int dy;
    };

    const bool L = _is_left_eye;
    Style st{100, 0, 0, 0, 0};

    switch (emotion) {
        case Emotion::Neutral:
            st = {100, 0, 0, 0, 0};
            break;
        case Emotion::Happy:
            st = {72, 1550, 0, 0, 0};
            break;
        case Emotion::Angry:
            st = {70, 450, 5, 0, 0};
            break;
        case Emotion::Sad:
            st = {70, -400, -5, 0, 20};
            break;
        case Emotion::Doubt:
            // Skeptical: one eye narrower than the other
            st = L ? Style{85, 0, 0, 0, 0} : Style{60, 100, -10, 0, 0};
            break;
        case Emotion::Sleepy:
            st = {35, -50, 0, 0, 15};
            break;
        case Emotion::Surprised:
            st = {100, 0, 55, 0, -15};
            break;
        case Emotion::Love:
            st = {68, 1550, 10, 0, 0};
            break;
        case Emotion::Embarrassed:
            st = {72, 1550, -20, 0, 15};
            break;
        case Emotion::Confused:
            st = L ? Style{100, 0, 25, 0, 0} : Style{65, 150, -20, 0, 5};
            break;
        case Emotion::Thinking:
            st = {80, 0, -5, -45, -60};
            break;
        case Emotion::Wink:
            st = L ? Style{100, 0, 10, 0, 0} : Style{62, 1550, 0, 0, 0};
            break;
        case Emotion::Cool:
            st = {52, 0, 10, 0, 0};
            break;
        case Emotion::Silly:
            st = L ? Style{100, 0, 45, 0, -10} : Style{90, 0, -30, 0, 10};
            break;
        default:
            break;
    }

    _emo_size     = st.size;
    _emo_offset_x = st.dx;
    _emo_offset_y = st.dy;
    _scale.target = (float)(_size + _emo_size);

    setWeight(st.weight);
    setRotation(L ? st.rotation : -st.rotation);
}

void DefaultEyes::setVisible(bool visible)
{
    Element::setVisible(visible);
    _container->setHidden(!visible);
}

void DefaultEyes::_update()
{
    float dt = _clock.tick(GetHAL().millis());
    if (dt <= 0.0f) {
        return;
    }

    // Resolve lid target: closed while a blink-swap is waiting to flip the eye shape
    _lid.target = _swap_pending ? 0.0f : (float)_weight;
    if (_swap_pending && _lid.value < 6.0f) {
        _rot.snap(_swap_rot_target);
        _swap_pending = false;
        _lid.target   = (float)_weight;
    }

    _gaze_x.step(dt);
    _gaze_y.step(dt);
    _lid.step(dt);
    _rot.step(dt);
    _scale.step(dt);

    render(false);
}

void DefaultEyes::render(bool force)
{
    if (force) {
        _gaze_x.snap((float)_position.x);
        _gaze_y.snap((float)_position.y);
        _lid.snap((float)_weight);
        _rot.snap(normalise_rotation(_rotation));
        _scale.snap((float)(_size + _emo_size));
    }

    // Size
    int eye_px = (int)std::lround(mapf(_scale.value, -100, 100, _eye_size_limit.x, _eye_size_limit.y));
    if (eye_px != _r_size) {
        _eye->setSize(eye_px, eye_px);
        _eyelid->setSize(eye_px, eye_px);
        _r_size = eye_px;
    }

    // Lid: 100 = fully open (lid moved up by the eye height), 0 = fully covered
    int lid_y = -(int)std::lround(mapf(_lid.value, 0, 100, 0, (float)eye_px));
    if (lid_y != _r_lid) {
        _eyelid->setY(lid_y);
        _r_lid = lid_y;
    }

    // Position (gaze + emotion offset)
    float gx = _gaze_x.value + _emo_offset_x;
    float gy = _gaze_y.value + _emo_offset_y;
    int pos_x = _is_left_eye ? _eye_pos.x : -_eye_pos.x;
    pos_x += (int)std::lround(mapf(gx, -130, 130, _eye_min_offset.x * 1.3f, _eye_max_offset.x * 1.3f));
    int pos_y = _eye_pos.y + (int)std::lround(mapf(gy, -130, 130, _eye_min_offset.y * 1.3f, _eye_max_offset.y * 1.3f));
    if (pos_x != _r_x || pos_y != _r_y) {
        _container->setPos(pos_x, pos_y);
        _r_x = pos_x;
        _r_y = pos_y;
    }

    // Rotation
    int rot = (int)std::lround(_rot.value);
    if (rot != _r_rot) {
        _container->setRotation(rot);
        _r_rot = rot;
    }
}
