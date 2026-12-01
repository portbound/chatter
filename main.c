#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <openssl/err.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#define PORT        "5000"
#define BACKLOG     20
#define MAX_ROOMS   15
#define MAX_CLIENTS 1000

struct client {
    char           name[64];
    int            sock;
    struct room*   room;
    struct client* prev;
    struct client* next;
};

struct room {
    struct client* c;
};

struct server {
    int              listen_fd;
    struct addrinfo* addrs;
    struct room*     rooms[MAX_ROOMS];
    struct user*     users[MAX_CLIENTS];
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

void client_handle(struct client* c) {
    char*   get_name_msg = "What is your name?";
    ssize_t bytes_sent   = send(c->sock, get_name_msg, strlen(get_name_msg), 0);
    if (bytes_sent == -1) {
        perror("send: get_name_msg");
        exit(1);
    }

    // TODO maybe come up with some collision logic?
    // Could just generate a random 4 digit int followed by hash, e.g. #1234
    // hacker_man -> hacker_man#1234
    char    get_name_reply[64];
    ssize_t bytes_received =
        recv(c->sock, get_name_reply, sizeof(get_name_reply), 0);
    if (bytes_received == -1) {
        perror("recv: get_name_reply");
        exit(1);
    }

    // TODO there's probably a better way to do this aside from assigning all 64
    // bytes if someones name is only 8 for e.g.
    c->name = get_name_reply;

    // clients are pushed onto room->clients
    // (new) -> (0) -> (1) -> (2) -> etc.
    // newest client would basically have next point to the last prev
    // client prev would be NULL need some sort of mutex/lock to make sure
    // we can update the last client

    struct client* last = c->room->c;

    // set pointer to next client in list
    c->next = last;

    // set pointer to self on next client in list
    last->prev = c;

    // update self as newest in room
    c->room->c = c;

    // now when we send a message, the shape should look something like this?
    // starting with the first client in the list, if the next client is not
    // null, advance in the chain
    for (struct client* cl = c->room->c; cl->next != NULL; cl = cl->next) {
        if (cl->name == c->name) {
            continue;
        }

        // broadcast the msg
    }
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
        int                     conn_fd;
        struct sockaddr_storage conn;
        socklen_t               conn_len = sizeof(conn);

        conn_fd = accept(s.listen_fd, (struct sockaddr*)&conn, &conn_len);
        if (conn_fd == -1) {
            perror("accept");
            exit(1);
        }

        printf("%hu\n", conn.ss_family);

        struct client c = {.sock = conn_fd};

        // wrap this in a thread
        client_handle(&c);
    }

    return 0;
}
