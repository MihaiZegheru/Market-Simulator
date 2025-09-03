#include "common.h"

#include <inttypes.h>

#include <sys/types.h>
#include <sys/socket.h>

int recv_all(int sockfd, const void *buf) {
    int res;
    size_t bytes_received = 0;
    uint8_t message_len;

    // TODO(b/0007): Optimise and add operation type and message size in the
    // same uint8_t.

    size_t bytes_left = sizeof(message_len);
    while (bytes_left) {
        res = recv(sockfd, (void *)(&message_len + bytes_received), bytes_left, 0);
        if (res < 0) {
            return -1;
        }
        if (res == 0) {
            return 0;
        }
        bytes_received += res;
        bytes_left -= res;
    }

    bytes_received = 0;
    bytes_left = message_len - sizeof(message_len);
    while (bytes_left) {
        res = recv(sockfd, (void *)((const char *)buf + bytes_received), bytes_left, 0);
        if (res < 0) {
            return -1;
        }
        bytes_received += res;
        bytes_left -= res;
    }
    return message_len - sizeof(message_len);
}

int send_all(int sockfd, const void *buf, size_t len) {
    int res;
    size_t bytes_sent = 0;
    uint8_t message_len = len + sizeof(message_len);

    size_t bytes_left = sizeof(message_len);
    while (bytes_left) {
        res = send(sockfd, (const void *)(&message_len + bytes_sent), bytes_left, 0);
        if (res < 0) {
            return -1;
        }
        bytes_sent += res;
        bytes_left -= res;
    }

    bytes_sent = 0;
    bytes_left = len;
    while (bytes_left) {
        res = send(sockfd, (const void *)((const char *)buf + bytes_sent), bytes_left, 0);
        if (res < 0) {
            return -1;
        }
        bytes_sent += res;
        bytes_left -= res;
    }
    return len;
}

void error(const char *msg) {
    perror(msg);
    exit(0);
}
