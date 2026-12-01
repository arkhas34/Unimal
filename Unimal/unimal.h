/** \file main Unimal header

   (C) 2005-2006 MacroExpressions.com 

   Version control:
    $Date: 2026/11/29 $
	$Change: 278 $
	$Id: //depot/Unimal/unimal.h#57 $
*/

#ifndef UNIMAL_H_
#define UNIMAL_H_

//Don't tell me what is taken as inline
#ifdef _MSC_VER
#pragma warning( disable : 4201)
#pragma warning(disable: 4711) /*anonymous unions*/
#pragma warning(disable: 4001) /*single-line comment*/
#endif

#include <stdio.h>
#include "ustdint.h"

#define NELEM(array) (sizeof(array)/sizeof(array[0]))
/*************** Dimensions ***************/
//0. Options 

//1. Design-dependent dimensions
  #define  MAXFORMATLEN 6 //max length of format string (4+1 would suffice)
  #define UHASHSIZE (1<<16)	//open hash name table size; must be power of two!!

//2. Implementation-dependent dimensions
  #define MAXINCLUDEDEPTH (10+1) //include file nesting level (1 for original input)

//------------------ End dimensions -------------------------

/************* File position **************/



/*************** Handy macros **************/
#define NumElem(array) (sizeof(array)/sizeof(array[0]))
//-------------- End handy macros ----------------------



/*********** Data types and related masks ************/

//1. Open input file info (List-linkable)
typedef struct finfo_t { //open file info
	FILE * file;
	char * fname;
    uint32_t count; //!< # of macro definitions and non-embedded loops in the file; if 0 at wrap-up the file can be closed
} finfo_t;

typedef struct pos_t {
  	long fpos;          //!< position in the file where to return
	finfo_t *finfo;     //!< file where to return
	int32_t line;      //!< input file line re-sync
} pos_t; //!< return point sync info; needed for For and Macro

extern void CapturePos(pos_t *pos);
extern void RestorePos(const pos_t *pos);
extern int ComparePos(const pos_t *pos1, const pos_t *pos2);

//----2.1 ----- expand_t.type definitions
  #define __LOOP 1		//   loop type of block
  #define __IF 2		//   if/ifdef/else type of block
  #define __MACRODEF 3	//	 macro definition type of block
  #define __REPEAT 4    //!< repeat type loop
  
//----2.2 ----- expand_t.flags
#define MPFLAG_NOEXPAND 0x01	//indicator of block being skipped
#define MPFLAG_NOLOOPNEXT 0x02	//forces noexpand an macro cleanup


//4. Named element (List-linkable)
typedef struct name_st {
		char * string;
		const char * name;
        int value;
		unsigned attrib; //see masks in 4.1 below
		struct name_st *next; //!< links in the hash bucket
	    //extension for macro definition only
		pos_t pos;
        struct name_st *prev; //!< for Save/Restore
} name_t;

// ---- 4.1. ----- name_t.attrib Attribute bit definitions
#define UATTRIB_UVAR   0x0001
#define UATTRIB_UMACRO 0x0002
#define UATTRIB_USTRING 0x0004
  

  
//Macro argument types defintions
#define __MDATA 2
#define __MPSTRING 3 //pound-delimited string with escaped #'s
#define __UNAME 4 //name string


extern finfo_t * CurrentInFile;



  

  
/************************ Names and related stuff ********************/

//--------------- Open hash definition ----------------------
extern   name_t **uNameList;

#ifdef _MSC_VER
//#pragma warning( disable : 4201)
#endif //_MSC_VER
typedef struct {
	union {
		int data; //value or position
		char *pstring;
		char *uname;
	};
	short flags; //0-position, 1-value, (2-quoted literal-tbd)
} arg_t;
#ifdef _MSC_VER
//#pragma warning( default : 4201)
#endif //_MSC_VER

typedef struct {
    pos_t pos;
	unsigned min_OpCount; //!< for error checking (block completion in include files)
    char *path; //!<Added for relative path resolution in include files
} fstack_t;

extern void mpIncludeHandler( char *fname);
extern void uSourceHandler( char *fname);
extern void uMarkVpath(void);


//made static: extern name_t * uGetNamePointer(const char *name);

//extern unsigned MacroDepth;
int inmacro(void);
//extern  unsigned ArgCount;
extern   unsigned opcount; //nestedness level
//extern   mexpand_t MacroStack[MAX_MSTACK];              
//extern  arg_t GAL[MAX_MACRODEPTH*(MAX_MACROARGS+1)+1]; //Global macro argument list


#define lineno ((yytext[0]=='\n' && yyleng>0)?yylineno-1:yylineno)

//New implementation
void uSave(const char *name);
void uRestore(const char *name, unsigned attrib);
const name_t *uSet(const char *name, void *pvalue, unsigned attrib);
void *uGet(const char *name, unsigned attrib);
int uAssertGetNameValue(const char *name);
char *uAssertGetNameStr(const char *name);
void uUndefine(const char *name, unsigned attrib);
int uIsDefined(const char *name, unsigned attrib);
//const void *uAssertGet(const char *name, unsigned attrib);



//Action handlers and helpers
extern int32_t uNumFunc(const char *mpfunc, const arg_t *arg, int32_t argcount);
extern int32_t uGetNumber(const arg_t *arg);
extern const char * uGetString(const arg_t *arg);

extern int mpIsNoExpandSection(void);

extern void mpExportHandler(char *fname, const char *fmode);
extern void mpExportInit(void);
extern const char * uCurrentFileName(void);

/******* Syntax Handling ************/
void uFor(char *mpid, int32_t start, int32_t end);
void uIfdef(const char *name, unsigned attrib);
char *uInvalidIfdef(unsigned attrib);
int32_t uInvalidIf(const char *str);
void uIf(int32_t testval);
void uElse(void);
void uEnd(void);
void uRepeat(void);
void uWhile(int32_t arg);
void uExpand(const char *macro_name, int32_t argcount, int GoInNoExpandSection);
void uMacro(const char *macro_name);
void uEndm(void);
void uExport(int32_t append, char *fname);
void uExportPush(void);
void uExportPop(void);
void uInclude(char *fname);
int32_t uAddNumArg(int32_t arg);
int32_t uAddStrArg(char * arg);
int32_t uAddNameArg(char * name);
int32_t uAddArgs(int32_t start, int32_t end);

int32_t uExecFunc(const char *mpfunc, int32_t argcount);
char *uExecNullFunc(int32_t argcount);
int32_t uArithm_Add(int32_t a, int32_t b);
int32_t uArithm_Sub(int32_t a, int32_t b);
int32_t uArithm_Mul(int32_t a, int32_t b);
int32_t uArithm_Div(int32_t a, int32_t b);
int32_t uArithm_Remainder(int32_t a, int32_t b);
int32_t uLeftShift(int32_t a, int32_t b);
int32_t uRightShift(int32_t a, int32_t b);
#define UCLAMP(x, a, b) (((x)<(a))? (a) : (((x)>(b))? (b) : (x)))


char *uStrNullFunc(arg_t *arg, int32_t argcount);
char *uCat(char *dst, char *src);
char *hex2str(int32_t n);

//void uRenderTlif(const char *format, const char *mpid);
//char *uRenderName(const char *format, const char *namearg);

void uTlifName(const char *format, const char *mpid);
void uTlifNumber(const char *format, int32_t val);
void uTlifStr(const char *format, const char *str);
char *uSuffixName(const char *format, const char *namearg);
char *uSuffixNumber(const char *format, int32_t val);
char *uSuffixStr(const char *format, const char *str);

int uLexStringLiteral(void);
int uLexQStringLiteral(void);
int uLexDecimal(void);
int uLexHex(void);

int32_t uLexFormArg(void);
int32_t uLexFormVarArg(void);
void uLangEolErr(void);
void uTlifErr(void);
void mpEOL(void);
void uMarkStatement(void);

void uInit(void);

/******* File Management ************/
extern void uSetDependencyFile(const char *fname);
extern void uSetIncludePath(char *path, char type);
extern void uFixIncludePaths(void);
extern void uSetOutputPath(const char *dirname, char option);
extern void uEolExportPushHelper(void);
extern void uEolExportPopHelper(void);

extern void restore_cwd(void);

extern void uSetAutoLine(void);
extern void uRequestStartLine(int line_inc);
#define UINPUTLINE "uAutoLine" //!< name of predefined macro, string and numeric that maintain auto line info
#define UOUTPUTLINE "uAutoLineOut" //!< name of predefined string and numeric that maintain auto output line info

extern void uVerbose(const char *format, ...);


/******* Error Management ************/
extern void PrintErrCount(void);
extern void uErrPrint(void);
extern void uErrPrint_Tlif(void);


//---- Error codes (pretty much arbitrary, the greater, the worse ----------
typedef enum uerr_t {
    UERR_NO_ERROR = 0,		//no error
    UERR_OUTPOP,
    UERR_READ_INPUT,		
    UERR_FOPEN_OUT,		
    UERR_FOPEN_INCL,		
    UERR_WRITE_OUT,		
    UERR_UNIMAL_ERR, //unable to open "unimal.err"		
    UERR_DEPFILE, //unable to open the requested dependency file		
    UERR_CHDIR, //unable to change directory		

    UERR_USAGE,		
    UERR_SYNTAX_EOF,		
    UERR_SYNTAX_OP,		
    UERR_SYNTAX_MREDEF,		
    UERR_SYNTAX_NOARG,		
    UERR_SYNTAX_ELSE,		
    UERR_SYNTAX_END,
    UERR_SYNTAX_ENDW,
    UERR_SYNTAX_ENDM,		
    UERR_SYNTAX_BMACRO,		
    UERR_SYNTAX_UNDEFMACRO,		
    UERR_SYNTAX_UNDEFMP,
    UERR_TYPE_EXPECTED,
    UERR_SYNTAX_BADBLOCK,		
    UERR_LEX_UNKNOWN,		
    UERR_MATH_NOFUNC,		
    UERR_MATH_ZERODIV,		
    UERR_MATH_RANGE,		
    UERR_MATH_OVFL,		
    UERR_EXPR_ADDOVFL,		
    UERR_EXPR_SUBOVFL,		
    UERR_EXPR_MULOVFL,
	UERR_EXPR_DIVOVFL,
    UERR_EXPR_DIV0,		
    UERR_EXPR_REM0,		
    UERR_WRONG_ERROR,		

//----------------- new errors -------------------
    UERR_IFDEF_EXPRESSION, //non-variable is invalid in the context		
    UERR_IF_EXPRESSION, //string is invalid in the context		
    UERR_FORMAT_NUM, //format invalid for composite suffix type
    UERR_STRING_EXPRESSION_ROOT, //Invalid string expression root MP
    UERR_STRING_EXPRESSION_NOROOT, //No string expression root at all
    UERR_WRONG_NUMBER_ARGS, //Wrong number of arguments to a function
    UERR_NUMBER_TOO_LARGE, //numeric literal out of range
    UERR_STRING_NOT_CLOSED, //missing end " or # in the string
	UERR_MACRO_RECURSIVE, //recursive macro detected without []

	UERR_CMDOPTION, //error in command-line option
	UERR_CMDOPTIONF, //error in command-line option in include file
	UERR_STRING_TOO_LONG, //in intermidiate operations (mostly)
	UERR_CWD, //can't obtain CWD
} uerr_t;

extern uerr_t uWorstError;
extern void uSetError(uerr_t tag, const char * message);
extern void uAppendErrMsg(uerr_t tag, const char *newstr);
extern void uErrInit(void);
extern void uErrLogInit(const char *arg);

extern void uCheckInputError(void);

#define STRING_EXPRESSION_NOROOT_DEFAULT "" //!< default value of an invalid string expression

extern int uStartLine(void); //!< Automatic stuff that must happen at the beginning of a line

extern int32_t uulinenout;

extern char pathOption; //!< if non-0, full pathnames are shown in errors and lines

#define UBUILD ("$Change: 278 $"+sizeof("$Change:")) // "Build" text will reflect the Perforce change number
#define UVERSION "2.2" //Customer's view version id

#define MX_UNUSED(a) ((void)(a))
extern int32_t istrlen(const char *s);

#endif //UNIMAL_H_
