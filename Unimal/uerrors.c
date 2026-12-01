/** \file Unimal error reporting

   (C) 2005 MacroExpressions.com 

   Version control:
	$Date: 2026/11/29 $
	$Change: 278 $
	$Revision: #45 $
*/

#include <stdio.h>
#include "mxmem.h"
#include <string.h>
#include <assert.h>
#ifndef _WIN32
#   include <errno.h>
#endif //WIN32
#include "uscan.h"
#include "unimal.h"
#include "mxstring.h"


/**** A uniform error reporting *********/
//An app only says uSetError(int Uerrno)

typedef struct {
	uerr_t tag;
	char err_class;
	unsigned char flags;
	unsigned short err_num;
	const char *message;
	char * (*app_message)(void);
	void (*action)(int);
} error_t;

//flag defintions (can be OR'ed) where to output
#define UE_ERRFILE 0x01 //do not change!
#define UE_STDERR 0x02
#define UE_STDOUT 0x04
//Append strerror message
#define UE_STRERR 0x08
//Ignore NoExpand section when setting
#define UE_ALWAYS 0x80

static FILE * uerrfile;

static FILE * ErrOutTable[] = {
	NULL, //unimal.err; do not change!
	NULL, //stderr
	NULL, //stdout; cannot be the first!
};
#define ErrOutTableEnd (ErrOutTable+NumElem(ErrOutTable))


static const error_t UerrorDef[] = {
	{UERR_NO_ERROR, 'F', UE_STDOUT|UE_ALWAYS, 100, "Unknown", NULL, exit}, //Never should happen
	{UERR_OUTPOP, 'F', UE_STDOUT|UE_STDERR|UE_STRERR, 102, "No pushed output file to pop", NULL, NULL}, //Unlikely to happen
	{UERR_READ_INPUT, 'F', UE_STDOUT|UE_STDERR|UE_STRERR|UE_ALWAYS, 103, "Error reading input %s; aborting", NULL, exit}, //same user text
	{UERR_FOPEN_OUT, 'F', UE_STDOUT|UE_STDERR|UE_STRERR, 104, "Can't open output %s; aborting", NULL, exit}, //same user text
	{UERR_WRITE_OUT, 'F', UE_STDOUT|UE_STDERR|UE_STRERR, 105, "Error writing output %s; aborting", NULL, exit}, //error writing to the output file
	{UERR_FOPEN_INCL, 'F', UE_STDOUT|UE_STDERR|UE_STRERR, 106, "Can't access input %s; aborting", NULL, exit}, //same user text
	{UERR_UNIMAL_ERR, 'F', UE_STDOUT|UE_STDERR|UE_STRERR, 107, "Can't open unimal.err; aborting", NULL, exit}, 
	{UERR_DEPFILE, 'F', UE_STDOUT|UE_STDERR|UE_STRERR, 108, "Can't open dependency file %s; aborting", NULL, exit}, 
	{UERR_CHDIR, 'F', UE_STDOUT|UE_STDERR|UE_STRERR, 110, "Unable to change directory to %s", NULL, exit},
	{UERR_USAGE, 'F', UE_STDERR, 99, "Usage: %s [options] <source-file> [options] [> <target-file>]\n"
    "Options:\n"
    "-v verbose\n"
    "-I<directory> adds include file search directory relative to CWD\n"
    "-i<directory> adds include file search directory relative to input file\n"
    "-O<directory> specifies output directory relative to CWD\n"
    "-o<directory> specifies output directory relative to input file\n"
    "-p maintain full pathnames\n"
	"-d<file>, -D<file> specifies where include-files dependencies are recorded\n"
    "-S<name>=<string> pre-define a string value\n"
    "-N<name>=<number> pre-define a numeric value\n"
    "-f<file> read command-line parameters from <file>\n"
    , NULL, exit},
	
    //This one ABSOLUTELY MUST exit; otherwise we could access the For in a file already closed!
    {UERR_SYNTAX_EOF, 'S', UE_STDOUT|UE_STDERR|UE_ALWAYS, 2000, "Unbalanced (%s) Endfor/While/Endif/Endm at end of file; aborting", NULL, exit},

	{UERR_SYNTAX_OP, 'S', UE_STDOUT|UE_STDERR, 2001, "Bad syntax near %s", NULL, NULL},
	{UERR_SYNTAX_MREDEF, 'S', UE_STDOUT|UE_STDERR, 2002, "Macro %s redefinition; ignored", NULL, NULL},
	{UERR_SYNTAX_NOARG, 'S', UE_STDOUT|UE_STDERR, 2004, "Missing actual macro arg # %s; 0 assumed", NULL, NULL},
	{UERR_SYNTAX_ELSE, 'S', UE_STDOUT|UE_STDERR, 2005, "Unmatched Else; ignored", NULL, NULL},
	{UERR_SYNTAX_END, 'S', UE_STDOUT|UE_STDERR, 2006, "Unmatched Endfor/Endif; ignored", NULL, NULL},
	{UERR_SYNTAX_ENDM, 'S', UE_STDOUT|UE_STDERR, 2007, "Unmatched Endm; ignored", NULL, NULL},
	{UERR_SYNTAX_BMACRO, 'S', UE_STDOUT|UE_STDERR, 2008, "Nested macro definition; ignored", NULL, NULL},
	{UERR_SYNTAX_UNDEFMACRO, 'S', UE_STDOUT|UE_STDERR, 2009, "Undefined macro %s; ignored", NULL, NULL},
	{UERR_TYPE_EXPECTED, 'S', UE_STDOUT|UE_STDERR, 2010, "Expected %s value; default assumed", NULL, NULL},
	{UERR_SYNTAX_UNDEFMP, 'S', UE_STDOUT|UE_STDERR, 2011, "Undefined parameter %s; default assumed", NULL, NULL},
    {UERR_FORMAT_NUM, 'S', UE_STDOUT|UE_STDERR, 2012, "Rendering format %s incompatible with suffix type", NULL, NULL}, 
    {UERR_IFDEF_EXPRESSION, 'S', UE_STDOUT|UE_STDERR, 2013, "Named parameter expected in this context", NULL, NULL},
    {UERR_IF_EXPRESSION, 'S', UE_STDOUT|UE_STDERR, 2014, "Non-numeric unexpected; 0 used", NULL, NULL},
    {UERR_STRING_EXPRESSION_ROOT, 'S', UE_STDOUT|UE_STDERR, 2015, "String operation \"%s\" not defined; name used", NULL, NULL},
    {UERR_STRING_EXPRESSION_NOROOT, 'S', UE_STDOUT|UE_STDERR, 2016, "No such string operation: \"" STRING_EXPRESSION_NOROOT_DEFAULT "\" used", NULL, NULL},
    {UERR_WRONG_NUMBER_ARGS, 'S', UE_STDOUT|UE_STDERR, 2017, "Wrong number of arguments to the %s function; default result assumed", NULL, NULL},
    {UERR_NUMBER_TOO_LARGE, 'S', UE_STDOUT|UE_STDERR, 2018, "Literal number %s too large; replaced with maximum", NULL, NULL},
    {UERR_STRING_NOT_CLOSED, 'S', UE_STDOUT|UE_STDERR, 2019, "Literal string [%s] not closed", NULL, NULL},
    {UERR_STRING_TOO_LONG, 'S', UE_STDOUT|UE_STDERR, 2020, "String too long", NULL, exit},
	{UERR_SYNTAX_ENDW, 'S', UE_STDOUT|UE_STDERR, 2021, "Unmatched While; ignored", NULL, NULL},
	{UERR_MACRO_RECURSIVE, 'S', UE_STDOUT|UE_STDERR, 2022, "Recursive use of macro %s; ignored (use [])", NULL, NULL},

	{UERR_SYNTAX_BADBLOCK, 'F', UE_STDOUT|UE_STDERR, 2200, "Unknown block type", NULL, exit},

	{UERR_LEX_UNKNOWN, 'L', UE_STDOUT|UE_STDERR, 4000, "Unrecognized text \"%s\"; ignored", NULL, NULL},

	{UERR_EXPR_ADDOVFL, 'M', UE_STDOUT|UE_STDERR, 3500, "Addition overflow; result %s assumed", NULL, NULL},
	{UERR_EXPR_SUBOVFL, 'M', UE_STDOUT|UE_STDERR, 3501, "Subtraction overflow; result %s assumed", NULL, NULL},
	{UERR_EXPR_MULOVFL, 'M', UE_STDOUT|UE_STDERR, 3502, "Multiplication overflow; result %s assumed", NULL, NULL},
	{UERR_EXPR_DIV0, 'M', UE_STDOUT|UE_STDERR, 3503, "Divide by 0; result 0 assumed", NULL, NULL},
	{UERR_EXPR_REM0, 'M', UE_STDOUT|UE_STDERR, 3504, "Remainder divisor 0 or negative; result 0 assumed", NULL, NULL},
	{UERR_MATH_NOFUNC, 'M', UE_STDOUT|UE_STDERR, 3510, "Unknown function %s; result 0 assumed", NULL, NULL},
	{UERR_MATH_ZERODIV, 'M', UE_STDOUT|UE_STDERR, 3011, "Zero denominator; result 0 assumed", NULL, NULL},
	{UERR_MATH_RANGE, 'M', UE_STDOUT|UE_STDERR, 3512, "Math argument out of range; result 0 assumed", NULL, NULL},
	{UERR_MATH_OVFL, 'M', UE_STDOUT|UE_STDERR, 3513, "Math overflow; result %s assumed", NULL, NULL},
	{UERR_EXPR_DIVOVFL, 'M', UE_STDOUT|UE_STDERR, 3514, "Division overflow; result %s assumed", NULL, NULL},
	    
    {UERR_CMDOPTION, 'F', UE_STDOUT|UE_STDERR, 111, "Error processing command-line option %s", NULL, exit}, 
    {UERR_CWD, 'F', UE_STDOUT|UE_STDERR|UE_ALWAYS, 112, "Can't get current directory", NULL, exit}, 
    {UERR_CMDOPTIONF, 'F', UE_STDOUT|UE_STDERR|UE_ALWAYS, 113, "Error processing option in file %s", NULL, exit}, 
    {UERR_WRONG_ERROR, 'F', UE_STDOUT|UE_STDERR|UE_ALWAYS, 101, "Internal error setting error", NULL, exit}, //Never should happen; MUST BE THE LAST!

};

static unsigned uErrCount=0;
static unsigned LineErrCount = 0;
static unsigned LineErrorsSize = 0;
typedef struct LineErrors_t {
	unsigned Uerrno;
	char * Uerrstr;
} LineErrors_t;
static LineErrors_t *LineErrors;
#define LINE_ERRORS_INCREMENT 8

static unsigned char errfilemask=0;


void uErrInit(void)
{
    yyout = stdout; //in case we need it right away, before yyparse()
	ErrOutTable[1] = stderr;
	ErrOutTable[2] = stdout;

	//Sanity check
	assert(UerrorDef[sizeof(UerrorDef)/sizeof(UerrorDef[0]) - 1].tag == UERR_WRONG_ERROR);

	uerrfile = fopen("unimal.err", "wt");
	if(uerrfile == NULL) {
        uSetError(UERR_UNIMAL_ERR, NULL);
    }
    else {
		errfilemask = UE_ERRFILE;
		ErrOutTable[0]=uerrfile;
	}
}

void uErrLogInit(const char *arg)
{
    fprintf(uerrfile, "Processing %s ... \n", arg);
}


static int32_t errline; //!< a line where an error occurred

static unsigned uErrOutput(FILE *f, const char *format, const error_t *errptr, const char *errstr)
{
    char c;
    char state;
    unsigned lines;

	state = 0; //!< 0~normal, 1~got $
	lines = 1; //1 for terminating '\n'
	do {
		c = *format++;
		if(state == 0) {
			if(c == '$') {
				state = 1;
			}
			else {
				if(c != 0) {
					fputc(c, f);
				}
			}
		}
		else {
			switch(c) {
			case 'C': //error class
				fputc(errptr->err_class, f);
				break;
			case 'B': //line break;
				fputc('\n', f);
				lines++;
				break;
			case 'N': //error number
				fprintf(f, "%04u", errptr->err_num);
				break;
			case 'L': //error line
				fprintf(f, "%u", errline);
				break;
			case 'F': //error file
				fprintf(f, "%s", uCurrentFileName());
				break;
			case 'M': //descriptive message
				fprintf(f, errptr->message, errstr);
				if((errptr->flags & UE_STRERR) && (errno!=0)) {
					fprintf(f, " (%s)", strerror(errno));
				}
				if(errptr->app_message) {
					fprintf(f, " %s", errptr->app_message());
				}
				break;
			case '$':
				fputc('$', f);
				break;
			default: //including 0
				break; //So $abc outputs bc
			} //end switch
			state = 0;
		}
	} while (c != 0);
    fputc('\n', f);
    return lines;
}


/** \brief Error reporting function.
*/
void uErrPrint(void)
{
    unsigned lines = 0;
    const char *format;
	unsigned ex; //error record number
	const error_t * errptr;
    format = uGet("uErrorFormat", UATTRIB_USTRING);  //"$F($L) : error $C$N: $M"; //
    if(format == NULL) {
        format = "$BMP:$C$N:$F:$L $M"; //default
    }
	for(ex=0; ex<LineErrCount; ex++) {
		unsigned char mask;
		FILE ** errfile;
        FILE *e;
		mask =0x01;
		errptr = UerrorDef + LineErrors[ex].Uerrno;
		uErrCount++;
		for(errfile=ErrOutTable; errfile!=ErrOutTableEnd; errfile++, mask<<=1) {
            if( ((errptr->flags|errfilemask) & mask) == 0 || *errfile==NULL) {
                continue;
            }
            
            //we need a patch here since we no longer redirect stdout to write to a file:
            e = *errfile;
            if(e == stdout) {
                e = yyout;
                uulinenout+=lines; //Error report takes exactly 'lines' lines. stdout isn't first so lines is defined
            }
            if(e==NULL) {
                continue;
            }
            
            lines = uErrOutput(e, format, errptr, LineErrors[ex].Uerrstr);
        }
		mx_free(LineErrors[ex].Uerrstr);
		errno = 0;
	}
	LineErrCount = 0;
}


/** \brief A workaround ALex's inability to find ^\n:
Print an error for a target language line only if we past that line
(otherwise, print will be triggered incorrectly on the \n of the line
where an error occurred
*/
void uErrPrint_Tlif(void)
{
    if(errline != lineno) {
        uErrPrint();
    }
}

void uAppendErrMsg(uerr_t tag, const char *newstr)
{
	unsigned ex;
	if(mpIsNoExpandSection()) return;

	for(ex = 0; ex <LineErrCount; ex++) {
		if(UerrorDef[LineErrors[ex].Uerrno].tag == tag) {
			char *p;
			p = LineErrors[ex].Uerrstr;
			LineErrors[ex].Uerrstr = mx_strjoin(p, newstr, 0);
			mx_free(p);
			break;
		}
	}
}

uerr_t uWorstError=UERR_NO_ERROR;

void uSetError(uerr_t _Uerrno, const char *_Uerrstr)
{
	unsigned n;
	unsigned ex;
    

	for(n=0; n<NumElem(UerrorDef)-1; n++) {
		if(UerrorDef[n].tag == _Uerrno) break;
	} //if not found, caught by the last table entry!

	if((UerrorDef[n].flags & UE_ALWAYS) == 0 && mpIsNoExpandSection()) {
        return;
    }

	for(ex = 0; ex <LineErrCount; ex++) {
		if(UerrorDef[LineErrors[ex].Uerrno].tag == _Uerrno) {
			return; //only one per tag per line
		}
	}

    errline = lineno;
	
	//Check if we need to grow the array of errors
	if(LineErrCount == LineErrorsSize) {
		//need to grow
		LineErrorsSize += LINE_ERRORS_INCREMENT;
		LineErrors = mx_realloc(LineErrors, sizeof(*LineErrors) * LineErrorsSize);
	}

	LineErrors[LineErrCount].Uerrno = n;

	LineErrors[LineErrCount].Uerrstr = _Uerrstr?mx_strdup(_Uerrstr):NULL;

	if(UerrorDef[n].tag>uWorstError) {
		uWorstError = UerrorDef[n].tag;
	}

	LineErrCount++;

	if(UerrorDef[n].action) { //perform immediate action
		/* These are now called from atexit
        uErrPrint();
		PrintErrCount();
        */
		UerrorDef[n].action(UerrorDef[n].err_num);
	}
}

void PrintErrCount(void)
{
	if(uerrfile) {
		if(uErrCount) {
			fprintf(uerrfile, "\n%u error(s)\n", uErrCount);
		}
		else {
			fprintf(uerrfile, "\nNo errors\n");
		}
        fclose(uerrfile);
        uerrfile=NULL; //don't print twice (atexit)
	}
}
