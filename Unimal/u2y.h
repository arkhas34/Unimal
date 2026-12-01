
/* A Bison parser, made by GNU Bison 2.4.1.  */

/* Skeleton interface for Bison's Yacc-like parsers in C
   
      Copyright (C) 1984, 1989, 1990, 2000, 2001, 2002, 2003, 2004, 2005, 2006
   Free Software Foundation, Inc.
   
   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.
   
   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.
   
   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <http://www.gnu.org/licenses/>.  */

/* As a special exception, you may create a larger work that contains
   part or all of the Bison parser skeleton and distribute that work
   under terms of your choice, so long as that work isn't itself a
   parser generator using the skeleton or a modified version thereof
   as a parser skeleton.  Alternatively, if you modify or redistribute
   the parser skeleton itself, you may (at your option) remove this
   special exception, which will cause the skeleton and the resulting
   Bison output files to be licensed under the GNU General Public
   License without this special exception.
   
   This special exception was added by the Free Software Foundation in
   version 2.2 of Bison.  */


/* Tokens.  */
#ifndef YYTOKENTYPE
# define YYTOKENTYPE
   /* Put the tokens into the symbol table, so that GDB and other debuggers
      know about them.  */
   enum yytokentype {
     MPEOL = 258,
     MPSET = 259,
     MPSETSTR = 260,
     MPMACROEXPAND = 261,
     MPREPEAT = 262,
     MPWHILE = 263,
     MPFOR = 264,
     MPIF = 265,
     MPIFDEF = 266,
     MPELSE = 267,
     MPEND = 268,
     MPMACRODEF = 269,
     MPMACROEND = 270,
     MPEXPORT = 271,
     MPINCLUDE = 272,
     MPUNDEF = 273,
     MPCOMPUTE = 274,
     MPSAVE = 275,
     MPRESTORE = 276,
     PUSH = 277,
     POP = 278,
     MPEQ = 279,
     MPNE = 280,
     MPGE = 281,
     MPLE = 282,
     MPLOGAND = 283,
     MPLOGOR = 284,
     MPLEFTSHIFT = 285,
     MPRIGHTSHIFT = 286,
     MPFORMAT = 287,
     MPTLIFFORMAT = 288,
     MPEOTLIF = 289,
     UNAME = 290,
     STRING_LITERAL = 291,
     FORMARG_STRING = 292,
     NUMBER = 293,
     FORMARG_NUMBER = 294,
     UATTR_UVAR = 295,
     UATTR_UMACRO = 296,
     UATTR_STRING = 297,
     MPISRVALUE = 298,
     MPISDEFINED = 299
   };
#endif



#if ! defined YYSTYPE && ! defined YYSTYPE_IS_DECLARED
typedef union YYSTYPE
{

/* Line 1676 of yacc.c  */
#line 25 "u2y.y"

	int32_t val;
	char *strval;
	int id;
	int attr;
	char format[MAXFORMATLEN];
	char *name; //cannot be const * - must be freed
    arg_t *formarg;
    name_t *uname;
    void *tlif;



/* Line 1676 of yacc.c  */
#line 110 "u2y.h"
} YYSTYPE;
# define YYSTYPE_IS_TRIVIAL 1
# define yystype YYSTYPE /* obsolescent; will be withdrawn */
# define YYSTYPE_IS_DECLARED 1
#endif

extern YYSTYPE yylval;


