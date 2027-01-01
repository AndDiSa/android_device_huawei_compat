// SPDX-FileCopyrightText: 2026 The LineageOS Project
// SPDX-License-Identifier: Apache-2.0

#define LOG_TAG "android.hardware.vibrator-service.huawei"

#include "Vibrator.h"

#include <android-base/file.h>
#include <log/log.h>
#include <unistd.h>

#include <string>
#include <thread>

namespace aidl::android::hardware::vibrator {

namespace {

constexpr const char* kTimedOutputEnable = "/sys/class/timed_output/vibrator/enable";
constexpr const char* kLedsState = "/sys/class/leds/vibrator/state";
constexpr const char* kLedsDuration = "/sys/class/leds/vibrator/duration";
constexpr const char* kLedsActivate = "/sys/class/leds/vibrator/activate";
constexpr const char* kLedsBrightness = "/sys/class/leds/vibrator/brightness";

bool writeNode(const char* path, const std::string& val) {
    return ::android::base::WriteStringToFile(val, path);
}

bool triggerMs(int32_t timeoutMs) {
    if (access(kTimedOutputEnable, W_OK) == 0) {
        return writeNode(kTimedOutputEnable, std::to_string(timeoutMs));
    }
    if (access(kLedsActivate, W_OK) == 0 && access(kLedsDuration, W_OK) == 0) {
        if (access(kLedsState, W_OK) == 0) {
            writeNode(kLedsState, "1");
        }
        if (timeoutMs <= 0) {
            return writeNode(kLedsActivate, "0");
        }
        writeNode(kLedsActivate, "0");
        writeNode(kLedsDuration, std::to_string(timeoutMs));
        return writeNode(kLedsActivate, "1");
    }
    if (access(kLedsBrightness, W_OK) == 0) {
        return writeNode(kLedsBrightness, timeoutMs > 0 ? "255" : "0");
    }
    return false;
}

}  // namespace

ndk::ScopedAStatus Vibrator::getCapabilities(int32_t* _aidl_return) {
    *_aidl_return = IVibrator::CAP_ON_CALLBACK | IVibrator::CAP_PERFORM_CALLBACK;
    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus Vibrator::off() {
    triggerMs(0);
    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus Vibrator::on(int32_t timeoutMs,
                                const std::shared_ptr<IVibratorCallback>& callback) {
    if (timeoutMs < 0) {
        return ndk::ScopedAStatus::fromExceptionCode(EX_ILLEGAL_ARGUMENT);
    }
    triggerMs(timeoutMs);
    if (callback != nullptr) {
        std::thread([timeoutMs, callback]() {
            if (timeoutMs > 0) {
                usleep(static_cast<useconds_t>(timeoutMs) * 1000);
            }
            callback->onComplete();
        }).detach();
    }
    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus Vibrator::perform(Effect effect, EffectStrength /*strength*/,
                                     const std::shared_ptr<IVibratorCallback>& callback,
                                     int32_t* _aidl_return) {
    int32_t ms = 0;
    switch (effect) {
        case Effect::TICK:
        case Effect::TEXTURE_TICK:
            ms = 25;
            break;
        case Effect::CLICK:
            ms = 30;
            break;
        case Effect::HEAVY_CLICK:
            ms = 40;
            break;
        case Effect::DOUBLE_CLICK:
            ms = 50;
            break;
        default:
            return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
    }
    *_aidl_return = ms;
    return on(ms, callback);
}

ndk::ScopedAStatus Vibrator::getSupportedEffects(std::vector<Effect>* _aidl_return) {
    *_aidl_return = {Effect::CLICK, Effect::DOUBLE_CLICK, Effect::TICK, Effect::HEAVY_CLICK};
    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus Vibrator::setAmplitude(float /*amplitude*/) {
    return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

ndk::ScopedAStatus Vibrator::setExternalControl(bool /*enabled*/) {
    return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

ndk::ScopedAStatus Vibrator::getCompositionDelayMax(int32_t* _aidl_return) {
    *_aidl_return = 0;
    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus Vibrator::getCompositionSizeMax(int32_t* _aidl_return) {
    *_aidl_return = 0;
    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus Vibrator::getSupportedPrimitives(
        std::vector<CompositePrimitive>* _aidl_return) {
    _aidl_return->clear();
    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus Vibrator::getPrimitiveDuration(CompositePrimitive /*primitive*/,
                                                  int32_t* /*_aidl_return*/) {
    return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

ndk::ScopedAStatus Vibrator::compose(const std::vector<CompositeEffect>& /*composite*/,
                                     const std::shared_ptr<IVibratorCallback>& /*callback*/) {
    return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

ndk::ScopedAStatus Vibrator::getSupportedAlwaysOnEffects(std::vector<Effect>* _aidl_return) {
    _aidl_return->clear();
    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus Vibrator::alwaysOnEnable(int32_t /*id*/, Effect /*effect*/,
                                            EffectStrength /*strength*/) {
    return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

ndk::ScopedAStatus Vibrator::alwaysOnDisable(int32_t /*id*/) {
    return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

}  // namespace aidl::android::hardware::vibrator
