// SPDX-FileCopyrightText: 2025-2026 The LineageOS Project
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <aidl/vendor/lineage/touch/BnGloveMode.h>

namespace aidl::vendor::lineage::touch {

class GloveMode : public BnGloveMode {
  public:
    GloveMode();
    ndk::ScopedAStatus getEnabled(bool* _aidl_return) override;
    ndk::ScopedAStatus setEnabled(bool enabled) override;

  private:
    bool mHasGloveMode;
};

}  // namespace aidl::vendor::lineage::touch
