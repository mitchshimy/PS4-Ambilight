#include "hen_detect.h"
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <errno.h>
#include <stdarg.h>
#include <sys/stat.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <orbis/Net.h>
#include <orbis/libkernel.h>
#include <orbis/Sysmodule.h>
extern int orbis_syscall(int num, ...);
static void trace(const char *fmt, ...) { (void)fmt; }
static int native_port(int port,uint32_t ip,const char *label,int *signature){
 int s=sceNetSocket("henprobe",2,1,0);trace("native %s:%d socket=0x%08x",label,port,(unsigned)s);if(s<0)return 0;
 struct sockaddr_in a={0};a.sin_len=sizeof a;a.sin_family=AF_INET;a.sin_port=htons(port);a.sin_addr.s_addr=ip;
 int one=1,r=sceNetSetsockopt(s,SOL_SOCKET,0x1200,&one,sizeof one),connected=0;if(r<0){trace("native nonblock rc=0x%08x",(unsigned)r);goto done;}
 r=sceNetConnect(s,(const OrbisNetSockaddr*)&a,sizeof a);trace("native %s:%d connect initial=0x%08x",label,port,(unsigned)r);
 if(r==0)connected=1;else if((uint32_t)r==0x80410124u){int e=0,g=0,peer=0;for(int i=0;i<40;i++){OrbisNetSocklen_t n=sizeof e;e=0;g=sceNetGetsockopt(s,SOL_SOCKET,SO_ERROR,&e,&n);if(g<0||e)break;struct sockaddr_in pa={0};n=sizeof pa;peer=sceNetGetpeername(s,(OrbisNetSockaddr*)&pa,&n);if(peer==0){connected=1;break;}sceKernelUsleep(50000);}trace("native %s:%d final getsockopt=0x%08x SO_ERROR=0x%08x peer=0x%08x connected=%d",label,port,(unsigned)g,(unsigned)e,(unsigned)peer,connected);}
 if(connected&&port==9030){/* Invalid LIST kind: source-defined read-only error fingerprint. */
 unsigned char req[]={0,0,0,6,0,0,0,0,99},buf[256];size_t sent=0,total=0;int eof=0;
 for(int i=0;i<40&&sent<sizeof req;i++){r=sceNetSend(s,req+sent,sizeof req-sent,0);if(r>0)sent+=r;else if((uint32_t)r!=0x80410123u)break;else sceKernelUsleep(50000);}
 if(sent==sizeof req&&sceNetShutdown(s,SHUT_WR)==0){for(int i=0;i<40&&total<sizeof buf;i++){r=sceNetRecv(s,buf+total,sizeof buf-total,0);if(r>0)total+=r;else if(r==0){eof=1;break;}else if((uint32_t)r!=0x80410123u)break;else sceKernelUsleep(50000);}}
 const char expected[]="Expected a list kind from 0 to 5";int ok=eof&&total==4+sizeof expected-1&&!memcmp(buf,"\0\0\0\1",4)&&!memcmp(buf+4,expected,sizeof expected-1);if(ok)*signature=1;trace("native %s IPC sent=%zu received=%zu eof=%d signature=%d last_rc=0x%08x",label,sent,total,eof,ok,(unsigned)r);
 }
 done:sceNetSocketClose(s);return connected;
}

/* Candidate runtime signature from ps4HEN 2.2.0 hooks.c. */
static int ps4hen_runtime(void) {
 struct stat st;
 if(stat("/data/hen/version.txt", &st)!=0 || stat("/data/hen/plugin_bootloader.prx", &st)!=0) return 0;
 uint64_t count=0;
 int rc=orbis_syscall(107, (void*)0, &count);
 printf("[HEN] ps4HEN process-count rc=%d count=%llu\n",rc,(unsigned long long)count);
 return rc==0 && count>0 && count<65536;
}

const char *hen_name(hen_kind k){return k==HEN_GOLDHEN?"GoldHEN":k==HEN_NEXHEN?"NexHEN":k==HEN_PS4HEN?"ps4HEN":"UNKNOWN";}
hen_result hen_detect(int net_ready){
 hen_result h={0}; struct stat st; h.nex_directory=stat("/system_tmp/nexHEN",&st)==0;
 unsigned long raw=0; unsigned char carry=0;
 __asm__ volatile("syscall; setc %1" : "+a"(raw), "=qm"(carry) : "D"(500UL), "S"(0UL), "d"(0UL) : "rcx","r11","memory","cc");
 h.raw=raw; h.carry=carry; errno=0; h.sdk_return=orbis_syscall(500,0UL,(void*)0); h.sdk_errno=errno;
 int gold=(h.sdk_return==0x100 && h.sdk_errno==0) || (raw==0x100 && carry && h.sdk_return==-1 && h.sdk_errno==256);
 if(gold && !h.nex_directory){h.kind=HEN_GOLDHEN;return h;}
 h.net_init=net_ready?0:sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_NET);
 if(!net_ready && h.net_init>=0)h.net_init=sceNetInit();
 if(h.net_init>=0){native_port(9030,htonl(0x7f000001),"loopback",&h.ipc_signature);if(!net_ready)sceNetTerm();}
 if(h.ipc_signature && !gold)h.kind=HEN_NEXHEN;
 else if(!gold && !h.ipc_signature && ps4hen_runtime()) h.kind=HEN_PS4HEN;
 return h;
}

hen_kind active_hen = HEN_UNKNOWN;

int hen_ipc_request_value(const unsigned char *req,size_t len,char expected,char *msg,size_t cap) {
 if(cap) msg[0]=0;
 if(sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_NET)<0) return 0;
 int own=sceNetInit()==0;
 int s=sceNetSocket("ambilight-rule",2,1,0), ok=0,r;
 if(s<0) goto finish;
 struct sockaddr_in a={0};a.sin_len=sizeof a;a.sin_family=AF_INET;a.sin_port=htons(9030);a.sin_addr.s_addr=htonl(0x7f000001);
 int one=1;
 if(sceNetSetsockopt(s,SOL_SOCKET,0x1200,&one,sizeof one)<0) goto close;
 r=sceNetConnect(s,(const OrbisNetSockaddr*)&a,sizeof a);
 if(r!=0){if((uint32_t)r!=0x80410124u)goto close;int connected=0;for(int i=0;i<40;i++){int e=0;OrbisNetSocklen_t n=sizeof e;if(sceNetGetsockopt(s,SOL_SOCKET,SO_ERROR,&e,&n)<0||e)break;struct sockaddr_in pa={0};n=sizeof pa;if(sceNetGetpeername(s,(OrbisNetSockaddr*)&pa,&n)==0){connected=1;break;}sceKernelUsleep(50000);}if(!connected)goto close;}
 size_t sent=0,total=0;unsigned char buf[512];int eof=0;
 for(int i=0;i<100&&sent<len;i++){r=sceNetSend(s,req+sent,len-sent,0);if(r>0)sent+=r;else if((uint32_t)r!=0x80410123u)break;else sceKernelUsleep(50000);}
 if(sent!=len||sceNetShutdown(s,SHUT_WR)!=0)goto close;
 for(int i=0;i<200&&total<sizeof buf;i++){r=sceNetRecv(s,buf+total,sizeof buf-total,0);if(r>0)total+=r;else if(r==0){eof=1;break;}else if((uint32_t)r!=0x80410123u)break;else sceKernelUsleep(50000);}
 if(eof&&total>=4){ok=!memcmp(buf,"\0\0\0\0",4)&&(expected==0 || (total==5&&buf[4]==expected));if(cap)snprintf(msg,cap,"NexHEN: %.*s",(int)(total-4),buf+4);}
 close:sceNetSocketClose(s);
 finish:if(own)sceNetTerm();return ok;
}

int hen_ipc_request(const unsigned char *req,size_t len,char *msg,size_t cap) {
 return hen_ipc_request_value(req,len,'1',msg,cap);
}
