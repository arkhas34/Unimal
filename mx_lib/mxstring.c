/**
    Copyright (c) 2004 MacroExpressions. All rights reserved.

  \brief platform dependency abstraction layer
  \file mxplatform.c

    Version control:
	$Date: 2004/08/07 $
	$Change: 70 $
	$Revision: #6 $
*/

#include <string.h>
#include "mxmem.h"

/** \brief concatenates up to len2 characters of str2 to str1
   \param str1 - base string
   \param str2 - string to join
   \len2 - max number of characters to join (0=unlimited)
   \return newly allocated joined string
*/
char *mx_strjoin(const char *str1, const char *str2, size_t len2)
{
    size_t len;
    char *ret;

    if(str2==NULL) {
        len2 = 0;
    }
    else {
        len = strlen(str2);
        if(len < len2 || len2 == 0) {
            len2 = len;
        }
    }
    if(str1==NULL) {
        len = 0;
    }
    else {
        len = strlen(str1);
    }

    ret = mx_malloc(len+len2+1);
    if(ret != NULL) {
        if(str1!=NULL) {
            memcpy(ret, str1, len);
        }
        if(str2!=NULL) {
            memcpy(ret+len, str2, len2);
        }
        ret[len+len2] = 0; //terminate
    }
    return ret;
}
