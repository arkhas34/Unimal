#MP If 0 ;Comment
    This is a sample implementation of the uAutoLine macro for C/C++
    as the target language.

    The macro is automatically expanded (if at all defined)
    every time the first target language line is output after
    a Unimal statement or a Unimal in-the-file error message.

    This macro can be anything you want it to be but the
    immediate motivation is to keep track of the file/line numbers,
    such as to produce #line directives for the C compiler.

    The implementation takes advantage of built-in "automatic" macro
    parameters (variables):
    * uAutoLine (number)
    * uAutoLine (string)
    * uAutoLineOut (number)
    * uAutoLineOut (string)
    They can also be used outside this specially named macro and
    behave as follows:

    uAutoLine (number) is the number of the current line in the current
        source file. Within an automatic expansion of the macro uAutoLine
        it is frozen at the next line's number.
    uAutoLine (string) is the name of the current current source file.
        Within an automatic expansion of the macro uAutoLine it is frozen
        at the next line's file (That is, it works consistently, say, with
        Include statements or macro expansions.)
    uAutoLineOut (number) is the number of the current line in the current
        output file. It is initialized to a 1 on every Export (x) or Export Pop
        statement and is incremented consistently. It is up to the user to keep
        track of setting it to the correct initial value when tracking line
        numbers if using Export (1) or Export Pop statements.
    uAutoLineOut (string) is the name of the current output file or
        <stdout> if so specified (or before the first Export statement).

    The string parameters contain the file names as passed to Unimal, not
    (necessarily) fully qualified names. This may change in the future.

    If you need to convert backslashes in the (Windows) filenames to double
    backslashes, you have to do it yourself. You may want to have a separate
    macro for that.

    The simple implementation in this file relies on a string option,
    uAutoLineOption is a string determining which flavor of
    auto-expansion is run. Valid values are
    "None" - no visible expansion, should be default
    "Infile" - printing #line pointing to a Unimal source
    "Outfile" - printing #line pointing to a preprocessed file

    uAutoLine macro simply expands uAutoLine%suAutoLineOption.
#MP Endif  ;Comment
#MP
#MP Macro uAutoLineNone
#MP Endm
#MP
#MP
#MP Macro uAutoLineOutfile
#MP temp = uAutoLineOut + 1
#line #mp%utemp "#mp%suAutoLineOut"
#MP Endm
#MP
#MP
#MP Macro uAutoLineInfile
#line #mp%uuAutoLine "#mp%suAutoLine"
#MP Endm
#MP
#MP
#MP Macro uAutoLine
#MP     Expand uAutoLine%suAutoLineOption()
#MP Endm
#MP
#MP
#MP Setstr uAutoLineOption = "None" ;default