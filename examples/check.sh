#!/bin/sh
# SPDX-License-Identifier: MIT
set -ex
llhello
codegen
llvm-nm /tmp/generated.obj
llvm-as /answer.ll -o /tmp/test.bc
llvm-link /tmp/test.bc -o /tmp/linked.bc
opt -passes=default\<O2\> /tmp/linked.bc -o /tmp/opt.bc
llvm-dis /tmp/linked.bc -o -
llc -filetype=obj /tmp/opt.bc -o /tmp/test.obj
llvm-objdump -d /tmp/test.obj
llvm-size /tmp/test.obj
llvm-objcopy /tmp/test.obj /tmp/copy.obj
llvm-readobj --file-headers /tmp/copy.obj
llvm-ar rcs /tmp/test.a /tmp/test.obj
llvm-ar t /tmp/test.a
llc /answer.ll -o /tmp/test.s
llvm-mc -filetype=obj /tmp/test.s -o /tmp/mc.obj
llvm-nm /tmp/mc.obj
echo "LLVM checks completed"
