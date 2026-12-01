
#ifndef _USTDINT_H_
#define _USTDINT_H_

#include <limits.h>
// missing constants
#ifndef MAXFLOAT
#define MAXFLOAT        3.402823466e+38f
#endif
#ifndef M_PI
#define M_PI            3.14159265358979323846f
#endif
#ifndef M_SQRT1_2
#define M_SQRT1_2       0.70710678118654752440f
#endif


/* stuff specific to visual studio */
#   ifdef _MSC_VER

// missing functions
//lint ++flb
#       define hypotf        (float)hypot
#       define snprintf      _snprintf
//lint --flb
//we better not use it! #       define PATH_MAX      MAX_PATH

#   endif /* _MSC_VER */

#if defined(_MSC_VER) && _MSC_VER < 1600
/* VC6 through VC9 lack <stdint.h>. Their int is signed 32-bit. */
#if INT_MAX != 2147483647 || INT_MIN != (-2147483647 - 1)
#error Unsupported int range for the legacy MSVC typedefs
#endif

// missing types
typedef signed char     int8_t;
typedef unsigned char   uint8_t;
typedef signed short    int16_t;
typedef unsigned short  uint16_t;
typedef signed int      int32_t;
typedef unsigned int    uint32_t;
typedef __int64         int64_t;
//doesn't exist typedef __uint64        uint32_t;
typedef int64_t intmax_t;

#ifndef INT32_MAX
#define INT32_MAX INT_MAX
#endif
#ifndef INT32_MIN
#define INT32_MIN INT_MIN
#endif
#if INT32_MIN != INT_MIN || INT32_MAX != INT_MAX
#error Conflicting 32-bit limits for legacy MSVC
#endif


#   else
#       include <stdint.h>
#   endif /* pre-VC10 fallback */

#endif // _USTDINT_H_

