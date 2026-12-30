// SPDX-License-Identifier: MIT
#include <new>
#include <cstdint>
#include <cstdlib>
extern "C" void __cxa_pure_virtual() { std::abort(); }
static void *allocate(size_t n, size_t alignment = 0) {
    if (!n) n=1;
    if (!alignment) return std::malloc(n);
    if (alignment < sizeof(void *)) alignment=sizeof(void *);
    if ((alignment & (alignment-1)) || n>SIZE_MAX-alignment-sizeof(void *)) return nullptr;
    void *raw=std::malloc(n+alignment+sizeof(void *));
    if (!raw) return nullptr;
    void **p=(void **)(((uintptr_t)raw+sizeof(void *)+alignment-1)&-alignment);
    p[-1]=raw;
    return p;
}
static void *require(void *p) { if(!p) std::abort(); return p; }
void *operator new(size_t n) { return require(allocate(n)); }
void *operator new[](size_t n) { return ::operator new(n); }
void *operator new(size_t n,const std::nothrow_t&) noexcept { return allocate(n); }
void *operator new[](size_t n,const std::nothrow_t&) noexcept { return allocate(n); }
void operator delete(void *p) noexcept { std::free(p); }
void operator delete[](void *p) noexcept { std::free(p); }
void operator delete(void *p,size_t) noexcept { std::free(p); }
void operator delete[](void *p,size_t) noexcept { std::free(p); }
void *operator new(size_t n,std::align_val_t a) {return require(allocate(n,(size_t)a));}
void *operator new[](size_t n,std::align_val_t a) {return ::operator new(n,a);}
void *operator new(size_t n,std::align_val_t a,const std::nothrow_t&) noexcept {return allocate(n,(size_t)a);}
void *operator new[](size_t n,std::align_val_t a,const std::nothrow_t&) noexcept {return allocate(n,(size_t)a);}
void operator delete(void *p,std::align_val_t) noexcept {if(p) std::free(((void **)p)[-1]);}
void operator delete[](void *p,std::align_val_t a) noexcept {::operator delete(p,a);}
void operator delete(void *p,size_t,std::align_val_t a) noexcept {::operator delete(p,a);}
void operator delete[](void *p,size_t,std::align_val_t a) noexcept {::operator delete(p,a);}
