FROM ubuntu:24.04

RUN apt-get update && apt-get install -y --no-install-recommends \
    gcc libc6-dev make strace && rm -rf /var/lib/apt/lists/*

WORKDIR /work
COPY common/ common/
COPY lab_2/Makefile lab_2/
COPY lab_2/src/ lab_2/src/
COPY lab_2/testdata/ lab_2/testdata/
COPY lab_3/Makefile lab_3/
COPY lab_3/src/ lab_3/src/
COPY lab_4/Makefile lab_4/
COPY lab_4/src/ lab_4/src/
RUN make -C lab_2 && make -C lab_3 && make -C lab_4

COPY lab_1/src/trace.sh lab_1/src/
CMD ["sh", "lab_1/src/trace.sh"]
