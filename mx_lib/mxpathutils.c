/**
    Copyright (c) 2004 MacroExpressions. All rights reserved.

  \brief platform-independent layer of path manupulation utils
  \file mxplatform.c

    Version control:
	$Date:  $
	$Change: $
	$Revision: $
*/

#include <string.h>
#include "mxmem.h"
#include "platform.h"

/** \brief Combines base and relative path in a single path
    \param base - base path
    \param relname - a name with a valid path segment
    \param brk - an index past the valid path segment in relname;
    \return a newly allocated combined pathname
*/
char *mx_moveRelativePath(const char *base, const char *relname, size_t brk)
{
    //If relname is not in fact relative, fail
    char *ret;
    size_t len;
    size_t add_slash = 0;

    len = strlen(base);
    //assume base is long enough
    if(len != 0 && !isslash(base[len-1]) && brk>0) {
        add_slash = 1;
    }
    
    ret = mx_malloc(len+add_slash+brk+1);
    if(ret!=NULL) {
        memcpy(ret, base, len);
        if(add_slash) {
            ret[len] = SLASH;
        }
        memcpy(ret+len+add_slash, relname, brk); //end without a slash
        ret[len+add_slash+brk] = 0; //terminate
    }
    return ret;
}
