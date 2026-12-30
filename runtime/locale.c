// SPDX-License-Identifier: MIT
#include <limits.h>
// EFI64-DOS provides a single C locale. libc++ uses explicit locale handles.
#include <locale.h>
#include <wchar.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <stdio.h>
#include <stdarg.h>

static void *categories[6];
static locale_t active=LC_GLOBAL_LOCALE;
locale_t newlocale(int mask,const char *name,locale_t base) {
    if (*name && strcmp(name,"C") && strcmp(name,"POSIX")) {errno=ENOENT;return NULL;}
    return (locale_t)categories;
}
locale_t uselocale(locale_t loc) {
    locale_t old=active;
    if(loc) active=loc;
    return old;
}
void freelocale(locale_t loc) { /* immutable static C locale */ }
int strcoll_l(const char *a,const char *b,locale_t loc) { return strcmp(a,b); }
int wcscoll_l(const wchar_t *a,const wchar_t *b,locale_t loc) { return wcscmp(a,b); }
size_t strxfrm_l(char *dst,const char *src,size_t n,locale_t loc) {
    size_t len=strlen(src);
    if(n>len) strcpy(dst,src);
    return len;
}
size_t wcsxfrm_l(wchar_t *dst,const wchar_t *src,size_t n,locale_t loc) {
    size_t len=wcslen(src);
    if(n>len) wcscpy(dst,src);
    return len;
}
float strtof_l(const char *s,char **end,locale_t l) {return strtof(s,end);}
double strtod_l(const char *s,char **end,locale_t l) {return strtod(s,end);}
long double strtold_l(const char *s,char **end,locale_t l) {return strtold(s,end);}

// Only libc++ numeric to_wstring formats are supported here.
int swprintf(wchar_t *out,size_t n,const wchar_t *fmt,...) {
    char format[32];
    if(!n || n>INT_MAX) return -1;
    size_t i=0;
    for(;fmt[i];i++) {
        if(i>=sizeof(format)-1 || fmt[i]>127 || !strchr("%0123456789.-+ lLfgeudix",fmt[i])) {
            errno=ENOTSUP;
            return -1;
        }
        format[i]=(char)fmt[i];
    }
    format[i]=0;
    char *tmp=malloc(n);
    if(!tmp) return -1;
    va_list args;
    va_start(args,fmt);
    int ret=vsnprintf(tmp,n,format,args);
    va_end(args);
    if(ret>=0 && (size_t)ret<n) {
        for(int k=0;k<=ret;k++) out[k]=(unsigned char)tmp[k];
    } else ret=-1;
    free(tmp);
    return ret;
}
