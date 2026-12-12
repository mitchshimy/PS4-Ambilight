#ifndef AMBIENT_UPDATE_NOTICE_H
#define AMBIENT_UPDATE_NOTICE_H
#include <stddef.h>
#include <stdint.h>
int ambient_version_newer(const char *local, const char *remote);
int ambient_sfo_version(const unsigned char *data, size_t size, char out[16]);
void *ambient_game_update_worker(void *unused);
void *ambient_shell_update_worker(void *unused);
#endif
