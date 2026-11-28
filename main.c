#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <openssl/err.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#define PORT    "5000"
#define BACKLOG 20

struct server {
    int              listen_fd;
    struct addrinfo* addrs;
};

int server_listen(struct server* s) {
    struct addrinfo* addr;

    for (addr = s->addrs; addr != NULL; addr = s->addrs->ai_next) {
        s->listen_fd =
            socket(addr->ai_family, addr->ai_socktype, addr->ai_protocol);
        if (s->listen_fd == -1) {
            perror("server: socket");
            continue;
        }

        // TODO
        // Revisit setsockopt - what do?
        int yes = 1;
        if (setsockopt(s->listen_fd, SOL_SOCKET, SO_REUSEADDR, &yes,
                       sizeof(int)) == -1) {
            perror("setsockopt");
            exit(1);
        }

        if (bind(s->listen_fd, addr->ai_addr, addr->ai_addrlen) == -1) {
            close(s->listen_fd);
            perror("server: bind");
            continue;
        }

        break;
    }

    if (addr == NULL) {
        fprintf(stderr, "server: failed to bind\n");
        exit(1);
    }

    freeaddrinfo(s->addrs);

    if (listen(s->listen_fd, BACKLOG) == -1) {
        perror("listen");
        exit(1);
    }

    return 0;
}

int main(void) {
    struct addrinfo hints = {0};
    hints.ai_family       = AF_UNSPEC;
    hints.ai_socktype     = SOCK_STREAM;
    // hints.ai_flags        = AI_PASSIVE;

    struct addrinfo* addrs;

    int status = getaddrinfo(NULL, PORT, &hints, &addrs);
    if (status != 0) {
        fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(status));
        exit(1);
    }

    struct server s = {
        .listen_fd = 0,
        .addrs     = addrs,
    };

    if (server_listen(&s) == -1) {
        fprintf(stderr, "server_listen failed\n");
        exit(1);
    }

    while (1) {
        int                conn_fd;
        struct sockaddr_in client_addr;
        socklen_t          client_len = sizeof(client_addr);

        conn_fd =
            accept(s.listen_fd, (struct sockaddr*)&client_addr, &client_len);
        if (conn_fd == -1) {
            perror("accept");
            exit(1);
        }

        // now we're accepting  connections...
        // I think from here
    }

    return 0;
}
