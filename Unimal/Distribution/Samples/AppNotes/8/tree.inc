#MP Lindex = 0 ;String index
#MP ;Manually put in the empty string
#MP Tindex = 0
#MP TINDEX_ = 0
                #MP
#MP Macro AddSuffix ;[string]
#MP If !Defined( TINDEX_%s#1#  )
#MP     Setstr Remainder = {uSubstr, #1#, 1, Ustrlen(#1#)}
#MP     If Ustrlen(Remainder) != 0
#MP         AddSuffix[{%sRemainder}]
#MP         Setstr Remainder = {uSubstr, #1#, 1, Ustrlen(#1#)}
#MP     Endif
#MP     PARENT_%dTindex = TINDEX_%sRemainder
#MP     Setstr PARENT_%dTindex = Remainder ;for generating the comments only
#MP     Setstr let = {uSubstr, #1#, 0, 1}
#MP     Setstr NODELETTER_%dTindex = let
#MP     NODELETTER_%dTindex = LETTER_%slet
#MP     TINDEX_%s#1# = Tindex
#MP     Tindex = Tindex + 1
#MP Endif
#MP Endm
                #MP
                #MP
#MP Macro AddString ;(string)
#MP AddSuffix(#1#)
#MP LINDEX_%dLindex = TINDEX_%s#1#
#MP Setstr LINDEX_%dLindex = #1# ;for generated comments
#MP Lindex = Lindex+1
#MP Endm
