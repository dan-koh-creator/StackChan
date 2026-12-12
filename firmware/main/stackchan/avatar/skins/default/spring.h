/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once
#include <cmath>
#include <cstdint>

namespace stackchan::avatar {

/**
 * @brief Small damped spring used to ease face features toward their targets.
 *
 * Setters on a feature only move the target; the spring carries the rendered value there
 * over a few frames, so every change (emotion, blink, gaze, breathing, speech) is animated
 * instead of snapping. frequency is in Hz, damping 1.0 = no overshoot, < 1.0 = slight bounce.
 */
struct Spring {
    float value     = 0.0f;
    float velocity  = 0.0f;
    float target    = 0.0f;
    float frequency = 6.0f;
    float damping   = 1.0f;

    Spring() = default;
    Spring(float initial, float freqHz, float dampingRatio)
        : value(initial), target(initial), frequency(freqHz), damping(dampingRatio)
    {
    }

    void snap(float v)
    {
        value    = v;
        target   = v;
        velocity = 0.0f;
    }

    void step(float dtSec)
    {
        // Sub-step so long frames (e.g. while the voice pipeline is busy) stay stable
        const float max_step = 0.008f;
        const float omega    = 2.0f * 3.14159265f * frequency;
        while (dtSec > 0.0f) {
            float h = dtSec > max_step ? max_step : dtSec;
            float a = omega * omega * (target - value) - 2.0f * damping * omega * velocity;
            velocity += a * h;
            value += velocity * h;
            dtSec -= h;
        }
        if (std::fabs(target - value) < 0.05f && std::fabs(velocity) < 0.5f) {
            value    = target;
            velocity = 0.0f;
        }
    }

    bool settled() const
    {
        return value == target && velocity == 0.0f;
    }

    int get() const
    {
        return (int)std::lround(value);
    }
};

/**
 * @brief Frame clock shared by the face features, returns seconds since last call (capped).
 */
struct FrameClock {
    uint32_t last_ms = 0;

    float tick(uint32_t now_ms)
    {
        if (last_ms == 0) {
            last_ms = now_ms;
            return 0.0f;
        }
        uint32_t d = now_ms - last_ms;
        last_ms    = now_ms;
        if (d > 200) {
            d = 200;
        }
        return d / 1000.0f;
    }
};

}  // namespace stackchan::avatar
