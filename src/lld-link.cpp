// SPDX-License-Identifier: MIT
// PE32+ firmware and kernel links must retain the PE header and relocations.
#include "lld/Common/Driver.h"
#include "llvm/Support/raw_ostream.h"
LLD_HAS_DRIVER(coff)
int main(int argc,char **argv) {
    return lld::coff::link({argv,(size_t)argc},llvm::outs(),llvm::errs(),false,false)?0:1;
}
