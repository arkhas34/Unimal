/**
    Copyright (c) 2004 MacroExpressions. All rights reserved.

  \brief platform dependency abstraction layer
  \file mxplatform.c

    Version control:
	$Date: 2026/11/27 $
	$Change: 275 $
	$Revision: #9 $
*/

#ifdef _WIN32
#include <direct.h>
#else
/* Assume Linux */
#include <unistd.h>
#include <errno.h>
#define _getcwd getcwd
#define _chdir chdir
#endif
#include <string.h>
#include <assert.h>
#include <ctype.h>
#include "mxmem.h"
#include "platform.h"
#ifdef Unimal
#include "unimal.h"
#endif

/** \brief Changes the current working directory
    On Windows platforms, if a drive letter is supplied,
    the drive is changed, too
    \param[in] dirname - directory name
    \return 0 iff successful
*/
int mx_chdir(const char *dirname)
{
    size_t len;
    int ret;
#ifdef _WIN32
    int drive_changed = 0;
#endif
    assert(dirname!=NULL);
    len = strlen(dirname);
#ifdef _WIN32
    if(len >=2 && dirname[1]==':') {
        //change drive first
        ret = _chdrive((toupper(dirname[0])-'A')+1);
        if(ret != 0) {
            return ret; //error changing the drive
        }
        dirname +=2; //skip the drive part
        drive_changed = _getdrive();
    }
#endif //_WIN32
    ret = _chdir(dirname);
#ifdef _WIN32
    if(ret != 0 && drive_changed!=0) {
        //error occurred: restore the drive
        (void)_chdrive(drive_changed); //the best we can do TODO: exit!
    }
#endif
    return ret;
}

/** \brief Returns the current working directory
    It comes in a buffer newly allocated with malloc(),
    so it needs to be freed upon use.
    On Windows platforms, the drive letter is supplied
    automatically unless it is a UNC share.
    \return CWD iff successful
*/
char *mx_getcwd(void)
{
    char *cwd;
#ifdef _WIN32
    cwd =  _getcwd(NULL, 0);
    if(cwd == NULL) {
#ifdef Unimal
			uSetError(UERR_CWD, NULL);
#else
			mx_memerr();
#endif
   }
#else //try POSIX
#	define DIRSIZE 40
    char *p;
    size_t size=0;
    cwd = NULL;
    for(;;) {
        size += DIRSIZE;
        cwd = mx_realloc(cwd, size);
        p = getcwd(cwd, size);
		if(p != NULL) {
			break;
		}
		if(errno != ERANGE) {
			//Invalid CWD - removed somehow?
#ifdef Unimal
			uSetError(UERR_CWD, NULL);
#else
			mx_memerr();
#endif
		}
    }
#endif
    return cwd;
}

/** \brief Returns a pointer to the rightmost SLASH
    On Windows platforms, either / or \ count
    \param[in] fname - a file pathname (presumed non-NULL)
    \return NULL if no slash, else a pointer to the last slash
*/
const char *lastslashpos(const char *fname)
{
    const char *p, *pslash;
    assert(fname!=NULL);

    for(pslash = NULL, p=fname; *p!=0; p++) {
        if(isslash(*p)) {
            pslash = p;
        }
    }
    return pslash;
}

/** \brief Returns the type of filespec and the position of last SLASH
    On Windows platforms, a pathname with a drive letter is considered global
    \param[in] fname - a non-null filename
    \param[out] brk - receives the last slash's offset (preserved for local and malformed specs)
    \param dirflag - if non-0, a directory (== may end with a slash)
    \return spec type (see enum definition)
*/
static spec_t islocalspec_internal(const char *fname, int *brk, int dirflag)
{
    const char *pslash;
    int dummy;
    int *b;

    if(brk == NULL) {
        b = &dummy;
    }
    else {
        b = brk;
        *b = 0;
    }

    if(fname==NULL || fname[0] == 0) {
        return spec_malformed; //no filespec
    }

    pslash = lastslashpos(fname);

    if(pslash != NULL) {
        *b = (int)(pslash - fname); //God! the pathname better fit in an int!
    }

    //Windows-specific but won't hurt UNIX either
    if(fname[1]==':') {
        return spec_global; //If a drive is specified, we don't pre-pend directories or change the CWD
    }

    if(pslash == NULL) {
        return spec_local; //no slashes in fname
    }

    if(!dirflag && pslash[1] == 0) {
        return spec_malformed; //filespec ends with a slash
    }

    //remains global or relative...
    
    if(isslash(fname[0])) {
        return spec_global; //do not go further, whether root or UNC
    }

    return spec_relative;
}

/** \brief Returns the type of filespec and the position of last SLASH
    On Windows platforms, a pathname with a drive letter is considered global
    \param[in] fname - a non-null filename
    \param[out] brk - receives the last slash's offset (preserved for local and malformed specs)
    \return spec type (see enum definition)
*/
spec_t islocalspec(const char *fname, int *brk)
{
    return islocalspec_internal(fname, brk, 0);
}

/** \brief Returns the type of directory spec and the position of last SLASH 
    (may be in the end, unlike in a file spec)
    On Windows platforms, a pathname with a drive letter is considered global
    \param[in] fname - a non-null filename
    \param[out] brk - receives the last slash's offset (preserved for local and malformed specs)
    \return spec type (see enum definition)
*/
spec_t islocaldirspec(const char *fname, int *brk)
{
    return islocalspec_internal(fname, brk, 1);
}




//#define UNIT_TEST

#ifdef UNIT_TEST
#include <stdio.h>
int main()
{
    char buf[1000];
    char *dir, *dir1;
    FILE *f;
    dir = mx_getcwd();
    mx_chdir("//olddude/f");
    f = fopen("config.sys", "r");
    while(!feof(f)) {
        fgets(buf, sizeof(buf), f);
        printf(buf);
    }
    dir1 = mx_getcwd();
    puts(dir1);
    free(dir1);
    mx_chdir(dir);
    puts(dir);
    free(dir);
    return 0;
}
#endif
