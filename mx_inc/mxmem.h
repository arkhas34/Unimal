/**
    Copyright (c) 2004 MacroExpressions. All rights reserved.

  \brief Memory management abstraction or substitution
  \file mxplatform.c

    Version control:
	$Date: 2004/08/07 $
	$Change: 70 $
	$Revision: #6 $
*/

#ifndef MXMEM_H_
#define MXMEM_H_

//Malloc substitutes can go here
#include <stdlib.h> //for real malloc/free
extern void *mx_malloc(size_t size);
extern char *mx_strdup(const char *src);
extern void *mx_realloc(void *src, size_t size);
extern void mx_setNoMemHandler(void (*errf)(void));
extern void mx_memerr(void);

#define mx_free(p) free(p)

#endif //MXMEM_H_
