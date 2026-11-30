/* UMEDJON local atomic archive exchange; no archive codec or password handling. */
#define _GNU_SOURCE 1
#include <jni.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#ifndef RENAME_EXCHANGE
#define RENAME_EXCHANGE (1U << 1)
#endif
static int safe_name(const char *s) { return s && *s && strcmp(s,".") && strcmp(s,"..") && !strchr(s,'/'); }
static int exchange(const char *parent, const char *a, const char *b, jlong dev, jlong ino, jlong dev2, jlong ino2) {
 if (!parent || !safe_name(a) || !safe_name(b) || !strcmp(a,b)) return EINVAL;
 int fd=open(parent,O_RDONLY|O_DIRECTORY|O_CLOEXEC|O_NOFOLLOW);
 if(fd<0)return errno;
 struct stat x,y;int err=0;
 if(fstatat(fd,a,&x,AT_SYMLINK_NOFOLLOW)<0||fstatat(fd,b,&y,AT_SYMLINK_NOFOLLOW)<0)err=errno;
 else if(!S_ISREG(x.st_mode)||!S_ISREG(y.st_mode)||(jlong)x.st_dev!=dev||(jlong)x.st_ino!=ino||(jlong)y.st_dev!=dev2||(jlong)y.st_ino!=ino2||(x.st_dev==y.st_dev&&x.st_ino==y.st_ino))err=ESTALE;
 else {
#ifdef SYS_renameat2
  if(syscall(SYS_renameat2,fd,a,fd,b,RENAME_EXCHANGE)<0)err=errno;
  else (void)fsync(fd); /* Recovery always rechecks both entries, even after success. */
#else
  err=ENOSYS;
#endif
 }
 close(fd);return err;
}
JNIEXPORT jint JNICALL Java_com_umedjon_filemanager_ArchiveAtomicNative_exchange(JNIEnv *env,jclass cls,jbyteArray parent,jbyteArray first,jbyteArray second,jlong dev,jlong ino,jlong dev2,jlong ino2){
 (void)cls;if(!parent||!first||!second)return EINVAL;
 /* Java supplies UTF-8 including a final NUL, not modified UTF-8. */
 jbyte *p=(*env)->GetByteArrayElements(env,parent,NULL),*a=(*env)->GetByteArrayElements(env,first,NULL),*b=(*env)->GetByteArrayElements(env,second,NULL);
 int r=ENOMEM;if(p&&a&&b){jsize np=(*env)->GetArrayLength(env,parent),na=(*env)->GetArrayLength(env,first),nb=(*env)->GetArrayLength(env,second);if(np>1&&na>1&&nb>1&&p[np-1]==0&&a[na-1]==0&&b[nb-1]==0&&memchr(p,0,np-1)==NULL&&memchr(a,0,na-1)==NULL&&memchr(b,0,nb-1)==NULL)r=exchange((const char*)p,(const char*)a,(const char*)b,dev,ino,dev2,ino2);else r=EINVAL;}
 if(b)(*env)->ReleaseByteArrayElements(env,second,b,JNI_ABORT);if(a)(*env)->ReleaseByteArrayElements(env,first,a,JNI_ABORT);if(p)(*env)->ReleaseByteArrayElements(env,parent,p,JNI_ABORT);return r;
}
