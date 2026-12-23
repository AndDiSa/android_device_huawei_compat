// SPDX-FileCopyrightText: 2026 The LineageOS Project
// SPDX-License-Identifier: Apache-2.0

#define LOG_TAG "android.hardware.memtrack-service.huawei"

#include "Memtrack.h"

#include <hardware/hardware.h>
#include <log/log.h>

#include <vector>

namespace aidl::android::hardware::memtrack {

Memtrack::Memtrack() {
    const hw_module_t* hw_module = nullptr;
    int err = hw_get_module(MEMTRACK_HARDWARE_MODULE_ID, &hw_module);
    if (err != 0 || hw_module == nullptr) {
        ALOGW("hw_get_module(%s) failed: %d", MEMTRACK_HARDWARE_MODULE_ID, err);
        return;
    }

    if (!hw_module->methods || !hw_module->methods->open) {
        mModule = reinterpret_cast<const memtrack_module_t*>(hw_module);
    } else {
        hw_device_t* dev = nullptr;
        err = hw_module->methods->open(hw_module, MEMTRACK_HARDWARE_MODULE_ID, &dev);
        if (err != 0) {
            ALOGE("Failed to open legacy memtrack module: %d", err);
            return;
        }
        mModule = reinterpret_cast<const memtrack_module_t*>(dev);
    }

    if (mModule && mModule->init) {
        mModule->init(mModule);
    }
}

ndk::ScopedAStatus Memtrack::getMemory(int pid, MemtrackType type,
                                       std::vector<MemtrackRecord>* _aidl_return) {
    if (_aidl_return == nullptr) {
        return ndk::ScopedAStatus::fromExceptionCode(EX_ILLEGAL_ARGUMENT);
    }
    _aidl_return->clear();

    if (pid < 0) {
        return ndk::ScopedAStatus::fromExceptionCode(EX_ILLEGAL_ARGUMENT);
    }
    const int legacy_type = static_cast<int>(type);
    if (legacy_type < MEMTRACK_TYPE_OTHER || legacy_type >= MEMTRACK_NUM_TYPES) {
        return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
    }
    if (!mModule || !mModule->getMemory) {
        return ndk::ScopedAStatus::ok();
    }

    size_t count = 0;
    int ret = mModule->getMemory(mModule, pid, legacy_type, nullptr, &count);
    if (ret == -ENODEV) {
        return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
    }
    if (ret != 0 || count == 0) {
        return ndk::ScopedAStatus::ok();
    }

    std::vector<memtrack_record> legacy_records(count);
    ret = mModule->getMemory(mModule, pid, legacy_type, legacy_records.data(), &count);
    if (ret != 0) {
        return ndk::ScopedAStatus::ok();
    }

    _aidl_return->resize(count);
    for (size_t i = 0; i < count; ++i) {
        (*_aidl_return)[i].sizeInBytes = static_cast<int64_t>(legacy_records[i].size_in_bytes);
        (*_aidl_return)[i].flags = static_cast<int32_t>(legacy_records[i].flags);
    }
    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus Memtrack::getGpuDeviceInfo(std::vector<DeviceInfo>* _aidl_return) {
    if (_aidl_return == nullptr) {
        return ndk::ScopedAStatus::fromExceptionCode(EX_ILLEGAL_ARGUMENT);
    }
    _aidl_return->clear();
    _aidl_return->push_back(DeviceInfo{.id = 0, .name = "mali"});
    return ndk::ScopedAStatus::ok();
}

}  // namespace aidl::android::hardware::memtrack
