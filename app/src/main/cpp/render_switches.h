#pragma once
// Renderer optimization switches (renderer train R-series). Every
// optimization keeps its previous path, and each one can be turned off at
// GL context creation with no rebuild, so one APK can be measured both ways:
//   adb shell setprop debug.ramen.<name> 0    (1 forces it on)
//   then force-stop and relaunch the game.
// An unset property, or any value other than "0" or "1", keeps the default.
// Read once per context in initialize(); host builds always get the default.
#include <cstdio>
#ifdef __ANDROID__
#include <sys/system_properties.h>
#endif
namespace ramen {
inline bool rendererSwitch(const char *name, bool fallback) {
#ifdef __ANDROID__
  char key[PROP_NAME_MAX];
  const int n = std::snprintf(key, sizeof(key), "debug.ramen.%s", name);
  if (n <= 0 || n >= static_cast<int>(sizeof(key)))
    return fallback;
  char value[PROP_VALUE_MAX] = {};
  if (__system_property_get(key, value) == 1) {
    if (value[0] == '0')
      return false;
    if (value[0] == '1')
      return true;
  }
#else
  (void)name;
#endif
  return fallback;
}
} // namespace ramen
