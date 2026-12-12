#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "file_util.h"
#include <orbis/libkernel.h>
#include "plugin_common.h"
static char detail[120];
const char *binloader_config_error(void){return detail;}
#include "hen_detect.h"
#include "app_paths.h"
/* Locate exactly one active key; refuse ambiguous or unknown values. */
static int locate(const char *s, size_t n, const char *section, const char *key, const char *off, const char *on, size_t *a, size_t *b) {
    bool inside=false; int result=-1; unsigned hits=0;
    for(size_t i=0;i<n;) {
        size_t e=i; while(e<n && s[e]!='\n') e++;
        size_t p=i,q=e; i=e<n?e+1:e;
        while(p<q && (s[p]==' '||s[p]=='\t')) p++;
        for(size_t j=p;j<q;j++) if(s[j]==';'||s[j]=='#'){q=j;break;}
        while(q>p && (s[q-1]==' '||s[q-1]=='\t'||s[q-1]=='\r')) q--;
        if(p==q) continue;
        if(s[p]=='['){inside=q-p==strlen(section)+2 && s[q-1]==']' && !memcmp(s+p+1,section,strlen(section));continue;}
        if(!inside) continue;
        size_t k=p; while(k<q && s[k]!='=' && s[k]!=' ' && s[k]!='\t') k++;
        if(k-p!=strlen(key)||memcmp(s+p,key,k-p)) continue;
        if(++hits>1) return -1;
        while(k<q && (s[k]==' '||s[k]=='\t')) k++;
        if(k==q||s[k++]!='=') return -1;
        while(k<q && (s[k]==' '||s[k]=='\t')) k++;
        *a=k;*b=q;
        if(q-k==strlen(off)&&!memcmp(s+k,off,q-k)) result=0;
        else if(q-k==strlen(on)&&!memcmp(s+k,on,q-k)) result=1;
    }
    return result;
}
int binloader_config(bool enable) {
    snprintf(detail,sizeof(detail),"Unsupported HEN");
    const bool nex=active_hen==HEN_NEXHEN;
    if(!nex) return -1;
    const char *path=nex?"/data/nexHEN/config.ini":GOLDHEN_CONFIG_INI;
    const char *on=nex?"true":"1";
    size_t n=0,a=0,b=0; char *s=read_small_file(path,&n); if(!s){snprintf(detail,sizeof(detail),"Cannot read HEN config");return -1;}
    int state=locate(s,n,nex?"services":"BinLoader",nex?"binsrv":"Enabled",nex?"false":"0",on,&a,&b);
    snprintf(detail,sizeof(detail),"INI key missing, ambiguous or invalid");
    if(state==0 && enable && nex){
        /* Same SET_SETTING request as the NexHEN toolbox: string key, bool true. */
        static const unsigned char req[]={0,0,0,3,3,0,0,0,15,
            's','e','r','v','i','c','e','s','.','b','i','n','s','r','v',2,1};
        char reply[256]={0};
        free(s);
        if(!hen_ipc_request(req,sizeof(req),reply,sizeof(reply))){
            snprintf(detail,sizeof(detail),"%s",reply[0]?reply:"NexHEN SET_SETTING IPC failed");
            return -1;
        }
        /* The daemon owns persistence; never fall back to direct writes. */
        /* IPC success authorizes waiting for the actual listening service.
         * Persistence readback can lag; do not abort startup on that basis. */
        return 1;
    }
    free(s);return state;
}
