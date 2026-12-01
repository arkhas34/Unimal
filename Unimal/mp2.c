/** \file Unimal main and command line processing

   (C) 1999-2006 MacroExpressions.com 

   Version control:
	$Date: 2026/11/27 $
	$Change: 275 $
	$Id: //depot/Unimal/mp2.c#35 $
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdarg.h>


#include "unimal.h"
int yyparse(void); /* Bison 2.4.1 omits this prototype from its token header. */
#include "platform.h"
#include "mxmem.h"
#include <errno.h>



static int getArgsFromFile(const char *fname);

static char verbose = 0;
static char *arg = NULL; //! the file to process

#define MAX_CONF_FILE_NESTING 3
static int reading_options_file = MAX_CONF_FILE_NESTING;

static void parse_cmd(char *cmd)
{
	char *err = NULL;
	if(*cmd++ != '-') {
        //file to process
        if(arg == NULL) {
            arg = cmd-1;
            //uMarkVpath();
        }
        else {
            //arg already seen: error
			err = cmd-1;
        }
	}
	else {
		char c = *cmd++;
		switch(c) {
			case 'I':
			case 'i':
                uSetIncludePath(cmd, c);
				break;
			case 'O':
			case 'o':
                uSetOutputPath(cmd, c);
				break;
			case 'D':
			case 'd':
                uSetDependencyFile(cmd-1); //last dependency spec is in effect (see uDumpDependencies on why -1)
				break;
			case 'v':
				if(cmd[0]==0) {
					//verbose
					if(!verbose) { //only once
						verbose = 1;
						uVerbose("Unimal " UVERSION " (Build %.4s)" " Copyright (c) 1999-2026 MacroExpressions\n",
							UBUILD);
					}
				}
				else {
					//invalid option
					err = cmd-2;
				}
				break;
			case 'p':
				if(cmd[0]==0) {
					pathOption = 1;
				}
				else {
					//invalid option
					err = cmd-2;
				}
				break;
			case 'S':
			case 'N':
			{
                char *q = strchr(cmd, '=');
                if(q!=NULL) {
                    *q = '\0';

                    if(c == 'N') {
						long v;
                        char *end;
						errno = 0;
                        v = strtol(q+1, &end, 10); //read decimal number
						if (errno == ERANGE || end == q+1 || *end != 0 ||
                            isspace((unsigned char)q[1]) || v > INT32_MAX || v < INT32_MIN) {
							err=cmd-2;
						}
						else {
							int32_t var = (int32_t)v;
							uSet(cmd, &var, UATTRIB_UVAR);
						}
                    }
                    else {
						uSet(cmd, mx_strdup(q+1), UATTRIB_USTRING);
                    }
                }
				break;
			}
			case 'f':
				if (reading_options_file == 0) {
					/* Report: "-f is not allowed inside an options file." */
					err = cmd - 2;
				}
				else {
					--reading_options_file;

					if(getArgsFromFile(cmd)==0) {
						err = cmd-2;
					}
					++reading_options_file;
				}
				break;
			default:
				err = cmd-2;
				break;
		}
	}
	if(err != NULL) {
		uSetError(UERR_CMDOPTION, err); //better not return!
	}
	else {
		uFixIncludePaths();
        uMarkVpath();
	}

}

/** \brief a fread() helper (to avoid some old? MS bugs)
\return 0 iff success
*/
static int myfread(char *buf, size_t len, FILE *f)
{
	const size_t chunk = 3000;
	while(len > chunk) {
		if(1 != fread(buf, chunk, 1, f) || ferror(f)) {
			return 1;
		}
		buf += chunk;
		len -= chunk;
	}
    if(len != 0) {
		if(1 != fread(buf, len, 1, f) || ferror(f)) {
			return 1;
		}
    }
    return 0;
}



/** slurp the the file as is 
\param fname  file to take in
\param text a pointer to recipent buffer of the file content
\param length a recipient of the buffer length
\return 0 iff success
*/
static int fslurp(const char *fname, char **text, size_t *length)
{
	size_t len=0;
    int err = 0;
	char *d = NULL;
	FILE *f = fopen(fname, "rb");
	if(f==NULL) {
		err = INT_MIN; //just something
		return err;
	}

	if(err == 0) {
		err = fseek(f, 0, SEEK_END);
	}
    if(err == 0) {
	    long l = ftell(f);
        if(l < 0) {
            //error
            err = -1;
        }
		else {
			len = (size_t)l;
			if((intmax_t)len != (intmax_t)l) {
				err = -1;
			}
		}
    }
    if(err == 0) {
    	err = fseek(f, 0, SEEK_SET);
    }

    if(err == 0) {
		size_t size = len+1U+2U; //1 for replacement byte and 2 for terminating 0
		if(size < len) {
			err = -1; //unsigned overflow
		}
		else {
			d = (char*)mx_malloc(size); //1 for replacement byte and 2 for terminating 0
			//(last string not terminated by EOL will have its terminating 0 replaced; need 1 more)

			err = myfread(d, len, f);
			if(err == 0) {
				d[len] = 0; //terminate
				d[len+1] = 0; //extra termination
			}
			else {
				mx_free(d);
				d = NULL;
			}
		}
    }
    else {
        err = -1; //just something
    }

    *length = len;
    *text = d; 

	if(ferror(f)) {
		err = -2;
	}
	fclose(f);
	
	return err;
}


// \return 1 on success 
static int getArgsFromFile(const char *fname)
{
	size_t length;
	char *end;

	/* On return from this function, we lose custodian pointer to the options buffer,
	so that there is no temptation to free it. The necessary pointers into its persisting
	content are created by callee here
	*/
	char *p; //pointer to options, starting with the start of the options file 
	int ret = fslurp(fname, &p, &length);
	if(ret != 0) {
		return 0;
	}

	p[length] = '\n'; //regularize just to be sure; note that the area size is length+3
	for(;;) {
		//skip leading white spaces - and empty lines which will be confused with empty filename to process
		while(*p==' ' || *p=='\t' || *p=='\n' || *p=='\r') {
			p++;
		}
		if(*p == 0) {
			break;
		}

		end = strchr(p, '\n');
		//end != NULL construction
		//Unless there is a '\0' in the line, which thing is considered fatal
		if(end == NULL) {
			uSetError(UERR_CMDOPTIONF,fname);
			exit(1); //must be unreachable but just in case
		}
		*end = 0;
		//Windows-specific
		if(end[-1]=='\r') {
			end[-1]=0;
		}
		
		if(*p==';' || *p=='#') {
			//empty or comment line: just skip it
		}
		else {
			parse_cmd(p); //process the command
		}
		
		p = end + 1;
	}
	return 1;
}


void uVerbose(const char *format, ...)
{
    va_list marker;
    if(verbose) {
        va_start(marker, format);
        vfprintf(stderr, format, marker);
        va_end(marker);
    }
}

static char *init_cwd;
void restore_cwd(void)
{
    if(init_cwd != NULL) {
        mx_chdir(init_cwd);
    }
}

void unimal(void *arg_)
{
	char *arg = arg_;
	
    uErrLogInit(arg);

    if(arg==NULL) {
        if(verbose) {
            exit(1); //OK, we were asked the version, but fail
        }
        else {
    		uSetError(UERR_USAGE, "unimal"); //does not return
        }
	}

    //uFixIncludePaths();
    
	//CreateUI()

	uSourceHandler(arg);
	mpExportInit();
	yyparse();
}

int main(int argc, char *argv[])
{
    uErrInit(); //Unimal.err will always be where Unimal was started from
	
	//Initialize initialized memory
	uNameList = calloc(UHASHSIZE, sizeof(*uNameList)); //NULLs
	if(uNameList == NULL) {
		mx_memerr();
	}
	
    //To ensure clean exit
    init_cwd = mx_getcwd(); //to restore on exit
    atexit(restore_cwd);
    atexit(PrintErrCount);
    atexit(uErrPrint);


    uInit();
    
	{
		int i;
		for(i=1; i<argc; i++) {
			parse_cmd(argv[i]);
		}
	}

	unimal(arg); //only one argument, so pass it

    return uWorstError; 
}





