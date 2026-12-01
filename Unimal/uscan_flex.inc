/* Included at the end of the Flex translation unit. */
/* Source and include files are opened in binary mode. Supply a final
   newline for an unterminated line, as the PARGEN scanner did. */
static int lastInput = '\n';
static int finalNewline;

static int uScanRead(char *buf)
{
    int ch = fgetc(yyin);
    if (ch == EOF) {
        if (ferror(yyin))
            uSetError(UERR_READ_INPUT, uCurrentFileName());
        if (lastInput == '\n')
            return 0;
        ch = '\n';
        finalNewline = 1;
    }
    lastInput = ch;
    buf[0] = (char)ch;
    return 1;
}

static void uScanEcho(void)
{
    int i;
    for (i = 0; i < yyleng; ++i)
        yyoutput((unsigned char)yytext[i]);
}

long uScanPosition(void)
{
    long physical = ftell(yyin);
    /* Flex may retain trailing context even with single-character refills.
       Skip the two sentinel bytes. Only real unread bytes affect ftell. */
    long unread = yy_n_chars - (yy_c_buf_p - YY_CURRENT_BUFFER->yy_ch_buf);
    if (finalNewline && unread > 0)
        --unread;
    if (unread < 0 || physical < unread)
        uSetError(UERR_READ_INPUT, uCurrentFileName());
    return physical - unread;
}

void uScanStart(FILE *file, int line)
{
    yyrestart(file);
    yy_set_bol(1);
    yylineno = line;
    lastInput = '\n';
    finalNewline = 0;
}

void uScanMode(int defining, int skipping)
{
    if (defining) BEGIN(INMACRODEF);
    else if (skipping) BEGIN(EATALL);
    else BEGIN(INITIAL);
}
