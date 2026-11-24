LABS = lab_2 lab_3 lab_4 lab_5

.PHONY: all clean test lab_1 $(LABS)

all: $(LABS)

lab_1 $(LABS):
	$(MAKE) -C $@

test clean:
	@for lab in $(LABS); do $(MAKE) -C $$lab $@ || exit 1; done
