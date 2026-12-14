#include "update_notice.h"
#include "plugin_common.h"
#include "ambient_internal.h"
#include "github_release_json.h"
#include "config.h"
#include "update_source.h"
#include <orbis/libkernel.h>
#include <orbis/Sysmodule.h>
#include <time.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdbool.h>
#include <fcntl.h>
#include "storage_layout.h"
#define ROOT AMB_ROOT "/"
#define API "https://api.github.com/repos/mitchshimy/PS4-Ambilight/releases/latest"
#include "shell_version.h"
/* Diagnostics are disabled in the release worker. */
#define diag(...) ((void)0)
#define STEP(expr) (expr)
/* Resolve lazily: no new PRX imports or network work on the loader thread. */
#define FN(name,ret,args) static ret (*name) args
FN(netinit,int,(void)); FN(pool,int,(const char*,int,int)); FN(poolfree,void,(int));
FN(sslinit,int,(size_t)); FN(sslfree,int,(int)); FN(httpinit,int,(int,int,size_t)); FN(httpfree,int,(int));
FN(tpl,int,(int,const char*,int,int)); FN(tplfree,int,(int)); FN(conn,int,(int,const char*,bool)); FN(connfree,int,(int)); FN(req,int,(int,int,const char*,uint64_t)); FN(reqfree,int,(int));
FN(timeout1,int,(int,uint32_t)); FN(timeout2,int,(int,uint32_t)); FN(timeout3,int,(int,uint32_t)); FN(timeout4,int,(int,uint32_t)); FN(redirect,int,(int,int)); FN(header,int,(int,const char*,const char*,int)); FN(sendreq,int,(int,const void*,size_t)); FN(status,int,(int,int*)); FN(readreq,int,(int,void*,uint32_t));
#define RES(h,p,s) if(STEP(sceKernelDlsym(h,s,(void**)&p))<0||!p){diag("missing %s",s);return 0;}
static int find_module(const char *name){
    for(int i=0;i<4096;i++){
        OrbisKernelModuleInfo info={0}; info.size=sizeof(info);
        if(sceKernelGetModuleInfo(i,&info)==0 && !strcmp(info.name,name)){diag("existing %s handle=%d",name,i);return i;}
        if((i&31)==31)usleep(1000);
    }
    return -1;
}
static int load_module(const char *name, enum OrbisSysModuleInternal id){
    int h=find_module(name); if(h>=0)return h;
    h=STEP((int)sceKernelLoadStartModule(name,0,NULL,0,NULL,NULL));
    if(h>=0)return h;
    diag("sysmodule fallback %s id=0x%x",name,(unsigned)id);
    STEP((int)sceSysmoduleLoadModuleInternal(id));
    return find_module(name);
}
static int resolve_http(int tls){
    static int ready; if(ready && !tls)return 1;
    int n=load_module("libSceNet.sprx",ORBIS_SYSMODULE_INTERNAL_NET);
    int s=tls?load_module("libSceSsl.sprx",ORBIS_SYSMODULE_INTERNAL_SSL):-1;
    if(tls && s<0)s=load_module("libSceSsl2.sprx",ORBIS_SYSMODULE_INTERNAL_SSL);
    int h=load_module("libSceHttp.sprx",ORBIS_SYSMODULE_INTERNAL_HTTP);
    diag("modules net=%d ssl=%d http=%d",n,s,h); if(n<0||(tls&&s<0)||h<0)return 0;
    RES(n,netinit,"sceNetInit"); RES(n,pool,"sceNetPoolCreate"); RES(n,poolfree,"sceNetPoolDestroy"); if(tls){RES(s,sslinit,"sceSslInit"); RES(s,sslfree,"sceSslTerm");} RES(h,httpinit,"sceHttpInit"); RES(h,httpfree,"sceHttpTerm");
    RES(h,tpl,"sceHttpCreateTemplate"); RES(h,tplfree,"sceHttpDeleteTemplate"); RES(h,conn,"sceHttpCreateConnectionWithURL"); RES(h,connfree,"sceHttpDeleteConnection"); RES(h,req,"sceHttpCreateRequestWithURL"); RES(h,reqfree,"sceHttpDeleteRequest"); RES(h,timeout1,"sceHttpSetConnectTimeOut"); RES(h,timeout2,"sceHttpSetResolveTimeOut"); RES(h,timeout3,"sceHttpSetSendTimeOut"); RES(h,timeout4,"sceHttpSetRecvTimeOut"); RES(h,redirect,"sceHttpSetAutoRedirect"); RES(h,header,"sceHttpAddRequestHeader"); RES(h,sendreq,"sceHttpSendRequest"); RES(h,status,"sceHttpGetStatusCode"); RES(h,readreq,"sceHttpReadData"); ready=1; return 1;
}
static int fetch(int ctx,const char *url,char *out,size_t cap,int asset){
    diag("fetch URL=%s",url); int t=STEP(tpl(ctx,"PS4-Ambilight",2,1)),c=-1,r=-1,ok=0,code=0; size_t used=0; if(t<0)return 0;
    if(STEP(timeout1(t,3000000))<0||STEP(timeout2(t,3000000))<0||STEP(timeout3(t,3000000))<0||STEP(timeout4(t,3000000))<0||STEP(redirect(t,asset != 0))<0)goto done;
    c=STEP(conn(t,url,false)); if(c<0)goto done; r=STEP(req(c,0,url,0)); if(r<0)goto done;
    if(asset==1&&STEP(header(r,"Accept","application/octet-stream",1))<0)goto done;
    if(STEP(sendreq(r,NULL,0))<0||STEP(status(r,&code))<0||code!=200)goto done;
    uint64_t start=sceKernelGetProcessTime(); while(used<cap-1 && sceKernelGetProcessTime()-start<10000000){int n=STEP(readreq(r,out+used,cap-1-used)); if(n<0)break; if(!n){out[used]=0;ok=1;break;} used+=n;}
 done: diag("fetch result=%d HTTP=%d bytes=%u",ok,code,(unsigned)used); if(r>=0)reqfree(r); if(c>=0)connfree(c); tplfree(t); return ok;
}
static int version_asset(int ctx,const char *json,const char *name,char out[16]){char url[256]; if(!github_json_find_asset_url(json,name,url,sizeof(url))||strncmp(url,"https://api.github.com/repos/",29))return 0; return fetch(ctx,url,out,16,1)&&ambient_version_newer(out,out)==0;}
static int dev_base(char *out,size_t cap){
    ini_table_s *t=ini_table_create(); if(!t)return 0;
    int ok=ini_table_read_from_file(t,AMBIENT_CONFIG_PATH)&&update_source_normalize(ini_table_get_entry(t,"dev","update_base_url"),out,cap);
    ini_table_destroy(t); return ok;
}
static int get_version(int ctx,const char *base,const char *json,const char *name,char out[16]){
    if(!base[0])return version_asset(ctx,json,name,out);
    char url[512]; int n=snprintf(url,sizeof(url),"%s/%s",base,name);
    return n>0&&(size_t)n<sizeof(url)&&fetch(ctx,url,out,16,2)&&ambient_version_newer(out,out)==0;
}
static int installed_app(char out[16]) {
    int fd=STEP(sceKernelOpen(AMB_APP_VERSION_LEGACY,O_RDONLY,0));
    if(fd<0)fd=STEP(sceKernelOpen(AMB_APP_VERSION,O_RDONLY,0));
    if(fd<0){diag("installed app version file unavailable");return 0;}
    char data[16]; int n=STEP((int)sceKernelRead(fd,data,sizeof(data))); sceKernelClose(fd);
    if(n<=0||n>=sizeof(data)||memchr(data,0,n)){diag("invalid installed app version length/content");return 0;}
    data[n]=0;
    if(ambient_version_newer(data,data)!=0){diag("invalid installed app version syntax");return 0;}
    while(n>0&&(data[n-1]=='\n'||data[n-1]=='\r'))data[--n]=0;
    memcpy(out,data,n+1);diag("installed app version=%s",out);return 1;
}
/* A stale calendar date is valid for elapsed-time throttling. Missing or
 * unreadable timestamps and clock rollback must not block updates. */
static long long read_stamp(const char *path){
    char b[32]={0}, *end;
    int fd=sceKernelOpen(path,0,0);
    if(fd<0)return -1;
    int n=(int)sceKernelRead(fd,b,sizeof(b)-1);
    sceKernelClose(fd);
    if(n<=0||n>=(int)sizeof(b)-1||memchr(b,0,n))return -1;
    long long last=strtoll(b,&end,10), now=(long long)time(NULL);
    if(end==b||(*end!='\0'&&strcmp(end,"\n")!=0)||last<0||now<0||last>now)return -1;
    return last;
}
static int due(const char *path, long interval){
    long long last=read_stamp(path), now=(long long)time(NULL);
    return last<0||now<0||now-last>=interval;
}
/* Only the updated owner migrates its own timestamps. Never discard an
 * unreadable legacy file or replace a newer valid organized timestamp. */
static void migrate_stamp(const char *legacy,const char *organized){
    long long old=read_stamp(legacy), current=read_stamp(organized);
    if(old<0)return;
    if(current>=old){
        if(read_stamp(legacy)==old && read_stamp(organized)>=old)
            sceKernelUnlink(legacy);
    }else if(read_stamp(legacy)==old && read_stamp(organized)==current){
        sceKernelRename(legacy,organized);
    }
}
static void stamp(const char *path){char b[32],tmp[160]; snprintf(tmp,sizeof(tmp),"%s.%d.tmp",path,(int)getpid()); int n=snprintf(b,sizeof(b),"%lld\n",(long long)time(NULL));int fd=sceKernelOpen(tmp,0x601,0666);if(fd<0)return;size_t w=sceKernelWrite(fd,b,n);sceKernelClose(fd);if(w==(size_t)n)sceKernelRename(tmp,path);else sceKernelUnlink(tmp);}
static void check(int shell){const char *path=shell?ROOT "update-shell.time":ROOT "update-game.time"; const char *attempt=shell?ROOT "update-shell-attempt.time":ROOT "update-game-attempt.time"; char newpath[160], newattempt[160]; sceKernelMkdir(AMB_ROOT,0777); sceKernelMkdir(AMB_STATE,0777); snprintf(newpath,sizeof(newpath),"%s/%s",AMB_STATE,strrchr(path,'/')+1); snprintf(newattempt,sizeof(newattempt),"%s/%s",AMB_STATE,strrchr(attempt,'/')+1); migrate_stamp(path,newpath); migrate_stamp(attempt,newattempt); if(!due(path,86400)||!due(attempt,3600)||!due(newpath,86400)||!due(newattempt,3600))return; stamp(newattempt); char base[256]={0}; int dev=dev_base(base,sizeof(base)); diag("dev=%d base=%s",dev,base); int tls=!base[0]||strncmp(base,"http://",7)!=0; diag("TLS required=%d",tls); if(!resolve_http(tls)){diag("resolve failed");return;} STEP(netinit()); int p=STEP(pool("ambientUpdate",4096,0));if(p<0)return;int s=tls?STEP(sslinit(256*1024)):-1;if(tls&&s<0){poolfree(p);return;}int h=STEP(httpinit(p,s,4*1024*1024));if(h<0){if(s>=0)sslfree(s);poolfree(p);return;}char tagApi[800]; int tag=update_source_tag_api(base,tagApi,sizeof(tagApi)); char *json=(!base[0]||tag==1)?malloc(65536):NULL;char remote[16],app[16],local[16];int newer=0,appnew=0,known=0;
    if(tag>=0 && ((base[0]&&!tag)||(json&&fetch(h,tag?tagApi:API,json,65536,0)))){
        if(tag)base[0]=0;
        if(get_version(h,base,json,shell?"ps4_shell_feed.version":"ps4_ambient_light.version",remote)){diag("plugin local=%s remote=%s",shell?SHELL_VERSION:AMBIENT_VERSION_STRING,remote);known=1;newer=ambient_version_newer(shell?SHELL_VERSION:AMBIENT_VERSION_STRING,remote)==1;}
        if(!shell){int local_ok=installed_app(local); int remote_ok=get_version(h,base,json,"ps4-ambilight-app.version",app); diag("app local_ok=%d remote_ok=%d",local_ok,remote_ok); if(local_ok&&remote_ok){diag("app local=%s remote=%s",local,app);known=1;appnew=ambient_version_newer(local,app)==1;}}
    }
    free(json);httpfree(h);if(s>=0)sslfree(s);poolfree(p);
    diag("comparison known=%d plugin_new=%d app_new=%d",known,newer,appnew);
    if(known){stamp(newpath);}
    if(newer&&appnew)NotifyStatic(TEX_ICON_SYSTEM,"PS4 Ambilight and game plugin updates available. Open PS4 Ambilight to update.");
    else if(newer)NotifyStatic(TEX_ICON_SYSTEM,shell?"PS4 Ambilight Shell Feed update available. Open PS4 Ambilight to update.":"PS4 Ambilight game plugin update available. Open PS4 Ambilight to update.");
    else if(appnew)NotifyStatic(TEX_ICON_SYSTEM,"PS4 Ambilight update available. Open PS4 Ambilight to update.");
}
void *ambient_game_update_worker(void *unused){(void)unused;sleep(5);check(0);return NULL;}
void *ambient_shell_update_worker(void *unused){(void)unused;sleep(15);for(;;){check(1);sleep(3600);}return NULL;}
