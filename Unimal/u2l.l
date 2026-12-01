/* Unimal grammar definition. Lex part.
   (C) 1999-2006 MacroExpressions.com 

   Version control:
	$Date: 2026/11/27 $
	$Change: 275 $
	$Revision: #28 $
	
	Since Rev. 11 requires -r flag in Alex for start-of-line detection
*/
%option lex-compat yylineno nounput noinput never-interactive
%{
#include <stdio.h>
#include "mxmem.h"
#include <string.h>
#include "unimal.h"

#include "u2y.h"

#include "uscan.h"
#define YY_NO_UNISTD_H 1 /* Portable C scanner with file-only input. */
static int uScanRead(char *buf);
static void uScanEcho(void);
#define YY_INPUT(buf, result, size) ((result) = uScanRead(buf))
#define ECHO uScanEcho()
%}

wspace ([ \t]+)

opt_wspace ([ \t]*)

ignore \r

mpline ^([ \t]*)#MP[ \t]*

identifier ([_A-Za-z][_A-Za-z0-9]*)


xnumber (0(x|X)[0-9A-Fa-f]+)

dnumber ([0-9]+)

numformat (\%(0[1-9])?[duxX])
nameformat (\%n)
strformat (\%s)
_format ({numformat}|{nameformat}|{strformat})

composite1 (({identifier})({_format}{identifier})*)
composite2 (({_format}{identifier})+)
composite ({composite1}|{composite2})

_set (Set[ \t]+)
_setstr (Setstr[ \t]+)
_repeat Repeat/([ \t]*|\n)
_while (While[ \t]*)
_for (For[ \t]+)
_end  ((End)|(Endif)|(Endfor))/([ \t]*|\n) 
_if (If[ \t]+)
_ifdef ((Ifset|Ifdef)[ \t]+)
_else Else/([ \t]*|\n)
_macro Macro/([ \t]+)
_endm Endm/([ \t]*|\;|\n)
_expand Expand/([ \t]+)
_export (Export([ \t]+))
_include (Include([ \t]+))
_compute (Compute([ \t]+))
_undef Undef/([ \t]+)
_numvar NUM/[ \t\,\}]
_strvar STR/[ \t\,\}]
_macvar MAC/[ \t\,\}]
_defined Defined/[ \t\,\(]
_rvalue Isconst

/*TODO: add _numvar, _strvar, _macvar _defined _rvalue to _keyword */
_keyword ({_setstr}|{_set}|{_for}|{_end}{_if}|{_ifdef}|{_else}|{_endif}|{_macro}|{_endm}|{_expand}|{_export}|{_include}|{_compute}|{_undef}|{_repeat}|{_while})
_kword1 ({_numvar}|{_strvar}|{_macvar}|{_defined}|{_rvalue})

_logand (\&\&)
_logor (\|\|)
_op1char ([\=\,\(\)\+\*\%\/\-\!\|\^\&\>\<\~\{\}\[\:\]])
_opcode ({_logand}|{_logor}|{_op1char})

_lnamewrap (\{)
_rnamewrap (\})

/*_pstring (##|[^#|\n])*#*/
/*_qstring \"(\"\"|[^\"|\n])*\"*/
_pstring \#\@((\#\#)|[^\#\n])*\#
bad_pstring \#\@((\#\#)|[^\#\n])*/\n
/*bad_pstring \#\@(((\#\#)|[^\n])*)/\n*/
_qstring \"((\"\")|[^\"\n])*\"
bad_qstring \"((\"\")|[^\"\n])*/\n

_elem ({wspace}|{xnumber}|{dnumber}|{_format}|{_keyword}|{_kword1}|{_opcode})
_trash ([^{_elem}])

%x NAMERESOLVE
%x XNAMERESOLVE
%x INMACRODEF
%x TOKENIZE
%x MPCOMMENT
	/*%x MPCSTRING*/
%s EATALL

%% 


<INITIAL,NAMERESOLVE,INMACRODEF,TOKENIZE,MPCOMMENT,EATALL>{
(\r) {}
}

<INMACRODEF>{
{mpline}{_macro} {
	uSetError(UERR_SYNTAX_BMACRO, NULL); //nested macro definition
}
{mpline}{_endm} { 
	BEGIN(TOKENIZE); 
	return MPMACROEND; 
}
}

	/* For speed, some simple conditions in a NOEXPAND section are handled right here */
<EATALL>{
{mpline}{_setstr}.* {
	/*string operators: gobble it up*/
}
{mpline}{composite}{opt_wspace}[=\[].* {
	/*macro[] call or numeric assignment: gobble it up*/
}
{mpline}{_expand}{composite}{opt_wspace}\[.* {
	/* macro[] call or numeric assignment: gobble it up */
}
{mpline}({_set}|{_compute}|{_include}|{_export}).* {
	/*macro[] call or numeric assignment: gobble it up*/
}
{mpline}{_undef}.* {
	/*Undefine operators: gobble it up*/
}
}



<TOKENIZE>{
{_qstring} { return uLexQStringLiteral(); }
{bad_qstring} { return uLexQStringLiteral(); }
{_pstring} { return uLexStringLiteral(); }
{bad_pstring} { return uLexStringLiteral(); }
(\&\&) {return MPLOGAND;}
(\|\|) {return MPLOGOR;}
(\=\=) {return MPEQ;}
(\!\=) {return MPNE;}
(\>\=) {return MPGE;}
(\<\=) {return MPLE;}
(\<\<) {return MPLEFTSHIFT;}
(\>\>) {return MPRIGHTSHIFT;}
[\=\,\(\)\+\*\%\/\-\!\|\^\&\>\<\~\{\}\[\:\]] {return yytext[0];}
{wspace} ;
\n {
     return MPEOL;
   }
\;	{
		BEGIN(MPCOMMENT);
	}
}


<MPCOMMENT>{
.*  {
		//nothing: gobble characters until EOL
	}
\n	{
		BEGIN(TOKENIZE);
		return MPEOL;
	}  
}

<TOKENIZE,NAMERESOLVE,XNAMERESOLVE>{
{_format} {strcpy(yylval.format, yytext); return MPFORMAT;}
}


<TOKENIZE>{
{_set} {
  return MPSET;
}
{_setstr} {
  return MPSETSTR;
}
{_repeat} {
	return MPREPEAT;
}
{_while} {
 return MPWHILE;
}
{_for} {
	return MPFOR;
}
{_end} {
 return MPEND;
}
{_if} {  
  return MPIF;
}
{_ifdef} {
	return MPIFDEF;
}
{_else} {
  return MPELSE;
}
{_macro} {
	return MPMACRODEF;
}
{_endm} {
	return MPMACROEND;
}
{_expand} {
	return MPMACROEXPAND;
}
{_export} {
	return MPEXPORT;
}
{_include} {
	return MPINCLUDE;
}
{_compute} {
	return MPCOMPUTE;
}
{_undef} {
	return MPUNDEF;
}
{_numvar} {
	return UATTR_UVAR;
}
{_strvar} {
	return UATTR_STRING;
}
{_macvar} {
	return UATTR_UMACRO;
}
Push {
	return PUSH;
}
Pop {
	return POP;
}
Save {
	return MPSAVE;
}
Restore {
	return MPRESTORE;
}
}



<INITIAL,EATALL>{mpline} {
/*	BEGIN(TOKENIZE);
	uStartLine();
*/
	BEGIN(TOKENIZE);
}


<INITIAL>{
^. {
	//uErrPrint(0); //We just made it through the newline
	if(!uStartLine()) {
		REJECT;
	}
}
}


<INITIAL>{
#mp{_lnamewrap}{opt_wspace}{_format} {
	strcpy(yylval.format, strchr(yytext+4, '%')); //skip "#mp{"
	BEGIN(XNAMERESOLVE);
	return MPTLIFFORMAT;
}
#mp{_format} {
	strcpy(yylval.format, yytext+3); //skip "#mp"
	BEGIN(NAMERESOLVE);
	return MPTLIFFORMAT;
}

\n {
    if(!uStartLine()) 
    {
    	uSetAutoLine();
    	ECHO;
    }
}
}


<TOKENIZE,NAMERESOLVE,XNAMERESOLVE>{
{_defined} {return MPISDEFINED;}
{_rvalue} {return MPISRVALUE;}
}

<TOKENIZE,NAMERESOLVE,XNAMERESOLVE>{
{identifier} {
	yylval.name = mx_strdup(yytext); //AK:NEW
	return UNAME;
}
}


<TOKENIZE,NAMERESOLVE,XNAMERESOLVE>{
\#([0-9]{1,3})\# {
	//Check first if we are within a macro expansion
	if(!inmacro()) {
		REJECT;
	}
	else {
		return uLexFormArg();
	}
}
\#{identifier}\# {
	//Check first if we are within a macro expansion
	if(!inmacro()) {
		REJECT;
	}
	else {
		return uLexFormVarArg();
	}
}
}

<TOKENIZE>{
{dnumber} {return uLexDecimal();}
{xnumber} {return uLexHex();}
}


	/* Here go various trash eaters */

<EATALL,INMACRODEF>[^\n]|\n  {  
}


<TOKENIZE>{_trash} { //catch-all case: syntax error: unknown token
	uSetError(UERR_LEX_UNKNOWN, yytext);
}

<XNAMERESOLVE>{
[ \t] {
}
{_rnamewrap} {
	BEGIN(INITIAL);
	return MPEOTLIF;
}
\n {
	char terminator = yytext[0];
	int resumeLine = yylineno - (terminator == '\n');
	yyless(0);
	/* Flex 2.5.4 leaves yylineno advanced; newer Flex rewinds it. */
	yylineno = resumeLine;
	yytext[0] = terminator;
	yytext[1] = 0;
	BEGIN(INITIAL);
	return MPEOTLIF;
}
. {
	return yytext[0];
}
}

<NAMERESOLVE>(.|\n) { //anything which is not a name or a format
	char terminator = yytext[0];
	int resumeLine = yylineno - (terminator == '\n');
	yyless(0);
	/* Flex 2.5.4 leaves yylineno advanced; newer Flex rewinds it. */
	yylineno = resumeLine;
	yytext[0] = terminator;
	yytext[1] = 0;
	BEGIN(INITIAL);
	return MPEOTLIF;
}

%%



#include "uscan_flex.inc"
