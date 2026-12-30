// SPDX-License-Identifier: MIT
#include <llvm-c/Core.h>
#include <llvm-c/Target.h>
#include <llvm-c/TargetMachine.h>
#include <stdio.h>

int main(void) {
    if (LLVMInitializeNativeTarget() || LLVMInitializeNativeAsmPrinter()) return 1;
    char *triple = LLVMGetDefaultTargetTriple(), *error = NULL;
    LLVMTargetRef target;
    if (LLVMGetTargetFromTriple(triple, &target, &error)) {
        fprintf(stderr, "%s\n", error);
        LLVMDisposeMessage(error);
        LLVMDisposeMessage(triple);
        return 1;
    }
    LLVMTargetMachineRef machine = LLVMCreateTargetMachine(target, triple,
        "generic", "", LLVMCodeGenLevelDefault, LLVMRelocDefault, LLVMCodeModelDefault);
    if (!machine) { LLVMDisposeMessage(triple); return 1; }
    LLVMContextRef ctx = LLVMContextCreate();
    LLVMModuleRef mod = LLVMModuleCreateWithNameInContext("example", ctx);
    LLVMSetTarget(mod, triple);
    LLVMTypeRef i32 = LLVMInt32TypeInContext(ctx);
    LLVMValueRef fn = LLVMAddFunction(mod, "generated", LLVMFunctionType(i32, NULL, 0, 0));
    LLVMBuilderRef builder = LLVMCreateBuilderForModule(mod);
    LLVMPositionBuilderAtEnd(builder, LLVMAppendBasicBlockInContext(ctx, fn, "entry"));
    LLVMBuildRet(builder, LLVMConstInt(i32, 42, 0));
    char path[] = "/tmp/generated.obj";
    int result = LLVMTargetMachineEmitToFile(machine, mod, path, LLVMObjectFile, &error);
    if (result) {
        fprintf(stderr, "%s\n", error);
        LLVMDisposeMessage(error);
    } else {
        printf("LLVM generated %s for %s\n", path, triple);
    }
    LLVMDisposeBuilder(builder);
    LLVMDisposeModule(mod);
    LLVMContextDispose(ctx);
    LLVMDisposeTargetMachine(machine);
    LLVMDisposeMessage(triple);
    return result;
}
