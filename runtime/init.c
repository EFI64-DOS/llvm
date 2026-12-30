// SPDX-License-Identifier: MIT
#include <stdint.h>
typedef void (*constructor)(void);
// The driver places this object before all application objects. LLD
// concatenates .ctors in input order and sorts .ctors$Z to the end.
__attribute__((section(".ctors"),used)) constructor edos_ctor_start;
__attribute__((section(".ctors$Z"),used)) constructor edos_ctor_end;
void __main(void) {
    uintptr_t cursor=(uintptr_t)&edos_ctor_end;
    while (cursor>(uintptr_t)&edos_ctor_start+sizeof(constructor)) {
        cursor-=sizeof(constructor);
        constructor fn=*(constructor *)cursor;
        if(fn) fn();
    }
}
