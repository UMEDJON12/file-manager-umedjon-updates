/* UMEDJON: atomic name operations, original code, no archive codec. */
#define _GNU_SOURCE
#include <jni.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#ifndef RENAME_NOREPLACE
#define RENAME_NOREPLACE 1
#endif
#ifndef RENAME_EXCHANGE
#define RENAME_EXCHANGE 2
#endif
static int same(struct stat *s,jlong dev,jlong ino){return (uint64_t)s->st_dev==(uint64_t)dev&&(uint64_t)s->st_ino==(uint64_t)ino&&ino!=0;}
static char *name(JNIEnv *env,jbyteArray a){if(!a)return NULL;jsize n=(*env)->GetArrayLength(env,a);if(n<1||n>65536)return NULL;char *p=malloc((size_t)n+1);if(!p)return NULL;(*env)->GetByteArrayRegion(env,a,0,n,(jbyte*)p);if((*env)->ExceptionCheck(env)||memchr(p,0,n)){free(p);return NULL;}p[n]=0;return p;}
JNIEXPORT jint JNICALL Java_com_umedjon_filemanager_AtomicArchiveNames_rename0(JNIEnv *env,jclass clazz,jbyteArray parent,jbyteArray from,jbyteArray to,jlong pd,jlong pi,jlong sd,jlong si,jlong td,jlong ti,jboolean exchange){
 (void)clazz;int result=EINVAL,fd=-1;char *p=name(env,parent),*s=name(env,from),*t=name(env,to);struct stat st;
 if(!p||!s||!t||strchr(s,'/')||strchr(t,'/')||!strcmp(s,".")||!strcmp(s,"..")||!strcmp(t,".")||!strcmp(t,"..")||!strcmp(s,t))goto done;
 fd=open(p,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);if(fd<0){result=errno;goto done;}
 if(fstat(fd,&st)<0){result=errno;goto done;}if(!S_ISDIR(st.st_mode)||!same(&st,pd,pi)){result=ESTALE;goto done;}
 if(fstatat(fd,s,&st,AT_SYMLINK_NOFOLLOW)<0){result=errno;goto done;}if(!S_ISREG(st.st_mode)||!same(&st,sd,si)){result=ESTALE;goto done;}
 if(exchange){if(fstatat(fd,t,&st,AT_SYMLINK_NOFOLLOW)<0){result=errno;goto done;}if(!S_ISREG(st.st_mode)||!same(&st,td,ti)||(sd==td&&si==ti)){result=ESTALE;goto done;}}
 else{if(fstatat(fd,t,&st,AT_SYMLINK_NOFOLLOW)==0){result=EEXIST;goto done;}if(errno!=ENOENT){result=errno;goto done;}}
#if defined(SYS_renameat2)
 if(syscall(SYS_renameat2,fd,s,fd,t,exchange?RENAME_EXCHANGE:RENAME_NOREPLACE)<0){result=errno;goto done;}result=0;
#else
 result=ENOSYS;
#endif
 /* Never fallback to rename() or unlink(). Fsync directory best effort; the Java journal is durable and checks both names after restart. */
 if(result==0) (void)fsync(fd);
 done:if(fd>=0)close(fd);free(p);free(s);free(t);return result;
}
