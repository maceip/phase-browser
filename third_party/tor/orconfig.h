/* orconfig.h — platform dispatcher for Chromium builds */
#ifndef ORCONFIG_H_DISPATCH_
#define ORCONFIG_H_DISPATCH_

#if defined(ANDROID) || defined(__ANDROID__)
#include "orconfig_android/orconfig.h"
#elif defined(_WIN32)
#include "orconfig_win/orconfig.h"
#else
#include "orconfig_linux/orconfig.h"
#endif

#endif /* ORCONFIG_H_DISPATCH_ */
