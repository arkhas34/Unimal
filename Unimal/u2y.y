/** \file Unimal 2.1 grammar generator

   (C) 2005-2007 MacroExpressions.com 

NOTE:
From Revision 23 on, there is one (1) warning. 
It is intentional: works as intended.
Introduced for C-style string concatenation

   Version control:
	$Date: 2026/11/27 $
	$Change: 275 $
	$Revision: #30 $
*/

%{
  #include <stdio.h>
  #include <string.h>
  #include "mxmem.h"
  int yylex(void);
  static void yyerror(const char *message);
  #include "unimal.h"
%}

%union {
	int32_t val;
	char *strval;
	int id;
	int attr;
	char format[MAXFORMATLEN];
	char *name; //cannot be const * - must be freed
    arg_t *formarg;
    name_t *uname;
    void *tlif;
}


//Unimal top-level syntax
%token <id> MPEOL

//Unimal opertors tokens
%token <id> MPSET
%token <id> MPSETSTR
%token <id> MPMACROEXPAND
%token <id> MPREPEAT
%token <id> MPWHILE
%token <id> MPFOR
%token <id> MPIF
%token <id> MPIFDEF
%token <id> MPELSE
%token <id> MPEND
%token <id> MPMACRODEF
%token <id> MPMACROEND
%token <id> MPEXPORT
%token <id> MPINCLUDE
%token <id> MPUNDEF
%token <id> MPCOMPUTE
%token <id> MPSAVE
%token <id> MPRESTORE


%token <id> PUSH
%token <id> POP

%nonassoc <id> MPEQ
%nonassoc <id> MPNE
%nonassoc <id> MPGE
%nonassoc <id> MPLE
%nonassoc <id> '<' '>'

%left <id> '+' '-' '*' '/' '%'
%right <id> '!' '~'
%left <id> MPLOGOR MPLOGAND
%token <id> MPLEFTSHIFT MPRIGHTSHIFT
%token <id> '='

//Unimal target language interface tokens
%token <format> MPFORMAT		//common format token
%token <format> MPTLIFFORMAT //composite glue or start of target language interface with any valid format
%token <id> MPEOTLIF		//end of taget language interface

//Unimal data tokens
%token <name> UNAME //custodial; see u2l.l
%token <strval> STRING_LITERAL
%token <strval> FORMARG_STRING //non-custodial
%token <val> NUMBER
%token <val> FORMARG_NUMBER

//Unimal data attribute tokens
%token <attr> UATTR_UVAR
%token <attr>UATTR_UMACRO
%token <attr>UATTR_STRING

%token <id> MPISRVALUE
%token <id> MPISDEFINED
// Stubs
//%left <id> STUB_STROP3L
//%token STUB_STROP3R

//----------------- non-terminals --------------------
%type <id> list
%type <id> goodstat
%type <id> statement
%type <id> mpvalue
//%type <id> goodstat
//%type <id> statement
%type <id> set
%type <id> eq_opt
%type <attr> uattriblist uattrib attribs

%type <strval> string_expression extended_string_expression string_eval
%type <strval> multiref_string setstr_arg

%type <name> multiref mpid ifdef_expression
%type <attr> invalid_ifdef_expression
%type <name> macro_name mpfunc 
%type <val> if_expression

%type <val> multiref_numeric numeric_expression extended_numeric_expression
%type <val> bitwise_expression
%type <val> additive_expression arithmetic_expression
%type <val> multiplicative_expression unary_expression unary_operand
%type <val> comparison_operand  
%type <val> rvalarg

%type <val> primary_expression shift_expression shift_operand
%type <val> multiplicative_operand additive_operand
%type <val> bitwise_unary_expression
%type <val> and_operand and_expression exclusive_or_operand exclusive_or_expression
%type <val> inclusive_or_operand inclusive_or_expression
%type <val> logical_unary_expression logical_not logical_and_right_operand
%type <val> relational_expression logical_and_operand logical_and_expression
%type <val> logical_or_operand logical_or_expression logical_expresion logical_builtin

%type <strval> name_suffix
%type <val> argument_list
%type <val> argument

%%

list:  /* empty */ {}
	 |	list goodstat
	 | list mpvalue //target language interface
   ;
    

goodstat
	: statement MPEOL {mpEOL();} //statement ends at end-of-line, ...
	| error MPEOL {yyerrok; uLangEolErr();} //... whether with or without an error
	| non_empty_statement error MPEOL {yyerrok; uMarkStatement(); uLangEolErr();} //... whether with or without an error
	| error MPEOTLIF {yyerrok; uTlifErr();}			//target language interface ...
	| MPTLIFFORMAT error MPEOTLIF {yyerrok; uTlifErr();}	//...error scenarios
	;
	
/* GENERAL NOTE:
Block-starting operators - Ifdef, If, For - must not cause syntax errors if the argument
type is incorrect. Otherwise, if occurred in a NOEXPAND section, will cause a loss of 
block start and everything will fall apart. Hence our dance with if_expression and 
ifdef_expression
*/

	
//Model of Unimal statements
statement 
	: /*empty*/ {uMarkStatement();}
	| non_empty_statement {uMarkStatement();}
	;
	
non_empty_statement	
	: MPUNDEF mpid attribs {uUndefine($2, $3); mx_free($2);} 
	//multiref's custody is NOT re-assigned by uSet
    | set multiref eq_opt extended_numeric_expression { uSet($2, &$4, UATTRIB_UVAR); mx_free($2); }
    | multiref '=' extended_numeric_expression { uSet($1, &$3, UATTRIB_UVAR); mx_free($1); }
	//extended_string_expression's custody IS re-assigned by uSet
    | MPSETSTR multiref eq_opt setstr_arg { uSet($2, $4, UATTRIB_USTRING); mx_free($2); }
    //uFor takes the custody of a non-NULL ifdef_expression - or frees it; all via uSet
	| MPFOR ifdef_expression '=' if_expression ',' if_expression { uFor($2, $4, $6); }
	| MPIF if_expression { uIf($2); }
	| MPIFDEF ifdef_expression attribs { uIfdef($2, $3); mx_free($2); }
	| MPELSE { uElse(); }
    | MPEND { uEnd(); }
    | MPREPEAT { uRepeat(); }
    | MPWHILE extended_numeric_expression { uWhile($2); }
	| MPMACROEXPAND macro_name '(' argument_list ')' { uExpand($2, $4, 1); mx_free($2); }
	| MPMACROEXPAND macro_name '[' argument_list ']' { uExpand($2, $4, 0); mx_free($2); }
	//| MPMACROEXPAND macro_name ':' argument_list { uExpand($2, $4); }
	| MPMACROEXPAND macro_name { uExpand($2, 0, 1); mx_free($2); }
	| macro_name '(' argument_list ')' { uExpand($1, $3, 1); mx_free($1); }
	| macro_name '[' argument_list ']' { uExpand($1, $3, 0); mx_free($1); }
	| macro_name { uExpand($1, 0, 1); mx_free($1); }
    //uMacro Xfers custody of UNAME
    | MPMACRODEF UNAME { uMacro($2); /*mx_free($2);*/ }
    | MPMACROEND { uEndm(); }
    //uExport Xfers custody of extended_string_expression
    | MPEXPORT '(' extended_numeric_expression ')' extended_string_expression { uExport($3, $5); }
    | MPEXPORT PUSH { uExportPush(); }
    | MPEXPORT POP { uExportPop(); }
    //uInclude Xfers custody of extended_string_expression
    | MPINCLUDE extended_string_expression { uInclude($2); }
    | MPSAVE multiref {uSave($2); mx_free($2);}
    | MPRESTORE multiref {uRestore($2, UATTRIB_UVAR|UATTRIB_USTRING|UATTRIB_UMACRO); mx_free($2);}
    | MPRESTORE multiref '{' uattriblist '}' {uRestore($2, $4); mx_free($2);}
	;

eq_opt
	: /*empty*/ {}
	| '='
	;

set
	: MPSET
	| MPCOMPUTE
	;

attribs
	: /* nothing */ {$$ = UATTRIB_UVAR|UATTRIB_USTRING;} //default
	| '{' uattriblist '}' {$$=$2;}
	;

uattriblist
	: uattrib
	| uattriblist ',' uattrib { $$ |= $3;}
	;

uattrib
    : UATTR_UVAR {$$=UATTRIB_UVAR;}
    | UATTR_UMACRO {$$=UATTRIB_UMACRO;}
    | UATTR_STRING {$$=UATTRIB_USTRING;}
    ;

ifdef_expression //custodial
	: mpid //custodial
	| invalid_ifdef_expression {$$=uInvalidIfdef($1);} //NULL custodial
	;

invalid_ifdef_expression 
	: numeric_expression {$$=UATTRIB_UVAR;} 
	| string_expression {$$=UATTRIB_USTRING; mx_free($1); } 
	;

if_expression
	: extended_numeric_expression
	| string_expression {$$=uInvalidIf($1); mx_free($1); }
	;

mpfunc //custodial
	: macro_name //custody xfer
	;

macro_name //custodial
	: multiref //custody xfer
	| string_expression {$$=$1;} //custody xfer
	;

argument_list 
	: /*empty*/ {$$=0;}
	| argument {$$=$1;}
	| argument_list ',' argument {$$+=$3;}
	;

argument //uAddXxxArg Xfers custody
	: numeric_expression {$$ = uAddNumArg($1);}
	| string_expression {$$ = uAddStrArg($1);}
	| multiref {$$ = uAddNameArg($1); }
	| '[' extended_numeric_expression ':' extended_numeric_expression ']' {$$ = uAddArgs($2, $4);}
	;


//lvalue
multiref //custodial (see mpid)
	: mpid //custody transfer
	;
multiref_string //non-custodial
	: multiref { $$ = uAssertGetNameStr($1); mx_free($1);} //non-custodial
	;
multiref_numeric 
	: multiref { $$ = uAssertGetNameValue($1); mx_free($1);} 
	;

//rvalues
extended_numeric_expression 
	: numeric_expression 
	| multiref_numeric
	;


rvalarg
	: numeric_expression {$$=UATTRIB_UVAR;}
	| string_expression {$$=UATTRIB_USTRING; mx_free($1);}
	| multiref {$$=0; mx_free($1);}
	;


setstr_arg
	: extended_string_expression
	| setstr_arg '+' extended_string_expression {$$ = uCat($1, $3); }
	| setstr_arg extended_string_expression {$$ = uCat($1, $2); } //causes a warning
	;
	

extended_string_expression //custodial
    : string_expression 
    | multiref_string  {$$=mx_strdup($1);} //non-custodial pointer turned custodial
    ;


//NOTE: Since rvalues can be passed as arguments to macros, argument must know if it is an lvalue

//string rvalues
string_expression //custodial
	: string_eval    //custodial pointer
	| STRING_LITERAL //custodial pointer
	| FORMARG_STRING {$$=mx_strdup($1);} //non-custodial pointer turned custodial
	| '[' extended_numeric_expression ']' {$$=hex2str($2);} //custodial - see implementation
	;

//NOTE: Since rvalues can be passed as arguments to macros, argument must know if it is an lvalue

//string rvalues
	
//string_operand_list : string_operand string_op3_left string_operand | string_operand_list string_op3_left string_operand;
//string_arglist : /*empty*/ | string_arglist ',' string_operand;

string_eval
	: '{' argument_list '}' {$$ = uExecNullFunc($2); }
	;


//----------------- Re-do numeric types from scatch; see u2y-good3.y for previous ------------

// -------------- elementary operands ------------------------
primary_expression //must be an operand or a numeric expression itself
	: NUMBER
	| FORMARG_NUMBER
	| '(' extended_numeric_expression ')' {$$ = $2;}
	|  mpfunc '(' argument_list ')' {$$ = uExecFunc($1, $3); mx_free($1); }
	;

//------------------- arithmetic expressions -------------------------
unary_operand
	: primary_expression
	| multiref_numeric
	| unary_expression
	;

unary_expression
	: '+' unary_operand {$$=$2;}
	| '-' unary_operand {$$=-$2;}
	;

multiplicative_operand
	: unary_operand
	| multiplicative_expression
	;

multiplicative_expression
	: multiplicative_operand '*' unary_operand { $$ = uArithm_Mul($1, $3); }
	| multiplicative_operand '/' unary_operand { $$ = uArithm_Div($1, $3); }
	| multiplicative_operand '%' unary_operand { $$ = uArithm_Remainder($1, $3); }
	;

additive_operand
	: multiplicative_operand
	| additive_expression
	;

additive_expression
	: additive_operand '+' additive_operand { $$ = uArithm_Add($1, $3); }
	| additive_operand '-' additive_operand { $$ = uArithm_Sub($1, $3); }
	;

shift_operand
	: primary_expression
	| multiref_numeric
	;


shift_expression
	: shift_operand MPLEFTSHIFT shift_operand { $$ = uLeftShift($1, $3); }
	| shift_operand MPRIGHTSHIFT shift_operand { $$ = uRightShift($1, $3); }
	;
	
arithmetic_expression //must have at least one operand
	: unary_expression
	| multiplicative_expression
	| additive_expression
	| shift_expression
	;

//------------------- end arithmetic expressions -------------------------

//----------------------- bitwise expressions -------------------------
bitwise_unary_expression
	: primary_expression
	| multiref_numeric
	| '~' bitwise_unary_expression {$$ = ~$2;}
	;
	
and_operand
	: bitwise_unary_expression
	| and_expression
	;

and_expression
	: and_operand '&' bitwise_unary_expression  {$$ = ($1 & $3);}
	;

exclusive_or_operand
	: and_operand
	| exclusive_or_expression
	;

exclusive_or_expression
	: exclusive_or_operand '^' and_operand {$$ = ($1 ^ $3);}
	;

inclusive_or_operand
	: exclusive_or_operand
	| inclusive_or_expression
	;

inclusive_or_expression
	: inclusive_or_operand '|' exclusive_or_operand {$$ = ($1 | $3);}
	;

bitwise_expression //at least one operator must be there
	: '~' bitwise_unary_expression {$$=~$2;}
	| and_expression
	| exclusive_or_expression
	| inclusive_or_expression
	;

//----------------------- end bitwise expressions -------------------------

//------------------------- comparisons ---------------------------
comparison_operand 
	//: bitwise_expression
	: arithmetic_expression
	| primary_expression
	| multiref_numeric
	;

relational_expression
	: comparison_operand '<' comparison_operand {$$ = ($1<$3);}
	| comparison_operand '>' comparison_operand {$$ = ($1>$3);}
	| comparison_operand MPLE comparison_operand {$$ = ($1<=$3);}
	| comparison_operand MPGE comparison_operand {$$ = ($1>=$3);}
	| comparison_operand MPEQ comparison_operand {$$ = ($1==$3);}
	| comparison_operand MPNE comparison_operand {$$ = ($1!=$3);}
	;
//------------------------- end comparisons ---------------------------

//------------------------- boolean logic ------------------------
logical_not
	: '!' logical_unary_expression {$$=!$2;}
	;

logical_builtin
	: MPISRVALUE '(' rvalarg attribs ')' {$$= (($3 & $4)!=0);}
	| MPISDEFINED '(' ifdef_expression attribs ')' {$$=uIsDefined($3, $4); mx_free($3); }
	;

logical_unary_expression
	: primary_expression
	| multiref_numeric
	| logical_not
	| logical_builtin
	;

logical_and_right_operand
	: logical_unary_expression
	| relational_expression
	;

logical_and_operand
	: logical_and_right_operand
	| logical_and_expression
	;

logical_and_expression
	: logical_and_operand MPLOGAND logical_and_right_operand { $$ = (($1!=0) && ($3!=0)); }
	;

logical_or_operand
	: logical_and_operand
	| logical_or_expression
	;

logical_or_expression
	: logical_or_operand MPLOGOR logical_and_operand { $$ = (($1!=0) || ($3!=0)); }
	;

logical_expresion //at least one operator must be there
	: logical_not
	| relational_expression
	| logical_and_expression
	| logical_or_expression
	| logical_builtin
	;


//------------------------- end boolean logic ------------------------

//------------------------- put everything together -----------------

numeric_expression
	: logical_expresion
	| arithmetic_expression
	| bitwise_expression
	| primary_expression
	;

//------------------------- end put everything together -----------------


//-------------- target language interface -----------------

mpvalue
	: MPTLIFFORMAT mpid MPEOTLIF { uTlifName($1, $2); mx_free($2); }
	| MPTLIFFORMAT FORMARG_NUMBER MPEOTLIF { uTlifNumber($1, $2); }
	| MPTLIFFORMAT FORMARG_STRING MPEOTLIF { uTlifStr($1, $2); }
	;


//-------------- composite name ----------------------------
//NOTE: name_suffix MUST be produced on heap and returned as a custodial pointer!
//NOTE: when monkeying with syntax, ensure that ANY string pointer argument to name_suffix must be non-cutodial!
name_suffix //custodial: see implementation functions
	: MPFORMAT UNAME {$$ = uSuffixName($1, $2); mx_free($2); }
	| MPFORMAT FORMARG_NUMBER {$$ = uSuffixNumber($1, $2);}
	| MPFORMAT FORMARG_STRING {$$ = uSuffixStr($1, $2);}
	;

mpid //custodial
	: UNAME //custodial: see definition
	| name_suffix {$$ = $1;} //custodial: transfer custody
	| mpid name_suffix {$$ = uCat($1, $2);} //custodial: see implementation
	;
	

%%

/* The Flex scanner owns the current token text. */
#include "uscan.h"

static void yyerror(const char *message)
{
    const char *token;
    if (strcmp(message, YY_("memory exhausted")) == 0) {
        mx_memerr();
    }
    token = yytext;
    uSetError(UERR_SYNTAX_OP, token[0] == '\n' ? "<<EOL>>" : token);
}
