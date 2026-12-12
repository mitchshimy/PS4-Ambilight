#ifndef NEX_PAYLOAD_AUTOLOAD_H
#define NEX_PAYLOAD_AUTOLOAD_H
#include "payload_ini.h"
#include "hen_detect.h"

/* Read the daemon's payload registry; duplicate entries are ORed by NexHEN. */
static inline bool nex_payload_autoload(const char *s, size_t len, const char *name)
{
    const char *end = s + len;
    if (len >= 3 && !memcmp(s, "\xef\xbb\xbf", 3)) s += 3;
    while (s < end) {
        const char *e = memchr(s, '\n', end-s);
        if (!e) e = end;
        const char *next = e < end ? e+1 : end;
        for (const char *p=s; p<e; ++p) if (*p==';'||*p=='#') { e=p; break; }
        pi_trim(&s,&e);
        const char *q = memchr(s,'?',e-s);
        if (q) {
            const char *ne=q; pi_trim(&s,&ne);
            if ((size_t)(ne-s)==strlen(name) && !memcmp(s,name,ne-s)) {
                bool on=false;
                for (const char *p=q+1; p<e;) {
                    const char *stop=memchr(p,'&',e-p); if (!stop) stop=e;
                    const char *eq=memchr(p,'=',stop-p);
                    const char *ke=eq?eq:stop;
                    if (pi_ieq(p,ke-p,"autoload")) {
                        const char *v=eq?eq+1:stop; size_t n=stop-v;
                        on=!n||pi_ieq(v,n,"1")||pi_ieq(v,n,"true")||pi_ieq(v,n,"yes")||pi_ieq(v,n,"on")||pi_ieq(v,n,"enable")||pi_ieq(v,n,"enabled");
                    }
                    p=stop<e?stop+1:e;
                }
                if (on) return true;
            }
        }
        s=next;
    }
    return false;
}
/* SET_PAYLOAD(string basename, bool enabled, bool automatic=true). */
static inline bool nex_payload_set(bool on, char *reply, size_t cap)
{
    unsigned char req[]={0,0,0,4,3,0,0,0,17,'p','s','4','-','a','m','b','i','l','i','g','h','t','.','b','i','n',2,0,2,1};
    req[sizeof req-3]=on?1:0;
    return hen_ipc_request_value(req,sizeof req,on?'1':'0',reply,cap);
}
#endif
