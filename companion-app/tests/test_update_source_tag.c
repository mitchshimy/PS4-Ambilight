#include "update_source.h"
#include <assert.h>
int main(void) {
 char out[512];
 assert(update_source_tag_api("https://github.com/mitchshimy/PS4-Ambilight/releases/download/v4.0.3-rc1",out,sizeof out)==1);
 assert(!strcmp(out,"https://api.github.com/repos/mitchshimy/PS4-Ambilight/releases/tags/v4.0.3-rc1"));
 assert(update_source_tag_api("",out,sizeof out)==0);
 assert(update_source_tag_api("http://192.168.1.2:8000",out,sizeof out)==0);
 assert(update_source_tag_api("https://github.com/mitchshimy/PS4-Ambilight/releases/download/v4.0.3-rc1?x=1",out,sizeof out)==-1);
 assert(update_source_tag_api("https://github.com/mitchshimy/PS4-Ambilight/releases/download/v4.0.3-rc1",out,8)==-1);
 return 0;
}
