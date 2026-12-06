#include "net.h"

#include <kos.h>

#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

static uint8_t send_queue[4096];
static size_t send_len;

static int has_octets(const uint8_t address[4]) {
    return address[0] | address[1] | address[2] | address[3];
}

int net_ethernet_present(void) {
    return net_default_dev != NULL;
}

int net_has_address(void) {
    return net_default_dev && has_octets(net_default_dev->ip_addr);
}

void net_use_public_dns(void) {
    if(!net_default_dev)
        return;
    net_default_dev->dns[0] = 1;
    net_default_dev->dns[1] = 1;
    net_default_dev->dns[2] = 1;
    net_default_dev->dns[3] = 1;
    printf("dreamtelnet: using DNS 1.1.1.1\n");
}

void net_ensure_dns(void) {
    if(!net_default_dev)
        return;
    if(has_octets(net_default_dev->dns))
        return;
    net_default_dev->dns[0] = 1;
    net_default_dev->dns[1] = 1;
    net_default_dev->dns[2] = 1;
    net_default_dev->dns[3] = 1;
    printf("dreamtelnet: no DNS from the network, using 1.1.1.1\n");
}

void net_format_link(char *dest, size_t capacity) {
    if(!net_default_dev) {
        snprintf(dest, capacity, "No Ethernet adapter");
        return;
    }
    snprintf(dest, capacity, "%s %u.%u.%u.%u",
             net_default_dev->name,
             net_default_dev->ip_addr[0], net_default_dev->ip_addr[1],
             net_default_dev->ip_addr[2], net_default_dev->ip_addr[3]);
}

static void set_err(char *err, size_t err_len, const char *text) {
    if(err && err_len)
        snprintf(err, err_len, "%s", text);
}

static const char *resolver_error(int error) {
    switch(error) {
        case EAI_AGAIN: return "temporary DNS failure";
        case EAI_FAIL: return "DNS server failure";
        case EAI_NONAME: return "host not found";
        case EAI_MEMORY: return "out of memory";
        default: return "DNS lookup failed";
    }
}

int net_connect(const char *host, int port, int timeout_ms,
                char *err, size_t err_len) {
    struct addrinfo hints;
    struct addrinfo *list = NULL;
    struct addrinfo *item;
    char service[8];
    int resolver;
    int fd = -1;

    send_len = 0;
    snprintf(service, sizeof(service), "%d", port);
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;
    resolver = getaddrinfo(host, service, &hints, &list);
    if(resolver != 0) {
        char detail[48];
        snprintf(detail, sizeof(detail), "%s (%d)", resolver_error(resolver), resolver);
        set_err(err, err_len, detail);
        printf("dreamtelnet: dns error %d for %s\n", resolver, host);
        return -1;
    }

    for(item = list; item; item = item->ai_next) {
        const struct sockaddr_in *ipv4 = (const struct sockaddr_in *)item->ai_addr;
        char ip[INET_ADDRSTRLEN];
        int candidate;
        int result;
        struct pollfd wait;

        inet_ntop(AF_INET, &ipv4->sin_addr, ip, sizeof(ip));
        printf("dreamtelnet: trying %s:%d\n", ip, port);
        candidate = socket(item->ai_family, item->ai_socktype, item->ai_protocol);
        if(candidate < 0)
            continue;
        if(fcntl(candidate, F_SETFL, O_NONBLOCK) < 0) {
            close(candidate);
            continue;
        }
        result = connect(candidate, item->ai_addr, item->ai_addrlen);
        if(result < 0 && errno != EINPROGRESS) {
            set_err(err, err_len, strerror(errno));
            close(candidate);
            continue;
        }
        if(result < 0) {
            wait.fd = candidate;
            wait.events = POLLOUT;
            result = poll(&wait, 1, timeout_ms);
            if(result <= 0) {
                set_err(err, err_len, result == 0 ? "timed out" : strerror(errno));
                close(candidate);
                continue;
            }
            {
                int so = 0;
                socklen_t sol = sizeof(so);
                if(getsockopt(candidate, SOL_SOCKET, SO_ERROR, &so, &sol) < 0 || so) {
                    set_err(err, err_len, strerror(so ? so : errno));
                    close(candidate);
                    continue;
                }
            }
        }
        {
            int on = 1;
            setsockopt(candidate, IPPROTO_TCP, TCP_NODELAY, &on, sizeof(on));
        }
        fd = candidate;
        printf("dreamtelnet: tcp up %s:%d\n", ip, port);
        break;
    }
    freeaddrinfo(list);
    if(fd < 0 && err && err[0] == '\0')
        set_err(err, err_len, "no address worked");
    return fd;
}

int net_send(int fd, const void *data, size_t length) {
    if(fd < 0 || !length)
        return 0;
    if(send_len + length > sizeof(send_queue))
        return -1;
    memcpy(send_queue + send_len, data, length);
    send_len += length;
    net_flush(fd);
    return 0;
}

void net_flush(int fd) {
    int spins = 0;
    if(fd < 0)
        return;
    while(send_len && spins++ < 8) {
        ssize_t sent = send(fd, send_queue, send_len, MSG_DONTWAIT);
        if(sent < 0 && errno == EINTR)
            continue;
        if(sent < 0 && (errno == EAGAIN || errno == EWOULDBLOCK))
            return;
        if(sent <= 0) {
            send_len = 0;
            return;
        }
        send_len -= (size_t)sent;
        if(send_len)
            memmove(send_queue, send_queue + sent, send_len);
    }
}

int net_recv(int fd, void *data, size_t capacity, char *err, size_t err_len) {
    ssize_t got;
    if(fd < 0)
        return 0;
    got = recv(fd, data, capacity, MSG_DONTWAIT);
    if(got < 0 && errno == EINTR)
        return -1;
    if(got < 0 && (errno == EAGAIN || errno == EWOULDBLOCK))
        return -1;
    if(got < 0) {
        set_err(err, err_len, strerror(errno));
        return -2;
    }
    return (int)got;
}

void net_close(int fd) {
    send_len = 0;
    if(fd >= 0)
        close(fd);
}
