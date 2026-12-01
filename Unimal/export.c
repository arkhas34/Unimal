/** \file Unimal I/O interfaces

   (C) 2005 MacroExpressions.com 

   Version control:
	$Date: 2026/11/30 $
	$Change: 294 $
	$Id: //depot/Unimal/export.c#47 $
*/

#include <stdio.h>
#include <stdlib.h>
#ifdef _WIN32
#include <io.h>
#endif
#include <string.h>
#include <assert.h>
#include "uscan.h"

#include "unimal.h"
#include "platform.h"
#include "mxstring.h"
#include "mxmem.h"

typedef struct outfile_t outfile_t;
struct outfile_t {
    outfile_t *prev;
    FILE *f;
    char *fname;
};

static outfile_t *outfile; //!< where the output is directed
static char *OutputDir; 
//static char OutdirOption; //!< 'O' (invocation-cwd-relative) or 'o' (source file-relative)

static int32_t IncludeDepth=0;
static int32_t IncludeStackSize=0;
static fstack_t *IncludeStack;


/** \brief Forces relative-path output files to be relative
    to specified direcory.
    \param dirname - directory prefix
    \param option - 'O' for cwd-relative, 'o' for source-relative.
NOTE: if dirname is NOT itself relative, O and o are equivalent.
*/
void uSetOutputPath(const char *dirname, char option)
{
    int brk;
    spec_t spec;
    int32_t len = istrlen(dirname);
    
    if(len == 0) {
        return; //nothing to set but it might not be in error
    }

    spec = islocaldirspec(dirname, &brk);

    if(option == 'O' && (spec!=spec_global)) {
        //start-relative path
        char *abs_ = mx_getcwd();
        OutputDir = mx_moveRelativePath(abs_, dirname, strlen(dirname));
        free(abs_);
    }
    else {
        //must be 'o', then-cwd-relative path
        OutputDir = mx_strdup(dirname); //from argv; non-custodial pointer
    }
}

/** \brief C'tor of output management
    (Defaults to stdout)
*/
void mpExportInit(void)
{
    yyout = stdout;
    outfile = mx_malloc(sizeof(*outfile));
    outfile->prev = NULL;
    mpExportHandler(NULL, "wt");
}

//FUTURE: D'tor of output management; for now rely on automatic heap cleanup and file closing on exit
//FUTURE: Cleanup atexit; for now rely on automatic heap cleanup and file closing on exit

/** \brief Replaces the current output stream with another
\param out - open FILE
\param fname - filename
*/
static void uSetOutFile(FILE *out, char *fname)
{
    outfile->f = out;
    outfile->fname = fname; //outfile is NEVER a custodian!
    yyout = out;
}

/** \brief EOL sync helper: Push current output file info 
    Presumably to restore later
*/
void uEolExportPushHelper(void)
{
    outfile_t *of = mx_malloc(sizeof(*of));
    *of = *outfile; //make a copy
    of->prev = outfile;
	if(outfile->fname != NULL) {
		outfile->fname = mx_strdup(outfile->fname);
	}
    outfile = of;
}

/** \brief EOL sync helper: Restore pushed output file info
*/
void uEolExportPopHelper(void)
{
    outfile_t *of;
    if(outfile != NULL && outfile->prev != NULL) {
		//char *fname;
        of = outfile->prev;
        //outfile->fname MUST be a custodial pointer!
		mx_free(outfile->fname);
        mx_free(outfile); 

        outfile = of;
#if 0
		if(of->fname == NULL) {
			fname = NULL;
		}
		else {
			fname = mx_strdup(fname);
		}
#endif
		mpExportHandler(of->fname, "a+t"); //always append on pop
    }
    else {
        uSetError(UERR_OUTPOP, NULL);
    }
}


static const char outf_verbose[] = "Unimal info: output to \"%s\"\n";

/** \brief Switch the output file
\param[in] fname - filename
\param[in] mode - stream open mode ("wt" or "a+t")
*/
void mpExportHandler(char *fname, const char *mode)
{
	FILE *out = NULL;
    
    //0. flush and close the current output file
	fflush(yyout);

    //Check all writes at once
    if(ferror(yyout)) {
        uSetError(UERR_WRITE_OUT, fname);
    }

	if(yyout != stdout) {
		fclose(yyout);
	}

	if(fname!=NULL) {
		if(*fname == 0) {
			//stdout request
			mx_free(fname);
			fname = NULL;
		}
	}

	if(fname!=NULL) {
		// case Redirect to a file

        {
            char *cp;
            cp = fname;
            switch(islocalspec(fname, NULL)) {
				case spec_local:
				case spec_relative:
					//attach the output directory
					if(OutputDir != NULL) {
						cp = mx_moveRelativePath(OutputDir, fname, strlen(fname));
					}
					break;
				case spec_global:
				case spec_malformed:
				default:
					break;
            }
            //1. Open the new file
            uVerbose(outf_verbose, cp);
            if( ( out = fopen(cp, mode ) ) == NULL )
		    {
			    uSetError(UERR_FOPEN_OUT, cp);
		    }
			//make sure cp is a custodial pointer! as required by uSet
            (void)uSet(UOUTPUTLINE, mx_strdup(cp), UATTRIB_USTRING); //uSet takes custody of a copy of cp
			uSetOutFile(out, cp); //takes custody of cp
            if(cp != fname) {
                //then cp was allocated
                mx_free(fname); //no longer needed
            }
        }
    }
    else { //redirect to the original stdout
        uVerbose(outf_verbose, "stdout");
        (void)uSet(UOUTPUTLINE, mx_strdup("<stdout>"), UATTRIB_USTRING);
        uSetOutFile(stdout, NULL);

    }
    uulinenout = 1;
    (void)uSet(UOUTPUTLINE, &uulinenout, UATTRIB_UVAR);

}

//--------------------------------------------------------------------------------


//------------- Good file handling --------------

finfo_t * CurrentInFile = NULL;


typedef struct dirlist_t dirlist_t;
struct dirlist_t {
    char *name;
    struct dirlist_t *next;
    char type;
};

typedef dirlist_t deplist_t; //type is NOT used 
typedef dirlist_t inclist_t;

static inclist_t currdir = {".", NULL,'i'};
static inclist_t *dirlist = &currdir; //include paths list, never empty (!=NULL)

static inclist_t *uLastIncdir()
{
    inclist_t *last;
    //find the last entry
    for(last=dirlist; last->next!=NULL; last=last->next) {
        //nothing
    }
    return last;
}

static inclist_t *breakDir = NULL; //!< last include directory to search for the source file to process

void uMarkVpath(void)
{
    breakDir = uLastIncdir();
}

/** \brief Appends path to the end of the include list
    
    NOTE: No path validation is performed! Invalid paths
    pre-pended to a file won't exist, and that's good enough.

    \param[in] path - a path to append
    \param type 'i' - treat the path as arg-relative , 'I' - treat as start-relative
*/
void uSetIncludePath(char *path, char type)
{
    inclist_t *curr, *newentry;
    newentry = mx_malloc(sizeof(*newentry));
    newentry->name = path; //no need to duplicate
    newentry->next = NULL;
    newentry->type = type;
#if 0 //never a NULL
    if(dirlist==NULL) {
        dirlist = newentry;
    }
    else 
#endif //0
    {
        //find the last entry
        for(curr=dirlist; curr->next!=NULL; curr=curr->next) {
            //nothing
        }
        curr->next = newentry;
    }
}

/** \brief Replaces include paths with absolute paths
    
    -I-includes are relative to the directory current when
    Unimal is invoked, not to the directory of the source or
    include file being processed. These paths must be turned
    into absolute paths before changing directories.
    The first dir in the list (dot) must be skipped (-i. is
    implied). However, -I. is OK to point to the CWD at the
    moment of invocation.
*/
void uFixIncludePaths(void)
{
    inclist_t *curr, *prev;
    for(prev=dirlist; (curr = prev->next)!=NULL; ) {
        if(curr->type == 'I') {
            //start-dir-relative path; replace with absolute path
            if(0==mx_chdir(curr->name)) {
                //directory exists; OK
                curr->name = mx_getcwd();
				prev=curr;
            }
            else {
                //Cannot change to the directory; remove from the list but
                //DO NOT report an error
                dirlist_t *temp = curr->next;
                prev->next = temp;
                mx_free(curr);
				//In the next iteration, we'll re-parse prev->next which is now temp
            }
            restore_cwd(); //Too bad if fails; it's our start directory
        }
		else {
			assert(curr->type == 'i'); //by contract
			prev=curr;
		}
    }
}

typedef const char * constr_t;
/** \brief Find and open include file and resolve its path and basename.
    If the filespec fname is spec_global, 'include' specs
    do not apply, and we try to open the file as spec'ed.
    Otherwise, we try each include spec in order, until a
    file exists. Then we stop searching and try to open
    that very file.
    \param[in] fname - filename to find and open
    \param[out] ppath - resolved (full, as it happens) path 
    \param[out] pfname - resolved basename of the file
    \return open file 
*/
static FILE *mx_include(const char *fname, char **ppath, constr_t *pfname, const inclist_t *enddir)
{
    int brk; //default to path length of local spec
    FILE *f=NULL;
    char *path = NULL;
    int exist;

    spec_t spec = islocalspec(fname, &brk);
    if(spec == spec_malformed) {
        return NULL; //unable to open
    }
    
    if(spec == spec_global) {
        //include paths do not apply
        if(brk != 0) {
            path = mx_strjoin(NULL, fname, brk); //new current directory
        }
    }
    else {
        //try all include paths in sequence
        inclist_t *p;
        for(p=dirlist; p!=NULL; p=p->next) {
            path = mx_moveRelativePath(p->name, fname, strlen(fname)); //full pathname
            exist = mx_access(path, 0);
            mx_free(path);
            path = NULL;

            if(0==exist) {
                //file exists; don't go any further
                //calculate the new current directory
                path = mx_moveRelativePath(p->name, fname, brk);
                break;
            }
            if(p==enddir) {
                //we looked up the last directory specified
                p = NULL; //indicate file not found)
                break;
            }
        }
        if(p==NULL) {
            return NULL; //file not found
        }
    }
    //if(spec!=spec_local && brk != 0) {
    if(brk != 0) {
        fname += brk+1;
    }
    
    //global atexit stuff restores the directory! No need to save/restore cwd here.

    //Now path is the pathname and fname is the basename
    if(path == NULL || 0 == mx_chdir(path)) {
        //Changed successfully: open the file
        f = fopen(fname, "rb");
    }

    if(path != NULL) {
        mx_free(path);
    }

    //if(f!=NULL) {
	    *ppath = mx_getcwd();
        *pfname = fname;
    //}

    return f;
}

//----------------- dependencies management ---------------------------
static deplist_t *deplist = NULL; //!< list of dependencies
static const char *depfile = NULL; //!< (non-custodial) dependencies file name pre-pended with D or d

/** \brief Opens dependency log file

    NOTE: We need to collect dependencies iff depfile != NULL;
    \param[in] fname - filename to open, pre-pended with D or d
*/
void uSetDependencyFile(const char *fname)
{
    depfile = fname; //no need to duplicate - comes from cmdline args
}

/** \brief Adds a qualified dependency to the dependency list
    \param[in] path
    \param[in] basensame
    \return A NON-custodial pointer to the pathname
*/
static char *uAddDependency(const char *path, const char *basename)
{
    char *dep = mx_moveRelativePath(path, basename, strlen(basename));
    if(depfile != NULL) {
        deplist_t *elem;

        //Check if the entry already exists
        for(elem=deplist; elem != NULL; elem = elem->next) {
            if(0==strcmp(elem->name, dep)) {
                //match found
                mx_free(dep);
                return elem->name; //OK but no new file (as in multiple inclusions
            }
        }

        //new dependency
        {
            deplist_t *d = mx_malloc(sizeof(*d));
            d->next = deplist;
            d->name = dep;
            deplist = d;
        }
    }
    return dep;
}

/** \brief Outputs include-dependencies in a file.
The file name is in depfile+1, if depfile is non-NULL.
In that case, depfile[0] is 'D' or 'd'; if it is 'D',
the output uses forward slashes and retains any Windows drive prefix.
*/
static void uDumpDependencies(void)
{
    deplist_t *temp, *temp1;
    FILE *depf;

    if(depfile == NULL) {
        return; //OK: nothing to do
    }

    if(uWorstError != 0) {
        //Is it a good idea? remove(depfile); //don't care if fails
        return; //Is it a good idea? 
    }

    depf = fopen(depfile+1, "wt");
    if(depf == NULL) {
        uSetError(UERR_DEPFILE, depfile);
        return;
    }

    for(temp = deplist; temp!=NULL; temp=temp1) {
        temp1 = temp->next;
        if(temp1 != NULL) { //The last file is the main arg; don't print as a dependency
#ifdef _WIN32
            if(depfile[0]=='D')
            {
                const char *p = temp->name;
                int c;
                //Skip the drive letter if any
                if(p[0] != 0 && p[1] == ':') {
                    p += 2;
                }
                //Output while replacing backslash with a slash
                while((c=*p++) != 0) {
                    if(c=='\\') {
                        c = '/';
                    }
                    putc(c, depf);
                }
                putc('\n', depf);
            }
            else
#endif
            {      
                fprintf(depf, "%s\n", temp->name);
            }
        }
        mx_free(temp->name);
        mx_free(temp);
    }
    //final cleanup
    if(0 != ferror(depf)) {
        uSetError(UERR_WRITE_OUT, depfile+1);
    }
    deplist = NULL;
    fclose(depf);
    depfile = NULL;
}
//----------------- end dependencies management ---------------------------

char pathOption; //!< if non-0, full pathnames are shown in errors and lines

/** \brief Input processing with VPATH-style search.

\param[in] fname - file to process - custodial pointer
*/

//Because of ftell and lineno, it can be called only at EOL sync!!!
static void uInputHandler(char *fname, const inclist_t *enddir)
{
	FILE *src;
	finfo_t *f;
    const char *basename;
    char *pname;

	if(IncludeDepth>=IncludeStackSize-1) {
		IncludeStack = mx_realloc(IncludeStack, (IncludeStackSize + MAXINCLUDEDEPTH)*sizeof(*IncludeStack));
        {
            IncludeStackSize += MAXINCLUDEDEPTH;
        }
	}
	
    src = mx_include(fname, &IncludeStack[IncludeDepth].path, &basename, enddir);

    if(src==NULL) {
		uSetError(UERR_FOPEN_INCL, fname); //must not return
	}
	
	//If dependencies file is specified, add the record there
	pname = uAddDependency(IncludeStack[IncludeDepth].path, basename);

	f = mx_malloc(sizeof(*f));

	//Insert (e.g., in the beginning) and fill in the node
	f->file = src;
	if(pathOption) {
		f->fname = pname; //non-custodial ; see yywrap below for handling
		mx_free(fname);
	}
	else {
		f->fname = fname; //custodial
	}
	f->count = 0;

	//AK: set the base for relative include paths


	//Remember where to return in the current file
	CapturePos(&IncludeStack[IncludeDepth].pos);
	IncludeStack[IncludeDepth].min_OpCount = opcount; //for error checking
	IncludeDepth++;
	
	//Set new file as current (because it is)
	CurrentInFile = f;

	//Switch lex
    uScanStart(src, 1);

	uRequestStartLine(0);
	uSetAutoLine();
	uStartLine();
}



void mpIncludeHandler( char *fname)
{
    uInputHandler(fname, NULL);
}

void uSourceHandler( char *fname)
{
    uInputHandler(mx_strdup(fname), breakDir); //must be on heap
}


const char * uCurrentFileName()
{
	if(CurrentInFile == NULL || CurrentInFile->fname == NULL) return "<NONAME>";
	return CurrentInFile->fname;
}

/** \brief sets an error on input file error(s)
*/
void uCheckInputError(void)
{
    if(ferror(yyin)) {
        uSetError(UERR_READ_INPUT, uCurrentFileName());
    }
}


/** \brief Mandatory End-of-file processing routine for lex
\return 0 if lex is to continue; 1 at end.
*/
int yywrap(void) //lex-predefined name; mandatory
{
    int ret;
    finfo_t *retfile;
    

    uCheckInputError(); //doesn't hurt to continue if returns

    uErrPrint(); //whatever may be left

	IncludeDepth--; //We consider original file an include, so -- is OK
	if(IncludeStack[IncludeDepth].min_OpCount != opcount) { //error: a block not closed
		const char *p;
		if(opcount < IncludeStack[IncludeDepth].min_OpCount) {
			p = "extra";
		}
		else {
			p = "missing";
		}
        /* Flex has consumed the last (possibly supplied) newline. */
        if (yylineno > 1) --yylineno;
		uSetError(UERR_SYNTAX_EOF, p); //cannot return or Unimal may crash on accessing freed file
		//uErrPrint();
	}


    /*NOTE: We cannot just close the included file because we may need
    to switch back to it for a macro expansion - or a loop. Instead, we rely on
    that all open files will be closed when the program exits.
    However, we do employ a simple strategy: if the file didn't contain macro
    definitions or loop statements outside of any macro, we can close it.
    */
    retfile = CurrentInFile; //CurrentInFile will be overwritten

	if(IncludeDepth>0) { //it is a real include file; return to the saved position
		RestorePos(&IncludeStack[IncludeDepth].pos); //needs and overwrites CurrentInFile
        //restore CWD back to the directory of the **including** file
        if(0!=mx_chdir(IncludeStack[IncludeDepth-1].path)) {
            uSetError(UERR_CHDIR, IncludeStack[IncludeDepth].path); //the CWD is no longer valid
        }
        mx_free(IncludeStack[IncludeDepth].path);

        uRequestStartLine(-1); // Correct line numbers by -1

		ret = 0;
	}
	else { //Initial file is over: all done!
        if(IncludeStack[IncludeDepth].path != NULL) {
            mx_free(IncludeStack[IncludeDepth].path); //clear junk 1st file (arg) path
        }
        restore_cwd(); //so that uDumpDependencies() has a valid path
        uDumpDependencies();
		ret = 1;
	}
	
    if(retfile != NULL && retfile->count==0) {
        fclose(retfile->file);
        if(!pathOption) {
            mx_free(retfile->fname);
        }
        else {
            //full pathname in retfile->fname is a non-custodial pointer
        }
        mx_free(retfile);
    }
    return ret;
}

