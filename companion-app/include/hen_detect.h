#ifndef HEN_DETECT_H
#define HEN_DETECT_H
#include <stdint.h>
#include <stddef.h>
int hen_ipc_request(const unsigned char *,size_t,char *,size_t);
int hen_ipc_request_value(const unsigned char *,size_t,char,char *,size_t);
typedef enum { HEN_UNKNOWN, HEN_GOLDHEN, HEN_NEXHEN, HEN_PS4HEN } hen_kind;
typedef struct { hen_kind kind; int sdk_return, sdk_errno, ipc_signature, nex_directory, net_init; uint64_t raw; unsigned char carry; } hen_result;
/* Caller owns initialized networking when net_ready is nonzero. */
hen_result hen_detect(int net_ready);
extern hen_kind active_hen;
const char *hen_name(hen_kind kind);
#endif
