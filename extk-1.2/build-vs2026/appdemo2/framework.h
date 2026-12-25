// framework.h : include file for standard system include files,
// or project specific include files
//

#pragma once

#include "targetver.h"
#define _CRT_NON_CONFORMING_SWPRINTFS
#define _CRT_SECURE_NO_WARNINGS
#define WIN32_LEAN_AND_MEAN             // Exclude rarely-used stuff from Windows headers
// windows.h defines min() and max() as macros unless NOMINMAX is set, and
// they break every std::min / std::max / std::clamp call in the demo. libex2
// defines it in exconfig.h for the same reason; this header is included first,
// so it has to agree.
#define NOMINMAX
// Windows Header Files
#include <windows.h>
#include <dwmapi.h>
// C RunTime Header Files
#include <stdlib.h>
#include <malloc.h>
#include <memory.h>
#include <tchar.h>
#define _USE_MATH_DEFINES
#include <math.h>
