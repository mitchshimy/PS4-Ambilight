#include "update_notice.h"
#include <string.h>
static int parse(const char *s, unsigned v[3]) {
    unsigned i=0; memset(v,0,3*sizeof(*v));
    for (;;) { unsigned n=0, digits=0; while (*s>='0' && *s<='9') { if (++digits>4) return 0; n=n*10+*s++-'0'; }
        if (!digits) return 0;
        v[i++]=n; if (*s!='.') break; if(i==3) return 0; ++s; }
    while (*s=='\n'||*s=='\r') ++s;
    return i>=2 && !*s;
}
int ambient_version_newer(const char *local,const char *remote) { unsigned a[3],b[3]; if(!parse(local,a)||!parse(remote,b)) return -1; for(int i=0;i<3;i++) if(a[i]!=b[i]) return b[i]>a[i]; return 0; }
static unsigned u16(const unsigned char *p){return p[0]|(unsigned)p[1]<<8;}
static unsigned u32(const unsigned char *p){return u16(p)|(uint32_t)u16(p+2)<<16;}
int ambient_sfo_version(const unsigned char *d,size_t n,char out[16]) {
    if(n<20||memcmp(d,"\0PSF",4)) return 0;
    size_t k=u32(d+8),v=u32(d+12),count=u32(d+16);
    if(k>n||v>n||k>v||count>(n-20)/16) return 0;
    for(size_t i=0;i<count;i++){const unsigned char *e=d+20+i*16; size_t ko=u16(e),vo=u32(e+12),len=u32(e+4);
        if(ko>v-k||v-k-ko<8||memcmp(d+k+ko,"APP_VER",8)) continue;
        if(vo>n-v||len>n-v-vo||len<2||len>16||d[v+vo+len-1]) return 0;
        memcpy(out,d+v+vo,len); return ambient_version_newer(out,out)==0;
    } return 0;
}
