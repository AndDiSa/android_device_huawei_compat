// SPDX-FileCopyrightText: 2025-2026 The LineageOS Project
// SPDX-License-Identifier: Apache-2.0

#include "GloveMode.h"

#include <android-base/file.h>
#include <android-base/logging.h>
#include <android-base/strings.h>
#include <unistd.h>

namespace aidl::vendor::lineage::touch {

namespace {
constexpr const char kControlPath[] = "/sys/touchscreen/touch_glove";
}

GloveMode::GloveMode() {
    mHasGloveMode = (access(kControlPath, F_OK) == 0);
}

ndk::ScopedAStatus GloveMode::getEnabled(bool* _aidl_return) {
    if (!mHasGloveMode) {
        *_aidl_return = false;
        return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
    }

    std::string buf;
    if (!::android::base::ReadFileToString(kControlPath, &buf)) {
        LOG(ERROR) << "Failed to read " << kControlPath;
        return ndk::ScopedAStatus::fromExceptionCode(EX_SERVICE_SPECIFIC);
    }

    *_aidl_return = (std::stoi(::android::base::Trim(buf)) == 1);
    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus GloveMode::setEnabled(bool enabled) {
    if (!mHasGloveMode) {
        return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
    }

    if (!::android::base::WriteStringToFile(enabled ? "1" : "0", kControlPath)) {
        LOG(ERROR) << "Failed to write " << kControlPath;
        return ndk::ScopedAStatus::fromExceptionCode(EX_SERVICE_SPECIFIC);
    }

    return ndk::ScopedAStatus::ok();
}

}  // namespace aidl::vendor::lineage::touch
