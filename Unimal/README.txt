Unimal 2.2 is the first public release of Unimal under the MIT license.
Unimal is a standalone language-independent preprocessor. See Documentation
for the manual and eight application notes. The examples and ready-to-run
executables are in Distribution. To install, put the executable for your
platform in a directory on your PATH.

Keep the Unimal, mx_inc and mx_lib directories next to one another. Run the
following commands from Unimal, which contains this README and the makefile.

Linux (GNU make and a C compiler)
  make unimal          Build from the supplied C files.
  make unimal-static   Optional; needs static C and math libraries.
  make check           Run the smoke tests with Python 3.
  make regress         Compare example and test0 output with the .ref files.

Windows
  Open Unimal.dsw in Visual C++ 6.0 and build the Win32 Release configuration,
  or run make win_unimal with GNU make and msdev on PATH.
  From PowerShell, test the result:
    .\check\Test-Unimal.ps1 .\Release\Unimal.exe
  To test the supplied executable instead:
    .\check\Test-Unimal.ps1 .\Distribution\bin\unimal.exe
  With GNU make and msdev available, make regress tests the Release build.

GNU make detects Windows from OS=Windows_NT. Set sys=win if needed.
In an individual example directory with a makefile, make log uses the
packaged binary by default. To test another executable, set the unimal
make variable to its full path. Each .log captures standard output. Several
examples deliberately emit diagnostics. The ref target updates references;
use log for verification.

Grammar maintenance
  u2l.c, u2y.c and u2y.h are supplied so an ordinary build needs neither
  generator. The release scanner and parser come from Flex 2.5.4 and Bison
  2.4.1. After editing u2l.l or u2y.y, run make regen on Linux or
  regenerate.cmd on Windows. For win_flex and win_bison, use
  regenerate.cmd winflexbison. Run the tests after regenerating.

  Regenerate the scanner, parser and token header together. The scanner
  uses the token numbers in u2y.h. Different generators can produce
  different-looking tables. Compare Unimal's output with the shipped .ref
  files. Bison reports one expected shift/reduce conflict associated with
  C-style string concatenation. If the grammar or generator changes, look
  at the conflicting rule and lookahead in u2y.output. The conflict count
  alone cannot tell you whether it is still the same conflict.

  A clean compile can hide a scanner error. For example, Flex versions
  differ in how yyless(0) handles yylineno when putting back a newline.
  The actions in u2l.l restore the line explicitly. A different symptom
  is skipped or repeated text after an include, macro return or loop
  rewind. In that case check uScanPosition() in uscan_flex.inc: ftell()
  includes bytes Flex has already read but Unimal has yet to consume.

  After regeneration, run make check against the rebuilt executable
  (or use the PowerShell command above). The resume test checks both the
  emitted text and uAutoLine with LF and CRLF input, with and without a
  final newline in the main and included files. Then run make regress
  against the existing references before considering any update to them.

  Earlier versions of Unimal used Bumble-Bee Alex and Ayacc. Other lex and 
  yacc implementations may also be usable. When changing parsers, compile 
  the scanner against the new parser’s token header and check the 
  string-concatenation conflict. When changing scanners, check
  uscan_flex.inc first: Unimal uses Flex’s buffer state to resume input 
  after includes, macro calls and loop iterations. The resume tests 
  exercise that behavior.

LICENSE covers the MacroExpressions code. The Bison skeleton notices and
special exception are in u2y.c and u2y.h.
