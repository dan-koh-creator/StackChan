/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */
#include "default.h"
#include <hal/hal.h>
#include <algorithm>
#include <cmath>

using namespace uitk;
using namespace uitk::lvgl_cpp;
using namespace stackchan::avatar;

static const Vector2i _mouth_pos        = Vector2i(0, 26);
static const Vector2i _mouth_min_offset = Vector2i(-16, -16);
static const Vector2i _mouth_max_offset = Vector2i(16, 16);
static const Vector2i _mouth_min_size   = Vector2i(90, 6);
static const Vector2i _mouth_max_size   = Vector2i(60, 50);
static const int _mouth_min_radius      = 0;
static const int _mouth_max_radius      = 16;

static float mouth_normalise_rotation(int rotation)
{
    int r = rotation % 3600;
    if (r > 1800) {
        r -= 3600;
    } else if (r < -1800) {
        r += 3600;
    }
    return (float)r;
}

static float mmap(float v, float in_min, float in_max, float out_min, float out_max)
{
    if (v < in_min) v = in_min;
    if (v > in_max) v = in_max;
    return out_min + (v - in_min) * (out_max - out_min) / (in_max - in_min);
}

DefaultMouth::DefaultMouth(lv_obj_t* parent, lv_color_t primaryColor, lv_color_t secondaryColor)
{
    _mouth = std::make_unique<Container>(parent);
    _mouth->setAlign(LV_ALIGN_CENTER);
    _mouth->setBorderWidth(0);
    _mouth->setBgColor(primaryColor);
    _mouth->removeFlag(LV_OBJ_FLAG_SCROLLABLE);

    Feature::setWeight(0);
    render(true);
}

DefaultMouth::~DefaultMouth()
{
    _mouth.reset();
}

void DefaultMouth::setPosition(const Vector2i& position)
{
    Element::setPosition(position);
    _pos_x.target = (float)_position.x;
    _pos_y.target = (float)_position.y;
}

void DefaultMouth::setWeight(int weight)
{
    Feature::setWeight(weight);
    _open.target = (float)_weight;
}

void DefaultMouth::setRotation(int rotation)
{
    Element::setRotation(rotation);
    _rot.target = mouth_normalise_rotation(rotation);
}

void DefaultMouth::setEmotion(const Emotion& emotion)
{
    if (getIgnoreEmotion()) {
        return;
    }

    // width %, minimum openness, extra tilt (0.1 deg), vertical offset (px)
    struct Style {
        int width;
        int floor;
        int rot;
        int dy;
    };
    Style st{100, 0, 0, 0};

    switch (emotion) {
        case Emotion::Happy:       st = {125, 0, 0, 0}; break;
        case Emotion::Angry:       st = {80, 0, 0, 3}; break;
        case Emotion::Sad:         st = {65, 0, 0, 5}; break;
        case Emotion::Doubt:       st = {70, 0, -70, 0}; break;
        case Emotion::Sleepy:      st = {55, 0, 0, 2}; break;
        case Emotion::Surprised:   st = {45, 55, 0, 4}; break;
        case Emotion::Love:        st = {110, 0, 0, 0}; break;
        case Emotion::Embarrassed: st = {55, 0, 0, 2}; break;
        case Emotion::Confused:    st = {70, 0, 90, 0}; break;
        case Emotion::Thinking:    st = {45, 0, -110, 2}; break;
        case Emotion::Wink:        st = {115, 0, 50, 0}; break;
        case Emotion::Cool:        st = {85, 0, -60, 0}; break;
        case Emotion::Silly:       st = {90, 30, 120, 2}; break;
        case Emotion::Neutral:
        default:                   st = {100, 0, 0, 0}; break;
    }

    _width_pct.target  = (float)st.width;
    _open_floor.target = (float)st.floor;
    _emo_rot.target    = (float)st.rot;
    _emo_y.target      = (float)st.dy;
}

void DefaultMouth::setVisible(bool visible)
{
    Element::setVisible(visible);
    _mouth->setHidden(!visible);
}

void DefaultMouth::_update()
{
    float dt = _clock.tick(GetHAL().millis());
    if (dt <= 0.0f) {
        return;
    }

    _pos_x.step(dt);
    _pos_y.step(dt);
    _open.step(dt);
    _rot.step(dt);
    _width_pct.step(dt);
    _open_floor.step(dt);
    _emo_rot.step(dt);
    _emo_y.step(dt);

    render(false);
}

void DefaultMouth::render(bool force)
{
    if (force) {
        _pos_x.snap((float)_position.x);
        _pos_y.snap((float)_position.y);
        _open.snap((float)_weight);
        _rot.snap(mouth_normalise_rotation(_rotation));
    }

    float open = std::max(_open.value, _open_floor.value);

    int w      = (int)std::lround(mmap(open, 0, 100, _mouth_min_size.x, _mouth_max_size.x) * _width_pct.value / 100.0f);
    int h      = (int)std::lround(mmap(open, 0, 100, _mouth_min_size.y, _mouth_max_size.y));
    int radius = (int)std::lround(mmap(open, 0, 100, _mouth_min_radius, _mouth_max_radius));
    w          = std::max(w, 6);
    h          = std::max(h, 4);
    // A held-open emotion mouth (surprised "o") rounds off into an oval
    float round_mix = mmap(_open_floor.value, 0, 50, 0, 1);
    radius          = std::max(radius, (int)std::lround(round_mix * std::min(w, h) / 2.0f));
    radius          = std::min(radius, std::min(w, h) / 2);

    if (w != _r_w || h != _r_h) {
        _mouth->setSize(w, h);
        _mouth->setTransformPivot(w / 2, h / 2);
        _r_w = w;
        _r_h = h;
    }
    if (radius != _r_radius) {
        _mouth->setRadius(radius);
        _r_radius = radius;
    }

    int x = _mouth_pos.x + (int)std::lround(mmap(_pos_x.value, -100, 100, _mouth_min_offset.x, _mouth_max_offset.x));
    int y = _mouth_pos.y + (int)std::lround(mmap(_pos_y.value, -100, 100, _mouth_min_offset.y, _mouth_max_offset.y)) +
            (int)std::lround(_emo_y.value);
    if (x != _r_x || y != _r_y) {
        _mouth->setPos(x, y);
        _r_x = x;
        _r_y = y;
    }

    int rot = (int)std::lround(_rot.value + _emo_rot.value);
    if (rot != _r_rot) {
        _mouth->setRotation(rot);
        _r_rot = rot;
    }
}
