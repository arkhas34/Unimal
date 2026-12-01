inputs := test0.u arithmargs.u nest-f.u
negative := arithmargs nest-f
include ../Distribution/Playground/makefile

test0.log test0.ref: UOPTIONS := -ftest.rsp
nest-f.log nest-f.ref: UOPTIONS := -fnest.rsp
nest-f.log nest-f.ref: source := test0.u
