#!/bin/sh
set -eu

out=lab_1/build
mkdir -p "$out"
printf '1\n5\n' > /tmp/expected.txt

trace_division() {
    lab=$1
    testname=$2
    log="$out/$3.strace"
    echo "$lab ($testname.txt)"
    status=0
    # Обе программы получают один и тот же файл из второй работы.
    printf 'lab_2/testdata/%s.txt\n' "$testname" |
        strace -f -y -s 128 -o "$log" "./$lab/build/parent" \
        > /tmp/result.txt 2> /tmp/messages.txt || status=$?
    cat /tmp/messages.txt >&2
    cat /tmp/result.txt

    grep -Fq "execve(\"./$lab/build/child\"" "$log"
    grep -q 'wait4(' "$log"
    if [ "$testname" = input ]; then
        test "$status" -eq 0
        cmp /tmp/expected.txt /tmp/result.txt
    else
        test "$status" -eq 1
        test ! -s /tmp/result.txt
        grep -q 'Деление на 0' /tmp/messages.txt
        grep -q 'exited with 3' "$log"
    fi
}

trace_division lab_2 input lab2
trace_division lab_2 zero lab2_zero
grep -Eq 'pipe2?\(' "$out/lab2.strace"

echo 'lab_3 (4 8 10)'
strace -f -y -s 128 -o "$out/lab3.strace" ./lab_3/build/sum_arrays 4 8 10 > /tmp/result.txt
cat /tmp/result.txt
grep -q '^OK ' /tmp/result.txt
grep -qx 'result: 36 72 57 76 61 63 65 84' /tmp/result.txt
grep -q 'CLONE_THREAD' "$out/lab3.strace"

trace_division lab_4 input lab4
trace_division lab_4 zero lab4_zero
grep -q 'MAP_SHARED' "$out/lab4.strace"
