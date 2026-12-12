/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once
#include "../../avatar/avatar.h"
#include "../../avatar/elements/feature.h"
#include "spring.h"
#include <lvgl.h>
#include <smooth_lvgl.hpp>
#include <memory>

namespace stackchan::avatar {

/**
 * @brief
 *
 */
class DefaultAvatar : public Avatar {
public:
    lv_color_t primaryColor   = lv_color_white();
    lv_color_t secondaryColor = lv_color_black();

    void init(lv_obj_t* parent, const lv_font_t* font = &lv_font_montserrat_16);
    uitk::lvgl_cpp::Container* getPanel() const;

private:
    std::unique_ptr<uitk::lvgl_cpp::Container> _pannel;
};

/**
 * @brief
 *
 */
class DefaultEyes : public Feature {
public:
    DefaultEyes(lv_obj_t* parent, lv_color_t primaryColor, lv_color_t secondaryColor, bool isLeftEye);
    ~DefaultEyes();

    void setPosition(const uitk::Vector2i& position) override;
    void setWeight(int weight) override;
    void setRotation(int rotation) override;
    void setEmotion(const Emotion& emotion) override;
    void setVisible(bool visible) override;
    void setSize(int size) override;
    void _update() override;

private:
    void render(bool force);

    bool _is_left_eye = false;

    // Animated state: setters move targets, _update() eases the rendered values toward them
    Spring _gaze_x{0, 7.0f, 0.8f};
    Spring _gaze_y{0, 7.0f, 0.8f};
    Spring _lid{100, 14.0f, 1.0f};
    Spring _rot{0, 4.0f, 0.7f};
    Spring _scale{0, 5.0f, 0.55f};
    FrameClock _clock;

    // Emotion layer, added on top of whatever modifiers set
    int _emo_size     = 0;
    int _emo_offset_x = 0;
    int _emo_offset_y = 0;

    // Large rotation changes (e.g. into the happy "^" eye) happen behind a quick blink
    bool _swap_pending     = false;
    float _swap_rot_target = 0;

    // Last values pushed to LVGL, to avoid redundant invalidation
    int _r_x = 0x7fff, _r_y = 0x7fff, _r_size = -1, _r_lid = 0x7fff, _r_rot = 0x7fff;

    std::unique_ptr<uitk::lvgl_cpp::Container> _container;
    std::unique_ptr<uitk::lvgl_cpp::Container> _eye;
    std::unique_ptr<uitk::lvgl_cpp::Container> _eyelid;
};

/**
 * @brief
 *
 */
class DefaultMouth : public Feature {
public:
    DefaultMouth(lv_obj_t* parent, lv_color_t primaryColor, lv_color_t secondaryColor);
    ~DefaultMouth();

    void setPosition(const uitk::Vector2i& position) override;
    void setWeight(int weight) override;
    void setRotation(int rotation) override;
    void setEmotion(const Emotion& emotion) override;
    void setVisible(bool visible) override;
    void _update() override;

private:
    void render(bool force);

    Spring _pos_x{0, 6.0f, 0.9f};
    Spring _pos_y{0, 6.0f, 0.9f};
    Spring _open{0, 14.0f, 0.85f};
    Spring _rot{0, 5.0f, 0.75f};
    // Emotion layer
    Spring _width_pct{100, 5.0f, 0.65f};
    Spring _open_floor{0, 6.0f, 0.8f};
    Spring _emo_rot{0, 4.0f, 0.75f};
    Spring _emo_y{0, 5.0f, 0.8f};
    FrameClock _clock;

    int _r_x = 0x7fff, _r_y = 0x7fff, _r_w = -1, _r_h = -1, _r_radius = -1, _r_rot = 0x7fff;

    std::unique_ptr<uitk::lvgl_cpp::Container> _mouth;
};

/**
 * @brief
 *
 */
class DefaultSpeechBubble : public SpeechBubble {
public:
    DefaultSpeechBubble(lv_obj_t* parent, lv_color_t primaryColor, lv_color_t secondaryColor, const lv_font_t* font);
    ~DefaultSpeechBubble();

    void setSpeech(std::string_view text) override;
    void clearSpeech() override;
    void setVisible(bool visible) override;
    void setTextFont(void* font) override;

private:
    std::unique_ptr<uitk::lvgl_cpp::Container> _container;
    std::unique_ptr<uitk::lvgl_cpp::Image> _arrow;
    std::unique_ptr<uitk::lvgl_cpp::Container> _bubble;
    std::unique_ptr<uitk::lvgl_cpp::Label> _text;
};

}  // namespace stackchan::avatar
