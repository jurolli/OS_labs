.PHONY: all test clean

all: test

test:
	docker build -t os-labs-strace -f Dockerfile ..
	mkdir -p build
	docker run --rm --network none -v "$(CURDIR)/build:/work/lab_1/build" os-labs-strace

clean:
	rm -rf build
