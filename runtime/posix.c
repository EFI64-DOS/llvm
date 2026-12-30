// SPDX-License-Identifier: MIT
#include <stdio.h>
#include <os_api.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <errno.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <pwd.h>
#include <dlfcn.h>
#include <signal.h>

static int failure(void) {
    errno = efi64dos_syscall(SYS_ERROR,0,0,0);
    if (!errno) errno = EIO;
    return -1;
}

struct __dirstream {
    struct dirent current;
    int index, count;
    char names[][256];
};
DIR *opendir(const char *name) {
    for (unsigned cap=16; cap<=1024; cap*=2) {
        DIR *dir=calloc(1,sizeof(*dir)+256*cap);
        if (!dir) return NULL;
        int n=efi64dos_syscall(SYS_LIST_NAMES,(uintptr_t)name,(uintptr_t)dir->names,cap);
        if (n>=0 && (unsigned)n<cap) {
            dir->count=n;
            return dir;
        }
        free(dir);
        if (n<0) { failure(); return NULL; }
    }
    errno=EOVERFLOW;
    return NULL;
}
struct dirent *readdir(DIR *dir) {
    if (dir->index>=dir->count) return NULL;
    struct dirent *e=&dir->current;
    memcpy(e->d_name,dir->names[dir->index++],256);
    e->d_ino=dir->index;
    e->d_reclen=sizeof(*e);
    return e;
}
int closedir(DIR *dir) { free(dir); return 0; }

char *realpath(const char *name,char *out) {
    struct stat st;
    char buf[256];
    if (stat(name,&st)) return NULL;
    if (efi64dos_syscall(SYS_RESOLVE,(uintptr_t)name,(uintptr_t)buf,0)<0) {
        failure();
        return NULL;
    }
    for(char *p=buf;*p;p++) if(*p=='\\') *p='/';
    char *path=strncmp(buf,"C:",2) ? buf : buf+2;
    return out ? strcpy(out,path) : strdup(path);
}
int access(const char *name,int mode) {
    struct stat st;
    if (stat(name,&st)) return -1;
    int shift=getuid()==st.st_uid ? 6 : getgid()==st.st_gid ? 3 : 0;
    if (!getuid() || ((st.st_mode>>shift)&mode)==mode) return 0;
    errno=EACCES;
    return -1;
}
static int space(struct stat *st,struct statvfs *v) {
    OsVolumeSpace info;
    if(efi64dos_syscall(SYS_VOLUME,st->st_dev,(uintptr_t)&info,0)<0) return failure();
    *v=(struct statvfs){.f_bsize=512,.f_frsize=512,.f_blocks=info.total_bytes/512,
        .f_bavail=info.free_bytes/512,.f_bfree=info.free_bytes/512,.f_fsid=st->st_dev};
    return 0;
}
int statvfs(const char *path,struct statvfs *v) {
    struct stat st;
    return stat(path,&st) ? -1 : space(&st,v);
}
int fstatvfs(int fd,struct statvfs *v) {
    struct stat st;
    return fstat(fd,&st) ? -1 : space(&st,v);
}
int getpagesize(void) { return 4096; }
int getrlimit(int key,struct rlimit *r) {
    if (key==RLIMIT_CORE) *r=(struct rlimit){0,0};
    else if (key==RLIMIT_NOFILE) *r=(struct rlimit){OS_FD_LIMIT,OS_FD_LIMIT};
    else {errno=ENOSYS;return -1;}
    return 0;
}
pid_t wait4(pid_t pid,int *status,int options,struct rusage *usage) {
    if(usage) memset(usage,0,sizeof(*usage));
    return waitpid(pid,status,options);
}
int strerror_r(int n,char *buf,size_t len) {
    const char *s=strerror(n);
    if(strlen(s)>=len) return ERANGE;
    strcpy(buf,s);
    return 0;
}
char *strsignal(int n) {
    switch(n) {
    case SIGINT: return "Interrupt";
    case SIGABRT: return "Aborted";
    case SIGSEGV: return "Segmentation fault";
    case SIGTERM: return "Terminated";
    default: return "Signal";
    }
}
// No account database or sessions in the SDK.
static int unavailable(void) { errno=ENOSYS; return -1; }
int fchown(int fd,uid_t uid,gid_t gid) { return unavailable(); }
int symlink(const char *a,const char *b) { return unavailable(); }
int setsid(void) { return unavailable(); }
int setrlimit(int k,const struct rlimit *r) { return unavailable(); }
unsigned alarm(unsigned n) { if(n) errno=ENOSYS; return 0; }
mode_t umask(mode_t mask) { static mode_t current=022; mode_t old=current; current=mask&0777; return old; }
int dladdr(const void *addr,Dl_info *info) { return 0; }
int getpwuid_r(uid_t id,struct passwd *p,char *buf,size_t n,struct passwd **out) {
    *out=NULL;
    return ENOSYS;
}
int getpwnam_r(const char *name,struct passwd *p,char *buf,size_t n,struct passwd **out) {
    *out=NULL;
    return ENOSYS;
}

#include <limits.h>
#include <wchar.h>

wint_t getwc(FILE *stream) {
    mbstate_t state = {0};
    wchar_t wc;
    for (;;) {
        int byte = fgetc(stream);
        if (byte == EOF) return WEOF;
        char ch = (char)byte;
        size_t n = mbrtowc(&wc, &ch, 1, &state);
        if (n == (size_t)-1) return WEOF;
        if (n != (size_t)-2) return wc;
    }
}

wint_t ungetwc(wint_t wc, FILE *stream) {
    char bytes[MB_LEN_MAX];
    mbstate_t state = {0};
    if (wc == WEOF) return WEOF;
    size_t n = wcrtomb(bytes, wc, &state);
    if (n == (size_t)-1) return WEOF;
    while (n)
        if (ungetc((unsigned char)bytes[--n], stream) == EOF) return WEOF;
    return wc;
}

wint_t fputwc(wchar_t wc, FILE *stream) {
    char bytes[MB_LEN_MAX];
    mbstate_t state = {0};
    size_t n = wcrtomb(bytes, wc, &state);
    return n != (size_t)-1 && fwrite(bytes, 1, n, stream) == n ? (wint_t)wc : WEOF;
}
