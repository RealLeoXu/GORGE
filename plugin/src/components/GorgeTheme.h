#pragma once
// GORGE - Copyright (c) 2026 Leo Xu. AGPL-3.0, see LICENSE.
#include <atomic>

// light/dark theme, toggled by clicking the GORGE logo
namespace GorgeTheme
{
    inline std::atomic<bool> isDark { false };
}
