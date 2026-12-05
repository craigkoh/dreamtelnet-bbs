#ifndef DC_BBS_NET_H
#define DC_BBS_NET_H

#include <stddef.h>

int net_ethernet_present(void);
int net_has_address(void);
void net_ensure_dns(void);
void net_use_public_dns(void);
void net_format_link(char *dest, size_t capacity);
/* Blocking connect. Returns a socket, or -1 and writes dest. */
int net_connect(const char *host, int port, int timeout_ms,
                char *err, size_t err_len);
int net_send(int fd, const void *data, size_t length);
void net_flush(int fd);
/* >0 bytes, 0 closed, -1 nothing waiting, -2 error (err set if non-NULL). */
int net_recv(int fd, void *data, size_t capacity, char *err, size_t err_len);
void net_close(int fd);

#endif
