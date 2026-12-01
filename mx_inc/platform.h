/**
    Copyright (c) 2004 MacroExpressions. All rights reserved.

  \brief platform dependency abstraction layer
  \file platform.h

    Version control:
	$Date: 2026/11/27 $
	$Change: 275 $
	$Revision: #9 $
*/

#ifndef PLATFORM_H_
#define PLATFORM_H_

//borrowed from snob's snobpriv.h, platform.c
typedef enum {spec_local, spec_relative, spec_global, spec_malformed} spec_t;
//classify the spec and save the last slash position in brk (endpos if none)
#ifdef _WIN32
#   define isslash(c) ((c)=='/' || (c)=='\\')
#   define SLASH '\\'
#   define strcasecmp(s, t) _stricmp((s), (t))
#	if defined(_MSC_VER) && !defined(__cplusplus)
#		define inline __inline
#	endif
#	define access _access
#else
/* Assume Linux */
#include <unistd.h>
#   define isslash(c) ((c)=='/')
#   define SLASH '/'
#endif

#define mx_access(file, mode) access((file), (mode))

extern int mx_chdir(const char *dirname);
extern char *mx_getcwd(void);
extern const char *lastslashpos(const char *fname);
extern spec_t islocalspec(const char *fname, int *brk);
extern spec_t islocaldirspec(const char *fname, int *brk);

/** \brief Combines base and relative path in a single path
    \param base - base path
    \param relname - a name with a valid path segment
    \param brk - an index past the valid path segment
    \return a newly allocated combined pathname
*/
extern char *mx_moveRelativePath(const char *base, const char *relname, size_t brk);

#endif //PLATFORM_H_
