#pragma once
#include <windows.h>

namespace motion {
enum class Policy { Windows, TLauncher, Off };
inline Policy policy = Policy::Windows;
inline bool windowsEnabled = true;
inline constexpr bool resolve(Policy mode, bool windowsEnabled) {
    return mode == Policy::TLauncher || (mode == Policy::Windows && windowsEnabled);
}
static_assert(!resolve(Policy::Windows,false) && resolve(Policy::Windows,true));
static_assert(resolve(Policy::TLauncher,false) && resolve(Policy::TLauncher,true));
static_assert(!resolve(Policy::Off,false) && !resolve(Policy::Off,true));

inline void refreshWindows() {
    BOOL animated=TRUE;
    SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&animated,0);
    windowsEnabled=animated!=FALSE;
}
inline bool enabled() { return resolve(policy,windowsEnabled); }
}
