# Shared by the example directories. All paths are relative to the invoking directory.
negative ?= indirect2
inputs ?= $(wildcard *.u)
ref_files := $(inputs:.u=.ref)
log_files := $(inputs:.u=.log)
bin := $(dir $(lastword $(MAKEFILE_LIST)))../bin
ifeq ($(OS),Windows_NT)
sys ?= win
endif
ifeq ($(sys),win)
SHELL := cmd.exe
.SHELLFLAGS := /c
unimal ?= $(bin)/unimal.exe
fc ?= fc.exe /L /T
else
unimal ?= $(bin)/unimal
fc ?= diff --strip-trailing-cr
endif

# Some examples deliberately emit diagnostics and return a nonzero status.
# All of them must still match their references. They can share scratch files.
.NOTPARALLEL:
.PHONY: log ref $(log_files) $(ref_files)
log: $(log_files)
ref: $(ref_files)

source = $(basename $@).u
run = "$(unimal)" $(UOPTIONS) "$(source)" > "$@"
# A diagnostic fixture must actually fail as well as reproduce its output.
ifeq ($(sys),win)
expect_failure = $(run) & if errorlevel 1 (exit /b 0) else (exit /b 1)
else
expect_failure = if $(run); then exit 1; else exit 0; fi
endif
run_case = $(if $(filter $(basename $@),$(negative)),$(expect_failure),$(run))
$(ref_files):
	$(run_case)

$(log_files):
	$(run_case)
	$(fc) "$@" "$(@:.log=.ref)"
