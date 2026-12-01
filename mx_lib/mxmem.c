/**
    Copyright (c) 2005 MacroExpressions. All rights reserved.

  \brief Memory management abstraction or substitution
  \file mxmem.c

    Version control:
	$Date: 2004/08/07 $
	$Change: 70 $
	$Revision: #6 $
*/

//Malloc substitutes can go here
#include <string.h>
#include <stdio.h>
#include "mxmem.h"


static void (*errfunc)(void);

void mx_setNoMemHandler(void (*errf)(void))
{
    errfunc = errf;
}

void mx_memerr(void)
{
    if(errfunc==NULL) {
        perror("Out of memory\n");
    }
    else {
        errfunc();
    }
    exit(1);
}

#define MEMCUSHION_A 0 //Should be 0 when all's done
#define MEMCUSHION_R 0 //Should be 0 when all's done
#define MEMCUSHION_S 0 //Should be 0 when all's done

/** \brief A simple wrapper to ensure NULL is not returned
*/
void *mx_malloc(size_t size)
{
    void *p = malloc(size+MEMCUSHION_A);
    if(p==NULL) {
        mx_memerr();
    }
    return p;
}

/** \brief A simple wrapper to ensure NULL is not returned
*/
void *mx_realloc(void *src, size_t size)
{
    void *p = realloc(src, size+MEMCUSHION_R);
    if(p==NULL) {
        mx_memerr();
    }
    return p;
}

/* \brief A replacement for strdup
*/
char *mx_strdup(const char *src)
{
    char *dst = mx_malloc(strlen(src)+1+MEMCUSHION_S);
    strcpy(dst, src);
    return dst;
}
