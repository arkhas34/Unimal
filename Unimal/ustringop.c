/** \file Unimal string operations

   (C) 2006 MacroExpressions.com 

   Version control:
	$Date: 2026/10/18 $
	$Change: 258 $
	$Revision: #15 $
*/

#include <stdio.h> 
#include <assert.h> 
#include <string.h> 
#include "ustdint.h"
//#include "mxstring.h"
#include "mxmem.h"
#include "unimal.h"

typedef struct strfuncdef_t {
    const char *funcname;
    char *(*func)(const arg_t *arg, int32_t argcount);
} strfuncdef_t;


/** \brief Validates and returns a numeric value from an arglist element
\param arg - pointer to an arglist element
\return a numeric value
*/
int32_t uGetNumber(const arg_t *arg)
{
    if(arg->flags == __MDATA) {
        return arg->data;
    }
    if(arg->flags == __UNAME) {
        return uAssertGetNameValue(arg->uname);
    }
    //remains __MPSTRING
    uSetError(UERR_TYPE_EXPECTED, "numeric");
    return 0; //default
}

/** \brief Validates and returns a string value from an arglist element
\param arg - pointer to an arglist element
\return a string value (non-custodial pointer)
*/
const char * uGetString(const arg_t *arg)
{
    if(arg->flags == __MPSTRING) {
        return arg->pstring;
    }
    if(arg->flags == __UNAME) {
        return uAssertGetNameStr(arg->uname);
    }
    //remains __MDATA
    uSetError(UERR_TYPE_EXPECTED, "string");
    return ""; //default
}

char *hex2str(int32_t n)
{
	uint8_t *ret = mx_malloc(2);
	ret[0] = (uint8_t)((uint32_t)n & 0xff);
	ret[1] = 0;
	return (char *)ret;
}

/** \brief Calculating a composite name or just a string concatenation

  Assumes input pointers are custodial and frees them
\param dst - first string, e.g. a base name
\param src - second string, e.g. name_suffix
\return a custodial pointer to the composite name
*/
char *uCat(char *dst, char *src)
{
	size_t srclen = strlen(src)+1, dstlen = strlen(dst);
	char *ret;
	if (srclen > (size_t)INT32_MAX ||
		dstlen > (size_t)INT32_MAX - srclen) {
		mx_memerr();
	}
	ret = mx_malloc(srclen+dstlen);
	memcpy(ret, dst, dstlen);
	memcpy(ret+dstlen, src, srclen);
	mx_free(dst);
	mx_free(src);
	return ret;
}

/** \brief extracts |len| bytes of a str as a substring;
If len<0, reverses the order of characters
\return custodial pointer to the string segment
*/
static char *stringseg(const char *str, int32_t len)
{
    char revert = 0;
    uint32_t i, slen, ulen;
    char *ret;

    if(len < 0) {
        revert = 1;
        ulen = 0U -(uint32_t)len; //at zero expense, avoid (albeit unrealistic) INT_MIN overflow
    }
    else {
        ulen = len;
    }
    slen = (uint32_t)istrlen(str);
    if(slen < ulen) {
        ulen = slen;
    }

    ret = mx_malloc(ulen+1);
    if(!revert) {
        for(i=0; i<ulen; i++) {
            ret[i] = str[i];
        }
    }
    else {
        for(i=0; i<ulen; i++) {
            ret[i] = str[ulen-i-1];
        }
    }
    ret[i]=0; //terminate
    return ret;
}


static char *uSubstr(const arg_t *arg, int32_t argcount)
{
    const char *p;
    int32_t len, start, end, seglen;
    
    if(argcount < 4) {
        uSetError(UERR_WRONG_NUMBER_ARGS, "uSubstr ");
        return NULL;
    }

    p = uGetString(&arg[1]);
    len = istrlen(p);
    start = uGetNumber(&arg[2]);
    end = uGetNumber(&arg[3]);

    if(start<0) {
        start = 0;
    }

    if(end<0) {
        end = 0;
    }

    seglen = end - start;
    if(seglen < 0) {
        start = end;
    }

    if(start > len) {
        start = len;
    }

    return stringseg(p+start, seglen);
}

int32_t istrlen(const char *s)
{
	size_t len = strlen(s);
	if(len > INT32_MAX) {
		uSetError(UERR_STRING_TOO_LONG, NULL);
	}
	return len;
}
/** \brief Splits the input string arg[1].
uSplit variable gets a numeric value: The number of the test string that matched.
If arg[1] is a name (ie, not a string literal), it also gets a numeric value: the position
beyond the match.
\return A custodial pointer to a substring before the first match
*/
static char *uSplit(const arg_t *arg, int32_t argcount)
{
    const char *p, *strend, *bestmatch, *teststr, *match;
    int32_t i, len, bestlen, besti;
    char *ret;
    
    if(argcount < 3) {
        uSetError(UERR_WRONG_NUMBER_ARGS, "uSplit ");
        return NULL;
    }

    p = uGetString(&arg[1]);
    bestlen = 0;
    strend = p + istrlen(p);

    bestmatch = strend;
    besti = -1;
    for(i=2; i< argcount; i++) {
        teststr = uGetString(&arg[i]);
        if(teststr == NULL) {
            return NULL;
        }
        match = strstr(p, teststr);
        if(match!=NULL) {
            len = istrlen(teststr);
            if(match < bestmatch || (match == bestmatch && len > bestlen)) {
                bestmatch = match;
                besti = i;
                bestlen = len;
            }
        }
    }

    //from 0 to bestmatch is before first match; bestlen after bestmatch is the match
    besti -= 2; //negative means no match

    len = bestmatch - p;
    ret = stringseg(p, len);
    if(arg[1].flags == __UNAME) {
        len += bestlen;
        (void)uSet(arg[1].uname, &len, UATTRIB_UVAR);
    }
    uSet(arg[0].uname, &besti, UATTRIB_UVAR);
    return ret;

}

static char *uJoin(const arg_t *arg, int32_t argcount)
{
    int32_t total, i, belen, len;
    char *ret, *dst;
    const char *p, *between;

    if(argcount < 2) {
        uSetError(UERR_WRONG_NUMBER_ARGS, "uJoin ");
        return NULL;
    }
    
    total = 1; //account for terminating 0
    for(i=1; i<argcount; i++) {
        p = uGetString(&arg[i]);
        if(p == NULL) {
            // Error is set in uGetString() or below
            return NULL;
        }
		len = istrlen(p);
		if(INT32_MAX - len < total) {
			//Accumulation would cause overflow
			mx_memerr();
		}
		else {
			total += len;
		}
    }
    between = uGet(arg[0].uname, UATTRIB_USTRING);
    if(between == NULL) {
        belen = 0;
    }
    else {
        belen = istrlen(between);
    }

    //We have argcount-1-1 stretches of belen bytes
	//Extra careful about overflow which in reality will never ever happen
	{
		int64_t foo = (int64_t)belen*(argcount-2);
		if(INT32_MAX - foo < total) {
			//Accumulation will cause overflow
			//NO total = INT32_MAX; //will auomaticaly cause error in mx_malloc
			mx_memerr();
		}
		else {
			total += (int32_t)foo;
		}
	}

    ret = mx_malloc(total);
    dst = ret;
    for(i=1; i<argcount; i++) {
        p = uGetString(&arg[i]);
        len = istrlen(p);
        memcpy(dst, p, len);
        dst += len;
        if(belen != 0 && i<argcount-1) {
            assert(between!=NULL);
            memcpy(dst, between, belen);
            dst += belen;
        }
    }
    *dst = 0; //terminate
    return ret;
}


static const strfuncdef_t strfuncdef[] = {
    {"uSubstr", uSubstr},
    {"uSplit", uSplit},
    {"uJoin", uJoin},
};


static char *nameExec(arg_t *arg, int32_t argcount)
{
    const char *name = arg[0].uname;
    int32_t i;
    if(argcount != 1) {
        for(i=0; i<NumElem(strfuncdef); i++) {
            if(0==strcmp(name, strfuncdef[i].funcname)) {
                return strfuncdef[i].func(arg, argcount);
            }
        }
        //if we got here, there was no matching function; use default processing
        uSetError(UERR_STRING_EXPRESSION_ROOT, arg->uname);
    }
    //Finally, bail out
    return mx_strdup(arg->uname);
}


/**
\brief This is an all-encompassing server of string operations
\param arg - array of arguments
\param argcount - number of arguments
\return The result of the string operation named in arg[0] or NULL if wrong argument
*/
char *uStrNullFunc(arg_t *arg, int32_t argcount)
{
    char *ret = NULL;
    assert(!mpIsNoExpandSection());
    assert(arg != NULL && argcount>0);
    if(arg[0].flags != __UNAME) {
        uSetError(UERR_STRING_EXPRESSION_NOROOT, NULL);
    }
    else {
        //Do the function implied by the name
        ret = nameExec(arg, argcount);
    }
    return ret;
}
