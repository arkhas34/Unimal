# Microsoft Developer Studio Project File - Name="Unimal" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Console Application" 0x0103

CFG=Unimal - Win32 Debug
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "Unimal.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "Unimal.mak" CFG="Unimal - Win32 Debug"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "Unimal - Win32 Release" (based on "Win32 (x86) Console Application")
!MESSAGE "Unimal - Win32 Debug" (based on "Win32 (x86) Console Application")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName "Unimal"
# PROP Scc_LocalPath "."
CPP=cl.exe
RSC=rc.exe

!IF  "$(CFG)" == "Unimal - Win32 Release"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "Release"
# PROP BASE Intermediate_Dir "Release"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "Release"
# PROP Intermediate_Dir "Release"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_CONSOLE" /D "_MBCS" /YX /FD /c
# ADD CPP /nologo /W4 /O2 /Ob2 /I "..\mx_inc" /I "..\Unimal" /D "WIN32" /D "NDEBUG" /D "Unimal" /D "_CONSOLE" /D "_MBCS" /D "__STDC__" /FR /YX /FD /GF /c
# ADD BASE RSC /l 0x409 /d "NDEBUG"
# ADD RSC /l 0x409 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /subsystem:console /machine:I386
# ADD LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /version:1.1 /subsystem:console /map /machine:I386 /pdbtype:sept
# SUBTRACT LINK32 /debug

!ELSEIF  "$(CFG)" == "Unimal - Win32 Debug"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "Debug"
# PROP BASE Intermediate_Dir "Debug"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "Debug"
# PROP Intermediate_Dir "Debug"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /Gm /GX /Zi /Od /D "WIN32" /D "_DEBUG" /D "_CONSOLE" /D "_MBCS" /YX /FD /c
# ADD CPP /nologo /W3 /Gm /GX /Zi /Od /I "..\mx_inc" /I "..\Unimal" /D "DEBUG" /D "YYDEBUG" /D "Unimal" /D "_CONSOLE" /D "_MBCS" /D "__STDC__" /FR /YX /FD /c
# ADD BASE RSC /l 0x409 /d "_DEBUG"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /subsystem:console /debug /machine:I386 /pdbtype:sept
# ADD LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /subsystem:console /debug /machine:I386 /pdbtype:sept
# SUBTRACT LINK32 /pdb:none

!ENDIF 

# Begin Target

# Name "Unimal - Win32 Release"
# Name "Unimal - Win32 Debug"
# Begin Group "Source"

# PROP Default_Filter ".c"
# Begin Source File

SOURCE=.\export.c
# End Source File
# Begin Source File

SOURCE=.\mp2.c
# End Source File
# Begin Source File

SOURCE=.\strings.c
# End Source File
# Begin Source File

SOURCE=.\u2l.c
# End Source File
# Begin Source File

SOURCE=.\u2y.c
# End Source File
# Begin Source File

SOURCE=.\uerrors.c
# End Source File
# Begin Source File

SOURCE=.\ufloat.c
# End Source File
# Begin Source File

SOURCE=.\ustringop.c
# End Source File
# Begin Source File

SOURCE=.\usyntax.c
# End Source File
# End Group
# Begin Group "Headers"

# PROP Default_Filter ".h"
# Begin Source File

SOURCE=.\u2y.h
# End Source File
# Begin Source File

SOURCE=.\unimal.h
# End Source File
# Begin Source File

SOURCE=.\uscan.h
# End Source File
# Begin Source File

SOURCE=.\uscan_flex.inc
# End Source File
# Begin Source File

SOURCE=.\ustdint.h
# End Source File
# End Group
# Begin Group "Common"

# PROP Default_Filter ".c;.h"
# Begin Source File

SOURCE=..\mx_lib\mxmem.c
# End Source File
# Begin Source File

SOURCE=..\mx_inc\mxmem.h
# End Source File
# Begin Source File

SOURCE=..\mx_lib\mxpathutils.c
# End Source File
# Begin Source File

SOURCE=..\mx_lib\mxplatform.c
# End Source File
# Begin Source File

SOURCE=..\mx_lib\mxstring.c
# End Source File
# Begin Source File

SOURCE=..\mx_inc\mxstring.h
# End Source File
# Begin Source File

SOURCE=..\mx_inc\platform.h
# End Source File
# End Group
# End Target
# End Project
