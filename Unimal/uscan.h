/* Flex scanner operations used by the Unimal front end. */
#ifndef UNIMAL_SCAN_H
#define UNIMAL_SCAN_H
#include <stdio.h>

extern FILE *yyin, *yyout;
extern char yytext[];
extern int yyleng, yylineno;
void yyoutput(int ch);
long uScanPosition(void);
void uScanStart(FILE *file, int line);
void uScanMode(int defining, int skipping);
#endif
