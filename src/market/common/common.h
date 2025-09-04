#ifndef COMMMON_H__
#define COMMMON_H__

#include <ostream>
#include <unistd.h>

const bool kUseLoopbackFlag = true;

int recv_all(int sockfd, const void *buf);
int send_all(int sockfd, const void *buf, size_t len);

void error(const char *msg);

#endif // COMMMON_H__
