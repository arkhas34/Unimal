/** \file Unimal syntax processing

   (C) 2005-2006 MacroExpressions.com 

   Version control:
	$Date: 2026/11/27 $
	$Change: 274 $
	$Revision: #48 $
*/

/*
NOTE: We no longer check for block completion in an include file:
It is now solely the business of that file's wrap-up
*/

//Syntax handlers
#include <assert.h>
#include <stdio.h> //FILE
#include <string.h> 
#include <stddef.h> 
#include "ustdint.h"
#include "platform.h"
#include "mxmem.h"
#include "unimal.h"
#include "uscan.h"
#include "u2y.h"

unsigned opcount=0; //nestedness level
//-------------------------------------------------------------------------
static char * sTemp;
//-------------------------------------------------------------------------
static void uLexEolInit(void); //forward
static void PopMacroStack(void); //forward


//-------------------------------------------------------------------------
/* processing functions may need a post-processing at EOL. They post
    a corresponding post-processing function here
*/
typedef void eolproc_t(void);
static eolproc_t *eolproc;
static void uSetEolFunc(eolproc_t *f)
{
    eolproc = f;
}

static void uRunEolFunc(void)
{
    if(eolproc != NULL) {
        eolproc();
    }
    eolproc = NULL;
}
//-------------------------------------------------------------------------



// ---------------- growth parameter definitions ---------------
//Local argument list

//How Local Argument List is growing
#   ifdef NDEBUG
#       define LAL_GROWTH 10
#   else
#       define LAL_GROWTH 2
#   endif

//How operator stack and macro stack are growing
#   ifdef NDEBUG
#       define MAX_OPSTACK 30 // loop+if nesting level
#       define MAX_MSTACK 30 // macro nesting level
#   else
#       define MAX_OPSTACK 2 // loop+if nesting level
#       define MAX_MSTACK 2 // macro nesting level
#   endif
// ---------------- end growth parameter definitions ---------------

struct LAL_t {
    int32_t argcount;
    int32_t argsize; //growth element
    arg_t arg[LAL_GROWTH];
};
typedef struct LAL_t LAL_t;
static LAL_t *currLAL; //!< will start from NULL; goes NULL at EOL: assigned to macro or removed from expression 

// ---------------- point-of-return helper things -----------------
void CapturePos(pos_t *pos)
{
    pos->finfo = CurrentInFile;
    /* The first source file has no caller. */
    pos->fpos = CurrentInFile ? uScanPosition() : 0;
    pos->line = lineno+1;
}

void RestorePos(const pos_t *pos)
{
	//We are about to -- perhaps -- switch the input stream: time to check for errors
    uCheckInputError();
	CurrentInFile = pos->finfo;
    if (fseek(CurrentInFile->file, pos->fpos, SEEK_SET))
        uSetError(UERR_READ_INPUT, uCurrentFileName());
    uScanStart(CurrentInFile->file, pos->line);

    //uStartLine();
}

int ComparePos(const pos_t *pos1, const pos_t *pos2)
{
	return pos1->fpos == pos2->fpos && 0 == strcmp(pos1->finfo->fname, pos2->finfo->fname);
}
// ---------------- end point-of-return helper things -----------------


unsigned  CurrMacroIndex; //!< visible macro depth level (good only to say if we are in a macro expansion)
static unsigned MacroDepth = 0; //!< index to (1 beyond) the actual macro stack = 1+index to the current macro if positive
static unsigned  CurrMacroLimit; //!< a lower limit on MacroDepth imposed by a dangling For operator


//--------------- Unimal 2.0 stacks -----------------
// Operator stack element. Controls For/If/Ifdef/Macro blocks
typedef struct expand_t {
  	pos_t pos; //!< return point
  	char *pcount;	//!< Pointer to the name of the loop counter
	//----^^----------These three above make sense for For only
  	int limit;	//End control value
  	char type;		// op type (pre-defined values see #2.1 below)
  	char flags;	// op block associate flags (#2.2 below) 
	unsigned MacroIndex;
  	unsigned PrevMacroLimit; //index to macro stack at time of op
} expand_t;

// Macro-expansion stack element. Controls Expand operator
typedef struct {
  	pos_t pos; //!< return point
	pos_t locref; //!< points to macro definition
    LAL_t *arglist;
  	uint32_t PrevMacroIndex;
} mexpand_t;

static size_t opStackSize = 0;
static expand_t *opStack = NULL;
static void opStack_Grow(void)
{
    opStackSize += MAX_OPSTACK;
    opStack = mx_realloc(opStack, opStackSize * sizeof(*opStack));
}

static void opStack_Test(void)
{
    if(opcount >= opStackSize-1) {
        opStack_Grow();
    }
}

static mexpand_t *MacroStack;
static size_t MacroStackSize = 0;
static void MacroStack_Grow(void)
{
    MacroStackSize += MAX_MSTACK;
    MacroStack = mx_realloc(MacroStack, MacroStackSize * sizeof(*MacroStack));
}

static void MacroStack_Test(void)
{
    if(MacroDepth >= MacroStackSize-1) {
        MacroStack_Grow();
    }
}
//--------------- end Unimal 2.0 stacks -----------------






void uInit(void)
{
    uSetEolFunc(NULL);
    //create processing stacks
    //JOB 4: memleak:kill'em both at the end
    opStack_Grow();
    MacroStack_Grow();
    //initialize 0-th elements of processing stacks 
}


//-----------------------------------------------------------------
void uIfdef(const char *name, unsigned attrib)
{
	int32_t testval = uIsDefined(name, attrib);
    uIf(testval);
}

/** 
Must return a custodial pointer (e.g. NULL)
\return NULL
*/
char *uInvalidIfdef(unsigned attrib)
{
    MX_UNUSED(attrib);
    uSetError(UERR_IFDEF_EXPRESSION, NULL);
    return NULL;
}

int32_t uInvalidIf(const char *str)
{
    MX_UNUSED(str);
    uSetError(UERR_IF_EXPRESSION, NULL);
    return 0;
}


// ------------------ yacc helpers ------------------------
//strings.c: void uUndefine(const char *name, unsigned attrib)
//strings.c: const name_t *uSet(const char *name, const void *pvalue, unsigned attrib)

static void uEolForHelper(void)
{
	//Set where to return
    CapturePos(&opStack[opcount].pos);
	opcount++; //increment nestedness level
}

void uFor(char *mpid, int32_t start, int32_t end)
{
	const name_t *p;
	opStack_Test();

    opStack[opcount].type = __LOOP;  //Set operation type
	opStack[opcount].limit = end;  //Set loop limit
    uSetEolFunc(uEolForHelper);
	p = uSet(mpid, &start, UATTRIB_UVAR);
	//Now NOEXPAND flag is checked in uSet
	if(p != NULL) {
		opStack[opcount].pcount = mpid; //takes custody of mpid; to be freed in uEnd
        if(end<start) {
            opStack[opcount].flags = MPFLAG_NOEXPAND|MPFLAG_NOLOOPNEXT;
        }
        else {
            opStack[opcount].flags = 0;
#if 0 //the For block must be closed within the same file; so we don't need to keep it open!
            if(CurrentInFile != NULL && MacroDepth == 0) {
                CurrentInFile->count++;
            }
#endif
        }
	}
	else {
		mx_free(mpid);
		opStack[opcount].flags = MPFLAG_NOEXPAND;
	}
	if( opStack[opcount].flags != MPFLAG_NOEXPAND )  
	{
		opStack[opcount].PrevMacroLimit=CurrMacroLimit;
		opStack[opcount].MacroIndex=CurrMacroIndex;
		CurrMacroLimit = MacroDepth;
	}
}

void uIf(int32_t testval)
{
    opStack_Test();

    opStack[opcount].type = __IF;
    opStack[opcount].limit = (testval != 0); //flag of true condtion
    CapturePos(&opStack[opcount].pos); //Set where to return (for error reporting only!) 
    //Now, NOEXPAND flag
    if( mpIsNoExpandSection() || !opStack[opcount].limit)  {
      opStack[opcount].flags = MPFLAG_NOEXPAND; // for nested ops
    }
    else {
      opStack[opcount].flags = 0;
    }
    opcount++;
}

void uElse(void)
{
    if(opcount>0 && opStack[opcount-1].type == __IF) { 
        opcount--;
        opStack[opcount].limit = !opStack[opcount].limit; //toggle the flag of false condtion
        //Now, NOEXPAND flag - verbatim MPIF case
        if( mpIsNoExpandSection() || !opStack[opcount].limit)  {
            opStack[opcount].flags = MPFLAG_NOEXPAND; // for nested ops
        }
        else {
            opStack[opcount].flags = 0;
        }
        opcount++; //restore opcount
    }
    else {
	    uSetError(UERR_SYNTAX_ELSE, NULL);
    }
}


//-------------------- End {m,for,if} and its EOL helper ----------------------

//EOL helper for Endfor
static void uEolEndforHelper(void)
{
	//here, opcount is already decremented by 1
	RestorePos(&opStack[opcount].pos);
	opcount++; //restore opcount
}

void uEnd(void)
{
	if(opcount>0) {
		opcount--;
        if(opStack[opcount].type == __LOOP) {
            if(opStack[opcount].flags & (MPFLAG_NOLOOPNEXT)) {
                CurrMacroLimit = opStack[opcount].PrevMacroLimit; 
				mx_free(opStack[opcount].pcount);
                //fall down the End operator
            }
            else if(!mpIsNoExpandSection()) { //we are not in PREVIOUS! NOEXPAND section
				int32_t count;
				count = uAssertGetNameValue(opStack[opcount].pcount);
                //we make a dummy (NOEXPAND) jump back iff to a dangling For stmt.
                /* we can capture or switch the position only at EOL sync */
                uSetEolFunc(uEolEndforHelper);
				CurrMacroIndex = opStack[opcount].MacroIndex; //force the original visible macro stack depth
				while(MacroDepth>CurrMacroLimit) {
					PopMacroStack();
				}
				if(count >= opStack[opcount].limit) { //loop is over
					opStack[opcount].flags |= (MPFLAG_NOEXPAND|MPFLAG_NOLOOPNEXT);
				}
				else {
					count++; //increment the loop counter
					uSet(opStack[opcount].pcount, &count, UATTRIB_UVAR);
				}
			}
        } 
	    else if(opStack[opcount].type == __IF) {
	        //all done
	    }
	    else if(opStack[opcount].type == __MACRODEF) {
            //all done
	    }
	    else if(opStack[opcount].type == __REPEAT) {
	        uSetError(UERR_SYNTAX_END, NULL);
	    }
	    else {
	        uSetError(UERR_SYNTAX_BADBLOCK, NULL);
	    }
	}
	else {
	    uSetError(UERR_SYNTAX_END, NULL);
	}
}

// ----------- Expand handler and its EOL helper -------------
static const name_t * mTemp;
static void uEolExpandHelper(void)
{
	//Set where to return
    CapturePos(&MacroStack[MacroDepth].pos);
	//Switch position
    RestorePos(&mTemp->pos);
	//Self-idendify the call
	MacroStack[MacroDepth].locref = mTemp->pos;
    mTemp = NULL;

	MacroStack[MacroDepth].PrevMacroIndex=CurrMacroIndex;
	MacroDepth++; //increment nestedness level
	CurrMacroIndex=MacroDepth;

}

/** \brief #MP Expand handler
*/
void uExpand(const char *macro_name, int32_t argcount, int GoIn)
{
	const name_t * mTemp_;
	/* NOTE. In a NOEXPAND section, we normally don't need to expand a macro, because
	   it would produce an empty expansion anyway.
	   However, there is an exception: If it hides an End/Endif to a dangling For or
	   If/Ifdef/Else.
	   Since we don't know it an advance, we must expand the macro, unless we devise
	   a way to know if dangling End is suspected there. This is a hefty price we pay
	   in performance for allowing dangling For/If
	*/
	//Check if the macro is recursed:
	mTemp_ = uGet(macro_name, UATTRIB_UMACRO);
    if(mTemp_==NULL) {
		uSetError(UERR_SYNTAX_UNDEFMACRO, macro_name);
		return;
	}

	if(GoIn) {	//This version refuses to go into recursion of a call()
		unsigned index;
		for(index = CurrMacroIndex; index != 0U; index = MacroStack[index-1].PrevMacroIndex) {
			if(ComparePos(&mTemp_->pos, &MacroStack[index-1].locref)) {
				//uSetError has no effect since in noexpand if we are there
				uSetError(UERR_MACRO_RECURSIVE, macro_name);
				return;
			}
		}
	}

	if(GoIn || !mpIsNoExpandSection()) {
		mTemp = mTemp_;
		MacroStack[MacroDepth].arglist = currLAL;
        MacroStack_Test();
        if(argcount==0) {
            assert(currLAL == NULL);
        }
        else {
            assert(currLAL != NULL && currLAL->argcount == argcount);
            currLAL = NULL;
        }
        uSetEolFunc(uEolExpandHelper);
	}
}


// --------- macro definition ----------
//EOL helper
static const char *macroAdd;
static void uEolMacrodefHelper(void)
{
    const name_t *ret;
    /* The order of operations here is essential because of
    the pickiness of uSet() which may need revisiting.
    */
    //uEolForHelper(); //common code
    CapturePos(&opStack[opcount].pos);

    opStack[opcount].flags = 0; //define temporarily for uSet()
    opStack[opcount].type = __MACRODEF;
    ret = uSet(macroAdd, &opStack[opcount].pos, UATTRIB_UMACRO); //don't care of return value
    opStack[opcount].flags = 0; //MPFLAG_NOEXPAND not needed to swallow the macro defintion: done by lex
    if(ret != NULL && CurrentInFile != NULL) { //something was added indeed
        CurrentInFile->count++;
    }
    opcount++;
}

void uMacro(const char *macro_name)
{
    if(macro_name!=NULL) { //FUTURE: redundant?
        macroAdd = macro_name;
        uSetEolFunc(uEolMacrodefHelper);
    }
}

//------------------ line statistics ----------------------

static char inAutoExpand = 0; //!< a flag whether we are in stats expansion
static char endAutoExpand = 0; //!< a flag whether we just finished stats expansion
static pos_t posAutoExpand;
static uint32_t mdepthAutoExpand;

static char sl = 0; //target language line

void uRequestStartLine(int line_inc)
{
    if(endAutoExpand) {
        endAutoExpand = 0;
        inAutoExpand = 0;
    }
    else 
    {
        if(!inAutoExpand) {
            if(!mpIsNoExpandSection()) {
                sl = 1;
                uSetAutoLine();
                CapturePos(&posAutoExpand);
                posAutoExpand.line += line_inc;
            }
        }
    }
}

/** \brief 
\return 0 iff NO auto expansion started
*/
int uStartLine(void)
{
    int ret = 0;  
    uErrPrint(); //We just made it through the newline
    if(!inAutoExpand) {
        assert(mTemp == NULL);

        if(sl==0 || (mTemp=uGet(UINPUTLINE, UATTRIB_UMACRO)) == NULL) {
        }
        else if(mpIsNoExpandSection()) {
            mTemp = NULL;
        } 
        else {

            inAutoExpand++;

            
            RestorePos(&posAutoExpand);

            mdepthAutoExpand = CurrMacroIndex;
            //Do manual expansion of the macro
			MacroStack[MacroDepth].arglist = NULL; //invoke without arguments
            MacroStack_Test();
            uEolExpandHelper();
            ret = 1;
        }
    }
    sl = 0;
    return ret;
}

void uSetAutoLine()
{
    if(!inAutoExpand) {
        (void)uSet(UINPUTLINE, &yylineno, UATTRIB_UVAR);
        (void)uSet(UINPUTLINE, mx_strdup(CurrentInFile->fname), UATTRIB_USTRING);
    }
    (void)uSet(UOUTPUTLINE, &uulinenout, UATTRIB_UVAR);
}



//----------- Endm & its EOL helpers ----------------
static void uEndmEolHelper(void)
{
    RestorePos(&MacroStack[CurrMacroIndex-1].pos);
	if (MacroDepth > CurrMacroLimit && CurrMacroIndex == MacroDepth) { //FUTURE: Is it redundant?
	    PopMacroStack();
	}
	CurrMacroIndex = MacroStack[CurrMacroIndex-1].PrevMacroIndex; 

    //AutoExpand helper
    if(inAutoExpand) {
        //See if we finished the auto expansion
        pos_t pos;
        CapturePos(&pos);
        if(pos.fpos == posAutoExpand.fpos && pos.finfo->file == posAutoExpand.finfo->file 
            && mdepthAutoExpand == CurrMacroIndex) {
            //OK, finished
            endAutoExpand = 1;
            /* we may have messed up the line info during the roundtrip
               so we need to restore it
            */
            yylineno = posAutoExpand.line;
        }
        sl = 0;
    }
}

void uEndm(void)
{
    //The behavior is different between scanning the macro definition and doing expansion
    if(opcount>0 && opStack[opcount-1].type==__MACRODEF) {
     	opcount--; //that's all; continue on
    }
    else if(CurrMacroIndex==0) {
        uSetError(UERR_SYNTAX_ENDM, NULL);
	}
    else { //Here we end the macro expansion
     	//set return to the line just after the macro call
   		uSetEolFunc(uEndmEolHelper);
    }
}

//----------- Export & its EOL helpers; Xfer sTemp custody ----------------
static void uAppendEolHelper(void)
{
	mpExportHandler(sTemp, "a+t"); //can be called only at sync
}
static void uOverwriteEolHelper(void)
{
	mpExportHandler(sTemp, "wt"); //can be called only at sync
}

//Xfers custody of fname to sTemp
void uExport(int32_t append, char *fname)
{
    assert(!mpIsNoExpandSection());
    uSetEolFunc((append)?uAppendEolHelper:uOverwriteEolHelper);
    sTemp = fname; 
}

/** \brief Push current output file info 
    Presumably to restore later
*/
void uExportPush(void)
{
    assert(!mpIsNoExpandSection());
    uSetEolFunc(uEolExportPushHelper);
}

/** \brief Restore pushed output file info
*/
void uExportPop(void)
{
    assert(!mpIsNoExpandSection());
    uSetEolFunc(uEolExportPopHelper);
}

// ---------- Include and its EOL helper ------------
static void uIncludeEolHelper(void)
{
	mpIncludeHandler(sTemp);
}

/**
Xfers custody of fname to sTemp
*/
void uInclude(char *fname)
{
    if( !mpIsNoExpandSection()) {
     	sTemp = fname; //TODO: This is a leak since no-one 
        uSetEolFunc(uIncludeEolHelper);
    }
}

// --------------- arguments ------------------
static void LAL_grow(void)
{
    uint32_t growthsize;
    LAL_t *lal = currLAL;

    if(lal == NULL) {
        growthsize = LAL_GROWTH;
    }
    else if(lal->argcount >= lal->argsize-1) {
        growthsize = (uint32_t)lal->argsize + (uint32_t)LAL_GROWTH;
    }
    else {
        growthsize = 0;
    }

    if(growthsize != 0) {
		//Check that we have enough room for the new size argument for realloc, i.e. that
		// (growthsize+1)*sizeof(arg_t) + offsetof(LAL_t, arg) <= INT_MAX; if so, growthsize automatically fits, too
		size_t limit =
			((size_t)INT_MAX - offsetof(LAL_t, arg))
			/ sizeof(arg_t) - 1U;

		if (growthsize > limit) {
			//Out of memory
			mx_memerr();
		}
        lal = mx_realloc(lal, offsetof(LAL_t, arg) + growthsize * sizeof(arg_t));
        lal->argsize = (int32_t)growthsize;
        if(currLAL == NULL) {
            lal->argcount = 0;
        }
        currLAL = lal;
    }
}

static void LAL_kill(LAL_t **pArglist, int32_t narg)
{
    LAL_t *arglist = *pArglist;
    if(arglist != NULL) {
    	int32_t i;
        if(narg >= 0) {
            narg = arglist->argcount - narg;
            assert(narg>=0);
        }
        else {
            narg = 0; //force kill all
        }

        for(i=narg; i<arglist->argcount; i++) {
            if(arglist->arg[i].flags == __MPSTRING) {
                mx_free(arglist->arg[i].pstring);
            }
			//name is custodial and no longer anchored in the name table!
            if(arglist->arg[i].flags == __UNAME) {
                mx_free(arglist->arg[i].uname);
            }
        }
        if(narg==0) {
            mx_free(arglist);
            *pArglist = NULL; //needed to ensure a LAL can be killed twice
        }
        else {
            //Presumably, nested arg list
            arglist->argcount = narg;
        }
    }
}

int32_t uAddNumArg(int32_t arg)
{
    LAL_grow();
    currLAL->arg[currLAL->argcount].data = arg;
    currLAL->arg[currLAL->argcount].flags = __MDATA;
    currLAL->argcount++;
    return 1;
}

int32_t uAddStrArg(char * arg)
{
    LAL_grow();
    currLAL->arg[currLAL->argcount].pstring = arg;
    currLAL->arg[currLAL->argcount].flags = __MPSTRING;
    currLAL->argcount++;
    return 1;
}

int32_t uAddNameArg(char * name)
{
    LAL_grow();
    currLAL->arg[currLAL->argcount].uname = name;
    currLAL->arg[currLAL->argcount].flags = __UNAME;
    currLAL->argcount++;
    return 1;
}

int32_t uAddArgs(int32_t start, int32_t end)
{
    const LAL_t *lal;
    const arg_t *arg;
    int32_t ret;

    if(MacroDepth == 0) {
        return 0;
    }
    
    lal = MacroStack[MacroDepth-1].arglist;

    if(lal == NULL) {
        return 0;
    }

    if(start < 1) {
        start = 1;
    }

    if(end > lal->argcount) {
        end = lal->argcount;
    }

    if(start > end) {
        return 0;
    }

    arg = lal->arg + start - 1;
    end -= start;
    ret = 0;
    do {
        switch(arg->flags) {
        case __MDATA:
            ret += uAddNumArg(arg->data);
            break;
        case __MPSTRING:
            ret += uAddStrArg(mx_strdup(arg->pstring));
            break;
        case __UNAME:
            ret += uAddNameArg(mx_strdup(arg->uname));
            break;
        default:
            break; //should not happen
        }
        ++arg;
    } while (--end >= 0);

    return ret;
}

//--------------- strings ---------------------
int32_t uExecFunc(const char *mpfunc, int32_t argcount)
{
    int32_t ret = 0;

    if(argcount ==0) {
		uSetError(UERR_WRONG_NUMBER_ARGS, mpfunc);
	}
	else {
		ret = uNumFunc(mpfunc, currLAL->arg + currLAL->argcount - argcount, argcount);
	    LAL_kill(&currLAL, argcount);
    }
	
	return ret;
}

/**
\brief A wrapper for uStrNullFunc ensuring proper conditions, arguments and return string.
Removes the arguments after processing
\param argcount - number of arguments
\return in noexpand or without arguments or on error in uStrNullFunc, STRING_EXPRESSION_NOROOT_DEFAULT,
otherwise the string returned by uStrNullFunc.
*/
char *uExecNullFunc(int32_t argcount)
{
    char *ret = NULL;
    if(mpIsNoExpandSection()) { //ensure there are no side-effects when not expanding!
        //then ret = NULL;
    }
    else {
        if(argcount == 0) {
            //then currLAL can be NULL; return empty string by convention
            uSetError(UERR_STRING_EXPRESSION_NOROOT, NULL);
            //and keep ret = NULL;
        }
        else {
            ret = uStrNullFunc(currLAL->arg + currLAL->argcount - argcount, argcount);
        }
    }
    LAL_kill(&currLAL, argcount);
    //Fix a NULL return to be an empty string
    if(ret == NULL) {
        ret = mx_strdup(STRING_EXPRESSION_NOROOT_DEFAULT);
    }
    return ret;
}

//--------------- arithmetic -------------------

#define URANGECLAMP(x) UCLAMP((x), INT32_MIN, INT32_MAX)


int32_t uArithm_Add(int32_t a, int32_t b)
{
	int64_t ret = (int64_t)a+(int64_t)b;
	int64_t cret = URANGECLAMP(ret);
	if(cret != ret) {
	 	//overflow in expandable section
	 	char buf[20];
	 	sprintf(buf, "%ld", (long)cret);
		uSetError(UERR_EXPR_ADDOVFL, buf);
	}
    return (int32_t)cret;
}

int32_t uArithm_Sub(int32_t a, int32_t b)
{
	int64_t ret = (int64_t)a-(int64_t)b;
	int64_t cret = URANGECLAMP(ret);
	if(cret != ret) {
	 	//overflow 
	 	char buf[20];
	 	sprintf(buf, "%ld", (long)cret);
		uSetError(UERR_EXPR_SUBOVFL, buf);
	}
    return (int32_t)cret;
}

int32_t uArithm_Mul(int32_t a, int32_t b)
{
	int64_t ret = (int64_t)a*(int64_t)b;
	int64_t cret = URANGECLAMP(ret);
	if(cret != ret) {
	 	//overflow 
	 	char buf[20];
        sprintf(buf, "%ld", (long)cret);
		uSetError(UERR_EXPR_MULOVFL, buf);
	}
    return (int32_t)cret;
}

int32_t uArithm_Div(int32_t a, int32_t b)
{
	int32_t ret;
    if(b == 0) {
        ret = 0;
        //zerodivide 
        uSetError(UERR_EXPR_DIV0, NULL);
	}
	else if(a==INT32_MIN && b==-1) {
		//a really fringe overflow case
	 	char buf[20];
		ret = INT32_MAX;
        sprintf(buf, "%ld", (long)ret);
		uSetError(UERR_EXPR_DIVOVFL, buf);
	}
    else {
        ret = a/b; 
    }
    
    return ret;
}

int32_t uArithm_Remainder(int32_t a, int32_t b)
{
    int32_t ret;
    if(b <= 0) {
        ret = 0;
        //zero or negative remainder divide in expandable section
        uSetError(UERR_EXPR_REM0, NULL);
    }
    else { 
        ret = a%b; 
        if(ret < 0) {//make remainder always non-negative
            ret += b;
        }
    }
    
    return ret;
}

int32_t uRightShift(int32_t a, int32_t b)
{
    if(b>=32 || b<=-32) {
        return 0;
    }
	if(b<0) {
        return uLeftShift(a, -b);
    }
    {
        uint32_t aa = (uint32_t)a;
        aa >>= b;
        return (int32_t)aa;
    }
}

int32_t uLeftShift(int32_t a, int32_t b)
{
    if(b>=32 || b<=-32) {
        return 0;
    }
    if(b<0) {
        return uRightShift(a, -b);
    }
    {
        uint32_t aa = (uint32_t)a;
        aa <<= b;
        return (int32_t)aa;
    }
}

// ---------------- Target language interface rendering --------------------

//presumes format is valid
//file errors are checked in the end
/** \brief Renders a name by a format or <nothing> if format is wrong
\param format - format string (non-custodial pointer)
\param val - a value to render
*/
void uTlifName(const char *format, const char *mpid)
{
    const char *p = NULL;
    if(format[1]=='n') {
        p = mpid;
    }
    else if(format[1]=='s') {
        p = uAssertGetNameStr(mpid);
    }

    if(p==NULL) {
        //numeric format
        fprintf(yyout, format, uAssertGetNameValue(mpid));
    }
    else {
        fprintf(yyout, "%s", p);
    }
}

static const char errformat[] = "******"; //!< a stub for erroneous format


/** \brief Renders a number by a numeric format or errformat if format is wrong
\param format - format string (non-custodial pointer)
\param val - a value to render
*/
void uTlifNumber(const char *format, int32_t val)
{
    if(format[1]=='n' || format[1]=='s') {
        uSetError(UERR_FORMAT_NUM, format);
        fprintf(yyout, errformat);
    }
    else {
        //numeric format; correctness is guaranteed by lex
        fprintf(yyout, format, val);
    }
}

/** \brief Renders a string by a string format or errformat if format is wrong
\param format - format string (non-custodial pointer)
\param str - string to render (non-custodial pointer)
*/
void uTlifStr(const char *format, const char *str)
{
    if(format[1]!='s') {
        uSetError(UERR_FORMAT_NUM, format);
        fprintf(yyout, errformat);
    }
    else {
        //string format
        fprintf(yyout, format, str);
    }
}

/** \brief Convert MP variable to a composite name's suffix
\param format - printf-style rendering format - never custodial
\param namearg - name of the MP variable to render
\return A custodial pointer to the suffix
*/
char *uSuffixName(const char *format, const char *namearg)
{
    const char *p;
    char buf[32]; //by far sufficient to print an integer
    if(format[1]=='n') {
        p = namearg;
    }
    else if(format[1]=='s') {
        p = uAssertGetNameStr(namearg);
    }
    else {
        //remains: a numeric format
        sprintf(buf, format, uAssertGetNameValue(namearg));
        p = buf;
    }

    return mx_strdup(p);
}

/** \brief Convert a number to a composite name's suffix
\param format - printf-style rendering format - never custodial
\param val - numeric value to render
\return A custodial pointer to the suffix
*/
char *uSuffixNumber(const char *format, int32_t val)
{
    const char *p = NULL;
    char buf[32]; //by far sufficient to print an integer
    if(format[1]=='n' || format[1]=='s') {
        uSetError(UERR_FORMAT_NUM, format);
        p = errformat;
    }
    else {
        sprintf(buf, format, val);
        p = buf;
    }

    return mx_strdup(p);
}

/** \brief Convert a string value to a composite name's suffix
\param format - printf-style rendering format - never custodial
\param str - a pointer to the string to render - never custodial
\return A custodial pointer to the suffix
*/
char *uSuffixStr(const char *format, const char *str)
{
    const char *p;
    if(format[1]!='s') {
        uSetError(UERR_FORMAT_NUM, format);
        p = errformat;
    }
    else {
        p = str;
    }

    return mx_strdup(p);
}

//------------------- EOL handler -------------------------------
/** \brief Checks if we are not expanding ANYTHING
\return non-zero iff we are NOT expanding
*/
int mpIsNoExpandSection()
{
	return (opcount > 0) && (opStack[opcount-1].flags & MPFLAG_NOEXPAND);
}

/** \brief Reverts the macro stack to the previous state after a macro expansion
*/
static void PopMacroStack()
{
    MacroDepth--;
    LAL_kill(&MacroStack[MacroDepth].arglist, -1);
}

static char statement = 0; //!< marker of a completed statement on the line

void uMarkStatement(void)
{
    statement = 1; //mark current line's statement
}

/** \brief End-Of-Line processing
*/
void mpEOL(void)
{
	uErrPrint(); //must be before any file/line switch
    uRunEolFunc(); //EOL post-processing
    LAL_kill(&currLAL, -1); //in case of an error, it might not be consumed
    uLexEolInit(); //re-init Lex
    if(statement) {
        uRequestStartLine(0);
    }
    statement = 0; //unmark current line's statement
}

//---------------------- Lex helpers --------------------------

/** \brief Resets Lex to the appropriate state at the beginning of a line
*/
static void uLexEolInit(void)
{
    uScanMode(opcount && opStack[opcount-1].type == __MACRODEF, mpIsNoExpandSection());
}


/** \brief Parser of string literals for Lex
    Assumes a string:
    starts at start offset in yytext
    ends with a single delimiter
    a literal delimiter is entered twice (like PL/I, unlike C)
    \param start - offset from the beginning of yytext
    \param delimiter - a delimiter character
\return STRING_LITERAL
*/
static int uLexStrCopy(int start, int delimiter)
{
    int dst, src;
    yylval.strval = mx_malloc((size_t)yyleng-1); //may be a little longer than needed
    for(dst=0, src=start; src < yyleng-1; src++) {
        yylval.strval[dst++] = yytext[src]; //store the character, escaped or not
        if(yytext[src] == delimiter) {
            if(src!=yyleng-2 && yytext[src+1] == delimiter) {
                ++src; //skip
            }
        }
    }
    yylval.strval[dst] = 0; //terminate
    if(yytext[yyleng-1] != delimiter) {
        uSetError(UERR_STRING_NOT_CLOSED, yylval.strval);
    }
    return STRING_LITERAL;
}


/** \brief Lex helper: Parser of Unimal (#@string#) string literals
    Honors escaped (doubled) #'s
\return STRING_LITERAL
*/
int uLexStringLiteral(void)
{
    return uLexStrCopy(2, '#');
}

/** \brief Lex helper: Parser of Quoted ("string") string literals
    Honors escaped (doubled) "'s
\return STRING_LITERAL
*/
int uLexQStringLiteral(void)
{
    return uLexStrCopy(1, '\"');
}


/** \brief an internal helper for string-to-numeric conversions.
Sets an error on overflow
\param format - conversion format string
\param text - pointer to string representing the number
\param textlen - length of the string
\return NUMBER
*/
static int uLexNumber(const char *format, const char *text, int32_t textlen)
{
    int32_t start;
    char buf[32]; //quite enough to hold a 32-bit number printed to it
    //consume leading zeros, if any
    for(start=0; start<textlen-1; start++) {
        if(text[start] != '0') {
            break;
        }
    }
    sscanf(text+start, format, &yylval.val);

   //check for overflow
    if(sprintf(buf, format, yylval.val) != textlen - start
    || 0 != strcasecmp(buf, text+start)) {
        yylval.val = 0x7fffffff; //max value
        uSetError(UERR_NUMBER_TOO_LARGE, yytext);
    }
    return NUMBER;
}

/** \brief Lex helper for converting decimal string to number
\return NUMBER
*/
int uLexDecimal(void)
{
    return uLexNumber("%d", yytext, yyleng); //not "%u" because of transform in gcc of 2147483648
}

/** \brief Lex helper for converting hexadecimal string to number
\return NUMBER
*/
int uLexHex(void)
{
    return uLexNumber("%x", yytext+2, yyleng-2); //skip 0x prefix
}




/** \brief Convert an actual macro argument to the 
    appropriate yacc type and yylval value.
    PRE-REQUISITE: yytext contains text of reference (for error reporting)

    \param argnum - requested argument number
    \return yacc type
*/
static int32_t  uLexFormArg_Internal(int32_t argnum)
{
    LAL_t *arglist = MacroStack[CurrMacroIndex-1].arglist;
    int32_t narg = (arglist==NULL)? 0 : arglist->argcount;
    if(argnum<=0) {
        yylval.val = narg;
        return FORMARG_NUMBER;
	}
	else {
        if(argnum <= narg) {
            arg_t *arg;
            assert(arglist!=NULL);
            //OK, give it out
            arg = &(arglist->arg[argnum-1]); //argnum is 1-based
            if(arg->flags == __MPSTRING) {
                yylval.strval = arg->pstring;
				return FORMARG_STRING;
            }
            else if(arg->flags == __MDATA) {
				yylval.val = arg->data;
				return FORMARG_NUMBER;
            }
            else { //remains __UNAME
                assert(arg->flags == __UNAME);
				/*
				In case the name is not defined yet (Ifdef and IsDefined)
				Ancor it in the name table
				*/
				uSet(arg->uname, NULL, 0);
				//The Name table is no guaraneed the custodian of name pointers
                yylval.name = mx_strdup(arg->uname); //need a discardable copy
                return UNAME;
			}
        }
		else { 
            //wild formal parameter, assuming data=0
			uSetError(UERR_SYNTAX_NOARG, yytext+1); // +1 is to skip the leading # signature
			yylval.val = 0;
			return FORMARG_NUMBER;
		}
	}
}


/** \brief Convert an actual macro argument #<simple_name># in yytext 
    to the appropriate yacc type and yylval value.
    PRE-REQUISITE: yytext contains text of reference

    \return yacc type
*/
int32_t uLexFormVarArg()
{
    int32_t a;
    yytext[yyleng-1]=0; //terminate; cut off #
    a = uAssertGetNameValue(yytext+1);
    return uLexFormArg_Internal(a);
}

/** \brief Convert an actual macro argument #<literal_number># in yytext 
    to the appropriate yacc type and yylval value.
    PRE-REQUISITE: yytext contains text of reference

    \return yacc type
*/
int32_t uLexFormArg()
{
    int32_t a;
    yytext[yyleng-1]=0; //terminate; cut off #
    a = atoi(yytext+1);
    return uLexFormArg_Internal(a);
}


// ----------------------------- error recovery --------------------
/** \brief EOL processing of a line with an error
*/
void uLangEolErr(void)
{
    uAppendErrMsg(UERR_SYNTAX_OP, statement?"; text ignored":"; statement ignored");
	mpEOL();
}

/** \brief Processing of an error in target language interface
*/
void uTlifErr(void)
{
    uScanMode(0, 0);
	uAppendErrMsg(UERR_SYNTAX_OP, " in target language interface");
}


//--------- ALex replacement ----------------
int32_t uulinenout;

void yyoutput(int ch)
{
	assert(yyout != NULL);

    if(ch == '\n') {
        uulinenout ++;
        (void)uSet(UOUTPUTLINE, &uulinenout, UATTRIB_UVAR);
    }

#ifdef __BORLANDC__
	putc((char) ch, yyout);
#else
    putc(ch, yyout);
#endif
}

//------------- new for 2.0b --------------
void uRepeat(void)
{
	opStack_Test();

    opStack[opcount].type = __REPEAT;  //Set operation type
	opStack[opcount].limit = 0;  //Set loop limit
    uSetEolFunc(uEolForHelper);
	//Now, NOEXPAND flag
	if(!mpIsNoExpandSection()) {
		opStack[opcount].pcount = NULL; //point to loop counter directly; const cast
        opStack[opcount].flags = 0;
	}
	else {
		opStack[opcount].flags = MPFLAG_NOEXPAND;
	}
	if( opStack[opcount].flags != MPFLAG_NOEXPAND )  
	{
		opStack[opcount].PrevMacroLimit=CurrMacroLimit;
		opStack[opcount].MacroIndex=CurrMacroIndex;
		CurrMacroLimit = MacroDepth;
	}
}


void uWhile(int32_t arg)
{
	if(opcount>0) {
		opcount--;
        if(opStack[opcount].type == __REPEAT) {
            if(opStack[opcount].flags & (MPFLAG_NOLOOPNEXT)) {
                CurrMacroLimit = opStack[opcount].PrevMacroLimit; 
                //fall down the End operator
            }
            else if(!mpIsNoExpandSection()) { //we are not in PREVIOUS! NOEXPAND section
                //we make a dummy (NOEXPAND) jump back iff to a dangling For stmt.
                /* we can capture or switch the position only at EOL sync */
                uSetEolFunc(uEolEndforHelper);
				CurrMacroIndex = opStack[opcount].MacroIndex; //force the original visible macro stack depth
				while(MacroDepth>CurrMacroLimit) {
					PopMacroStack();
				}
				if(arg == 0) { //loop is over
					opStack[opcount].flags |= (MPFLAG_NOEXPAND|MPFLAG_NOLOOPNEXT);
				}
				else {
					//(*pcount)++; //increment the loop counter
				}
			}
        } 
	    else {
	        uSetError(UERR_SYNTAX_ENDW, NULL);
	    }
	}
	else {
	    uSetError(UERR_SYNTAX_ENDW, NULL);
	}
}


int inmacro(void)
{
    return CurrMacroIndex != 0;
}

