# GNU make build using the distributed scanner and parser C files
# (Also, regression tester for all platforms)
#
#    (C) 2006 MacroExpressions.com
#
#   Version control:
#	$Date: 2026/11/27 $
#	$Change: 275 $
#	$Id: //depot/Unimal/makefile#13 $
#

#------------- System setup ---------------
ifeq ($(OS),Windows_NT)
sys ?= win
endif
ifeq ($(sys),win)
unimal ?= $(CURDIR)/Release/Unimal.exe
ALL_TARGETS ?= win_unimal
else
unimal ?= $(CURDIR)/unimal
ALL_TARGETS ?= unimal unimal-static
endif
export sys unimal

CPPFLAGS += -I. -I../mx_inc -DUnimal
CFLAGS += -Os $(DEBUG)
LDFLAGS += $(DEBUG)
LDLIBS += -lm
LDFLAGS_STANDALONE = -static

CSUPPDIR := ../mx_lib/
CSUPPORT := $(CSUPPDIR)mxmem.c  $(CSUPPDIR)mxpathutils.c  $(CSUPPDIR)mxplatform.c  $(CSUPPDIR)mxstring.c

CFILES = export.c mp2.c u2l.c u2y.c strings.c uerrors.c ufloat.c ustringop.c usyntax.c $(CSUPPORT)

OBJFILES = $(patsubst %.c,%.o,$(CFILES))

all: $(ALL_TARGETS)

# Generation is explicit. The ordinary build uses the distributed C sources.
u2l.c u2y.c: ;
$(OBJFILES): unimal.h ustdint.h uscan.h ../mx_inc/mxmem.h ../mx_inc/mxstring.h ../mx_inc/platform.h
u2l.o: uscan_flex.inc uscan.h u2y.h
usyntax.o u2y.o: u2y.h
u2y.o: uscan.h
.PHONY: regen check
regen:
	@set -e; stage=$$(mktemp -d); trap 'rm -rf "$$stage"' EXIT; \
	  cp u2l.l u2y.y "$$stage/"; \
	  (cd "$$stage" && bison -d -v -o u2y.c u2y.y && flex -ou2l.c u2l.l); \
	  mv "$$stage/u2y.h" "$$stage/u2y.c" "$$stage/u2l.c" "$$stage/u2y.output" .

ifeq ($(sys),win)
check: win_unimal
	powershell -NoProfile -Command "& './check/Test-Unimal.ps1' './Release/Unimal.exe'"
else
check: unimal
	python3 check/check_formargs.py ./unimal
	python3 check/check_resume.py ./unimal
endif

#Builds Release\Unimal.exe
win_unimal:
	msdev Unimal.dsp /MAKE "Unimal - Win32 Release"

unimal: $(OBJFILES)
	$(CC) -o $@ $(OBJFILES) $(LDFLAGS) $(LDLIBS)
unimal-static: $(OBJFILES)
	$(CC) -o $@ $(OBJFILES) $(LDFLAGS) $(LDFLAGS_STANDALONE) $(LDLIBS)

ifeq ($(sys),win)
clean:
	msdev Unimal.dsp /MAKE "Unimal - Win32 Release" /CLEAN
else
clean:
	rm -f *.o
	rm -f unimal
	rm -f unimal-static
	rm -f $(CSUPPDIR)*.o

endif

.PHONY: all clean win_unimal regress
regress: $(if $(filter win,$(sys)),win_unimal,unimal)
	$(MAKE) -C Distribution/Playground log
	$(MAKE) -C Distribution/Playground/snippets log
	$(MAKE) -C Distribution/Playground/2.1addons log
	$(MAKE) -C Distribution/Samples log
	$(MAKE) -C test0 log
