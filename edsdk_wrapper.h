/*
 * edsdk_wrapper.h - EDSDK compatibility wrapper
 * 
 * This header fixes compatibility issues between EDSDK headers and modern macOS
 */

#ifndef _EDSDK_WRAPPER_H_
#define _EDSDK_WRAPPER_H_

// Fix for __int64 type issue
#ifndef __int64
#define __int64 long long
#endif

// Fix for WCHAR type issue
#ifndef WCHAR
#define WCHAR wchar_t
#endif

// Fix for bool type issue
#ifndef bool
#define bool _Bool
#endif

// Fix for TARGET_OS_LINUX warnings
#ifndef TARGET_OS_LINUX
#define TARGET_OS_LINUX 0
#endif

// Include EDSDK headers after fixing types
#include "EDSDK/Header/EDSDK.h"
#include "EDSDK/Header/EDSDKTypes.h"
#include "EDSDK/Header/EDSDKErrors.h"

#endif /* _EDSDK_WRAPPER_H_ */
