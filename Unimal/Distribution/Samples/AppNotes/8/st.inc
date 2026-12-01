#MP Setstr _DOT_          = "."
#MP Setstr _STAR_         = "*"
#MP Setstr _EXLAMATION_   = "!"
#MP Setstr _SPACE_        = " "
#MP Setstr _LPAREN_       = "("
#MP Setstr _RPAREN_       = ")"
#MP Setstr _COLON_       = ":"
#MP Setstr _MINUS_       = "-"
#MP Setstr _PLUS_       = "+"
#MP Setstr _SLASH_       = "/"
#MP Setstr _PERCENT_       = "%"
#MP Setstr _GT_SIGN_       = ">"
#MP Setstr _EQ_SIGN_       = "="
#MP Setstr _LT_SIGN_       = "<"
#MP ; ---------------- non-ascii --------------------
#MP ; -- special --
#MP Setstr _RIGHT_ARROW_ [0x07]
#MP Setstr _DOWN_ARROW_ [0x06]
#MP Setstr _UP_ARROW_ [0x05]
#MP Setstr _CROSSED_ [0xF7]
#MP ; -- Greek and math --
#MP Setstr _DELTA_ [0x15]
#MP Setstr _theta_ = [0x16]
#MP Setstr _sqroot_ = [254] ;a decimal for a change
#MP ; -- Western European --
#MP Setstr _E_ACUTE_ [0x90]
#MP Setstr _e_ACUTE_ [0x82]
#MP Setstr _C_CEDILLA_ [0x80]
#MP Setstr _N_TILDE_ [0x9C]
#MP ; -- Kana -- (Names from Romaji Hepburn system)
#MP Setstr _A_ [0xB1]
#MP Setstr _I_ [0xB2]
#MP Setstr _U_ [0xB3]
#MP Setstr _E_ [0xB4]
#MP Setstr _O_ [0xB5]
#MP Setstr _KA_ [0xB6]
#MP Setstr _KI_ [0xB7]
#MP Setstr _KU_ [0xB8]
#MP Setstr _KE_ [0xB9]
#MP Setstr _KO_ [0xBA]
#MP Setstr _SA_ [0xBB]
#MP Setstr _SHI_ [0xBC]
#MP Setstr _SU_ [0xBD]
#MP Setstr _SE_ [0xBE]
#MP Setstr _SO_ [0xBF]
#MP Setstr _TA_ [0xC0]
#MP Setstr _CHI_ [0xC1]
#MP Setstr _TSU_ [0xC2]
#MP Setstr _TE_ [0xC3]
#MP Setstr _TO_ [0xC4]
#MP Setstr _NA_ [0xC5]
#MP Setstr _NI_ [0xC6]
#MP Setstr _NU_ [0xC7]
#MP Setstr _NE_ [0xC8]
#MP Setstr _NO_ [0xC9]
#MP Setstr _HA_ [0xCA]
#MP Setstr _HI_ [0xCB]
#MP Setstr _FU_ [0xCC]
#MP Setstr _HE_ [0xCD]
#MP Setstr _HO_ [0xCE]
#MP Setstr _MA_ [0xCF]
#MP Setstr _MI_ [0xD0]
#MP Setstr _MU_ [0xD1]
#MP Setstr _ME_ [0xD2]
#MP Setstr _MO_ [0xD3]
#MP Setstr _YA_ [0xD4]
#MP Setstr _YU_ [0xD5]
#MP Setstr _YO_ [0xD6]
#MP Setstr _RA_ [0xD7]
#MP Setstr _RI_ [0xD8]
#MP Setstr _RU_ [0xD9]
#MP Setstr _RE_ [0xDA]
#MP Setstr _RO_ [0xDB]
#MP Setstr _WA_ [0xDC]
#MP Setstr _WO_ [0xA6]
#MP Setstr _N_ [0xDD]
#MP Setstr _A_SMALL_ [0xA7]
#MP Setstr _I_SMALL_ [0xA8]
#MP Setstr _U_SMALL_ [0xA9]
#MP Setstr _E_SMALL_ [0xAA]
#MP Setstr _O_SMALL_ [0xAB]
#MP Setstr _YA_SMALL_ [0xAC]
#MP Setstr _YU_SMALL_ [0xAD]
#MP Setstr _YO_SMALL_ [0xAE]
#MP Setstr _TSU_SMALL_ [0xAF]
#MP Setstr _VOICED_ [0xDE]
#MP Setstr _SEMI_VOICED_ [0xDF]
#MP Setstr _PROLONGED_ [0xB0]
#MP ;Romaji Hepburn system to Japanese system translation
#MP Setstr _SI_ _SHI_
#MP Setstr _TI_ _CHI_
#MP Setstr _TU_ _TSU_
#MP Setstr _TU_SMALL_ _TSU_SMALL_
#MP Setstr _HU_ _FU_
                      #MP
#MP ;------------------ end non-ascii ----------------------
                      #MP
#MP LETTER_%s_DOT_    =0x2E
#MP LETTER_%s_STAR_   =0x2A
#MP LETTER_%s_EXLAMATION_ =0x21
#MP LETTER_%s_SPACE_ =0x20
#MP LETTER_%s_LPAREN_ =0x28
#MP LETTER_%s_RPAREN_ =0x29
#MP LETTER_%s_COLON_ =0x3A
#MP LETTER_%s_MINUS_ =0x2D
#MP LETTER_%s_PLUS_ =0x2B
#MP LETTER_%s_SLASH_ =0x2F
#MP LETTER_%s_PERCENT_ =0x25
#MP LETTER_%s_GT_SIGN_ =0x3E
#MP LETTER_%s_EQ_SIGN_ =0x3D
#MP LETTER_%s_LT_SIGN_ =0x3C
#MP LETTER_%s_sqroot_ = 254 ;a decimal for a change
                      #MP
#MP LETTER_%s_RIGHT_ARROW_	=0x07
#MP LETTER_%s_DOWN_ARROW_	=0x06
#MP LETTER_%s_UP_ARROW_	=0x05
#MP LETTER_%s_DELTA_	=0x15
#MP LETTER_%s_CROSSED_	=0xF7
#MP LETTER_%s_E_ACUTE_	=0x90
#MP LETTER_%s_e_ACUTE_	=0x82
#MP LETTER_%s_C_CEDILLA_	=0x80
#MP LETTER_%s_N_TILDE_	=0x9C
                      #MP
#MP LETTER__    =0x5F
#MP LETTER_%s_A_=0xB1
#MP LETTER_%s_I_=0xB2
#MP LETTER_%s_U_=0xB3
#MP LETTER_%s_E_=0xB4
#MP LETTER_%s_O_=0xB5
#MP LETTER_%s_KA_=0xB6
#MP LETTER_%s_KI_=0xB7
#MP LETTER_%s_KU_=0xB8
#MP LETTER_%s_KE_=0xB9
#MP LETTER_%s_KO_=0xBA
#MP LETTER_%s_SA_=0xBB
#MP LETTER_%s_SHI_=0xBC
#MP LETTER_%s_SU_=0xBD
#MP LETTER_%s_SE_=0xBE
#MP LETTER_%s_SO_=0xBF
#MP LETTER_%s_TA_=0xC0
#MP LETTER_%s_CHI_=0xC1
#MP LETTER_%s_TSU_=0xC2
#MP LETTER_%s_TE_=0xC3
#MP LETTER_%s_TO_=0xC4
#MP LETTER_%s_NA_=0xC5
#MP LETTER_%s_NI_=0xC6
#MP LETTER_%s_NU_=0xC7
#MP LETTER_%s_NE_=0xC8
#MP LETTER_%s_NO_=0xC9
#MP LETTER_%s_HA_=0xCA
#MP LETTER_%s_HI_=0xCB
#MP LETTER_%s_FU_=0xCC
#MP LETTER_%s_HE_=0xCD
#MP LETTER_%s_HO_=0xCE
#MP LETTER_%s_MA_=0xCF
#MP LETTER_%s_MI_=0xD0
#MP LETTER_%s_MU_=0xD1
#MP LETTER_%s_ME_=0xD2
#MP LETTER_%s_MO_=0xD3
#MP LETTER_%s_YA_=0xD4
#MP LETTER_%s_YU_=0xD5
#MP LETTER_%s_YO_=0xD6
#MP LETTER_%s_RA_=0xD7
#MP LETTER_%s_RI_=0xD8
#MP LETTER_%s_RU_=0xD9
#MP LETTER_%s_RE_=0xDA
#MP LETTER_%s_RO_=0xDB
#MP LETTER_%s_WA_=0xDC
#MP LETTER_%s_WO_=0xA6
#MP LETTER_%s_N_=0xDD
#MP LETTER_%s_A_SMALL_=0xA7
#MP LETTER_%s_I_SMALL_=0xA8
#MP LETTER_%s_U_SMALL_=0xA9
#MP LETTER_%s_E_SMALL_=0xAA
#MP LETTER_%s_O_SMALL_=0xAB
#MP LETTER_%s_YA_SMALL_=0xAC
#MP LETTER_%s_YU_SMALL_=0xAD
#MP LETTER_%s_YO_SMALL_=0xAE
#MP LETTER_%s_TSU_SMALL_=0xAF
#MP LETTER_%s_VOICED_=0xDE
#MP LETTER_%s_SEMI_VOICED_=0xDF
#MP LETTER_%s_PROLONGED_=0xB0
                      #MP
#MP LETTER_0 = 0x30
#MP LETTER_1 = 0x31
#MP LETTER_2 = 0x32
#MP LETTER_3 = 0x33
#MP LETTER_4 = 0x34
#MP LETTER_5 = 0x35
#MP LETTER_6 = 0x36
#MP LETTER_7 = 0x37
#MP LETTER_8 = 0x38
#MP LETTER_9 = 0x39
#MP LETTER_A = 0x41
#MP LETTER_a = 0x61
#MP LETTER_B = 0x42
#MP LETTER_b = 0x62
#MP LETTER_C = 0x43
#MP LETTER_c = 0x63
#MP LETTER_D = 0x44
#MP LETTER_d = 0x64
#MP LETTER_E = 0x45
#MP LETTER_e = 0x65
#MP LETTER_F = 0x46
#MP LETTER_f = 0x66
#MP LETTER_G = 0x47
#MP LETTER_g = 0x67
#MP LETTER_H = 0x48
#MP LETTER_h = 0x68
#MP LETTER_I = 0x49
#MP LETTER_i = 0x69
#MP LETTER_J = 0x4A
#MP LETTER_j = 0x6A
#MP LETTER_K = 0x4B
#MP LETTER_k = 0x6B
#MP LETTER_L = 0x4C
#MP LETTER_l = 0x6C
#MP LETTER_M = 0x4D
#MP LETTER_m = 0x6D
#MP LETTER_N = 0x4E
#MP LETTER_n = 0x6E
#MP LETTER_O = 0x4F
#MP LETTER_o = 0x6F
#MP LETTER_P = 0x50
#MP LETTER_p = 0x70
#MP LETTER_Q = 0x51
#MP LETTER_q = 0x71
#MP LETTER_R = 0x52
#MP LETTER_r = 0x72
#MP LETTER_S = 0x53
#MP LETTER_s = 0x73
#MP LETTER_T = 0x54
#MP LETTER_t = 0x74
#MP LETTER_U = 0x55
#MP LETTER_u = 0x75
#MP LETTER_V = 0x56
#MP LETTER_v = 0x76
#MP LETTER_W = 0x57
#MP LETTER_w = 0x77
#MP LETTER_X = 0x58
#MP LETTER_x = 0x78
#MP LETTER_Y = 0x59
#MP LETTER_y = 0x79
#MP LETTER_Z = 0x5A
#MP LETTER_z = 0x7A
