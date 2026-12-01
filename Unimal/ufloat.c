/** \file Unimal 2.0 numeric functions

   (C) 1999-2006 MacroExpressions.com 

   Version control:
	$Date: 2026/11/27 $
	$Change: 275 $
	$Revision: #11 $
*/

#include <stdio.h>
#include <float.h>
#include <math.h>
#ifdef _WIN32
#define finite(f) _finite(f)
#endif
#include <string.h> //for strcmp()
#include "mxmem.h"
#include "unimal.h"

#define PI 3.14159265358979323846

#define UMATH_NUM_PARAMS 4 //!< number of parameters in common math functions
typedef struct umath_t {
    double valscale;
    double argscale;
    int32_t intparam[UMATH_NUM_PARAMS];
} umath_t;

typedef struct cs_t {
    const char *str;
} cs_t;

/** \brief Unimal standard math argument converter
\return pointer to a string pointer
*/
static void *uStd1StrConv(const arg_t *arg, int32_t argcount)
{
    cs_t *str;
    if(argcount != 1) {
        uSetError(UERR_WRONG_NUMBER_ARGS, "");
        return NULL;
    }
    str = mx_malloc(sizeof(*str));
    str->str = uGetString(arg);
    return str;
}

static int32_t uStrlen(const void *str_)
{
	const cs_t *str = str_;
    if(str->str == NULL) {
        return 0;
    }
    return istrlen(str->str);
}

/** \brief Unimal standard math argument converter
\return pointer to four int32_t arguments with aux. precomputed data
*/
static void *uStdMathConv(const arg_t *arg, int32_t argcount)
{
    umath_t *params;
    int32_t i;
    if(argcount != UMATH_NUM_PARAMS) {
        uSetError(UERR_WRONG_NUMBER_ARGS, "math ");
        return NULL;
    }
    params = mx_malloc(sizeof(umath_t));
    for(i=0; i< UMATH_NUM_PARAMS; i++) {
        params->intparam[i] = uGetNumber(arg++);
    }
    if(params->intparam[1]==0 || params->intparam[3] == 0) {
		uSetError(UERR_MATH_ZERODIV, NULL);
        mx_free(params);
        return NULL;
    }
    params->argscale = ((double)params->intparam[2])/params->intparam[3];
    params->valscale = ((double)params->intparam[0])/params->intparam[1];

    return params;
}


#define RMIN ((double)INT32_MIN)
#define RMAX ((double)INT32_MAX)

static int32_t fixmath(const umath_t *params, double r)
{
	int e = 1; //pre-set error indicator
	int32_t ret;

	r *= params->valscale;

	/* Assumes ordinary IEEE floating-point behavior. */
	if (r != r) {                 /* NaN */
		ret = 0;
	}
	else if(r > RMAX) {
		ret = INT32_MAX;
	}  
	else if(r < RMIN) {
		ret = INT32_MIN;
	}
	else {
		//finally, normal case, make ties away from 0 as ChatGPT advises
		double whole;
		double fraction = modf(r, &whole);

		if (fraction >= 0.5)
			whole += 1.0;
		else if (fraction <= -0.5)
			whole -= 1.0;

		ret = (int32_t)whole;
		e = 0;

	}
	if(e) {
		/* Report numerical error. */
		char buf[20];
		sprintf(buf, "%ld", (long)ret);
		uSetError(UERR_MATH_OVFL, buf);
	}
	return ret;
}


static int32_t uSin(const void  *params_)
{
	const umath_t *params = params_;
	double r = params->argscale;

    if(r<-2. || r>2.) {
		uSetError(UERR_MATH_RANGE, NULL);
		return 0;
    }
    r = sin(PI*r);
    return fixmath(params, r);
}

static int32_t uCos(const void *params_)
{
	const umath_t *params = params_;
	double r = params->argscale;

    if(r<-2. || r>2.) {
		uSetError(UERR_MATH_RANGE, NULL);
		return 0;
    }
    r = cos(PI*r);
    return fixmath(params, r);
}

static int32_t uAsin(const void  *params_)
{
	const umath_t *params = params_;
	double r = params->argscale;

    if(r<-1. || r>1.) {
		uSetError(UERR_MATH_RANGE, NULL);
		return 0;
    }
    r = asin(r)/PI;
    return fixmath(params, r);
}

static int32_t uAcos(const void  *params_)
{
	const umath_t *params = params_;
	double r = params->argscale;

    if(r<-1. || r>1.) {
		uSetError(UERR_MATH_RANGE, NULL);
		return 0;
    }
    r = acos(r)/PI;
    return fixmath(params, r);
}

static int32_t uAtan(const void  *params_)
{
	const umath_t *params = params_;
	double r = params->argscale;

    r = atan(r)/PI;
    return fixmath(params, r);
}

static int32_t uExp(const void  *params_)
{
	const umath_t *params = params_;
	double r = params->argscale;

    r = exp(r);
    return fixmath(params, r);
}

static int32_t uLog(const void  *params_)
{
	const umath_t *params = params_;
	double r = params->argscale;

    if(r<=0.) {
		uSetError(UERR_MATH_RANGE, NULL);
		return 0;
    }
    r = log(r);
    return fixmath(params, r);
}

static int32_t uSqrt(const void  *params_)
{
	const umath_t *params = params_;
	double r = params->argscale;

    if(r<0.) {
		uSetError(UERR_MATH_RANGE, NULL);
		return 0;
    }
    r = sqrt(r);
    return fixmath(params, r);
}

typedef void *argconv_t(const arg_t *arg, int32_t argcount);
typedef int32_t func_t(const void *params);
typedef struct numfuncdef_t {
    const char *funcname; //!< Unimal name of the function
    argconv_t *argconv; //!< Convert from Unimal arglist to function-specific struct of arguments
    func_t *func; //!< Function computing the value
} numfuncdef_t;

static const numfuncdef_t numfuncdef[] = {
	{"Ustrlen", uStd1StrConv, uStrlen},
	{"Usin", uStdMathConv, uSin},
	{"Ucos", uStdMathConv, uCos},
	{"Uasin", uStdMathConv, uAsin},
	{"Uacos", uStdMathConv, uAcos},
	{"Uatan", uStdMathConv, uAtan},
	{"Uexp", uStdMathConv, uExp},
	{"Ulog", uStdMathConv, uLog},
	{"Usqrt", uStdMathConv, uSqrt},
};

int32_t uNumFunc(const char *mpfunc, const arg_t *arg, int32_t argcount)
{
    int32_t ret;
    int32_t i;
    void *params;
    for(i=0; i<NumElem(numfuncdef); i++) {
        if(0==strcmp(mpfunc, numfuncdef[i].funcname)) {
            //function found
            params = numfuncdef[i].argconv(arg, argcount);
            if(params == NULL) {
                return 0;
            }
            else {
                ret = numfuncdef[i].func(params);
                mx_free(params);
                return ret;
            }
        }
    }
    //if we got here, there was no matching function; use default processing
    uSetError(UERR_MATH_NOFUNC, mpfunc);
    return 0;
}

