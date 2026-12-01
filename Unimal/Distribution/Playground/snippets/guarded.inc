#MP Ifdef %suAutoLine
#MP Else
#MP %suAutoLine = 0
blah blah
#MP Macro Baz
------ In Baz --------
#MP Endm
#MP Endif
#MP Ifdef i
#MP Macro One
------- 1 ---------
#MP Endm
#MP Else
#MP Macro One
------- 2 ---------
#MP Endm
#MP Endif

