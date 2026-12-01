# Run the shipped sample suites. Each subdirectory also works independently.
suites := QuickStart AppNotes/1 AppNotes/2 AppNotes/3 AppNotes/4 AppNotes/5 AppNotes/6 AppNotes/8
.PHONY: log ref $(suites)
log: $(suites)
$(suites):
	$(MAKE) -C $@ log
ref: $(addsuffix -ref,$(suites))
.PHONY: $(addsuffix -ref,$(suites))
$(addsuffix -ref,$(suites)):
	$(MAKE) -C $(@:-ref=) ref
