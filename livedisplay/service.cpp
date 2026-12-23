// SPDX-FileCopyrightText: 2023-2026 The LineageOS Project
// SPDX-License-Identifier: Apache-2.0

#define LOG_TAG "vendor.lineage.livedisplay-service.huawei"

#include "DisplayColorCalibration.h"

#include <android-base/logging.h>
#include <android/binder_manager.h>
#include <android/binder_process.h>

using aidl::vendor::lineage::livedisplay::DisplayColorCalibration;

int main() {
    ABinderProcess_setThreadPoolMaxThreadCount(0);
    std::shared_ptr<DisplayColorCalibration> dcc =
            ndk::SharedRefBase::make<DisplayColorCalibration>();

    const std::string instance = std::string() + DisplayColorCalibration::descriptor + "/default";
    binder_status_t status =
            AServiceManager_addService(dcc->asBinder().get(), instance.c_str());
    CHECK_EQ(status, STATUS_OK);

    ABinderProcess_joinThreadPool();
    return EXIT_FAILURE;
}
