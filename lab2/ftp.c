#include "ftp.h"

#include <ctype.h>
#include <netdb.h>
#include <netinet/in.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

/* Resolve host and connect. Returns the socket fd, or -1. */
int connect_server(const char *host, int port)
{
    struct hostent *h = gethostbyname(host);
    struct sockaddr_in addr;
    struct timeval timeout = {30, 0};
    int fd;

    if (h == NULL || h->h_addr_list == NULL ||
        h->h_addr_list[0] == NULL) {
        fprintf(stderr, "Error: cannot resolve %s\n", host);
        return -1;
    }
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr = *(struct in_addr *)h->h_addr_list[0];

    fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        perror("socket");
        return -1;
    }
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
    setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));
    if (connect(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("connect");
        close(fd);
        return -1;
    }
    return fd;
}

/* Build a command, add CRLF and write it to the server. */
int send_command(int fd, const char *format, ...)
{
    char buf[BUFFER_SIZE];
    va_list ap;
    int len;

    va_start(ap, format);
    len = vsnprintf(buf, sizeof(buf), format, ap);
    va_end(ap);

    if (len < 0 || len >= (int)sizeof(buf) - 2) {
        fprintf(stderr, "Error: command is too long\n");
        return -1;
    }
    printf("C: %s\n", buf);
    memcpy(buf + len, "\r\n", 2);
    if (send(fd, buf, len + 2, MSG_NOSIGNAL) != len + 2) {
        perror("send");
        return -1;
    }
    return 0;
}

/* Read one line, without the CRLF. Returns 0 on success, -1 on error. */
int read_line(int fd, char *buf)
{
    int i = 0;
    int n = 0;
    char c;

    while ((n = read(fd, &c, 1)) > 0) {
        if (c == '\n')
            break;
        if (c == '\r')
            continue;
        if (i >= BUFFER_SIZE - 1) {
            fprintf(stderr, "Error: line is too long\n");
            return -1;
        }
        buf[i++] = c;
    }
    if (n < 0) {
        perror("read");
        return -1;
    }
    if (n == 0) {
        fprintf(stderr, "Error: connection closed\n");
        return -1;
    }
    buf[i] = '\0';
    return 0;
}

/*
 * Read one FTP reply and return its code.
 * Multi-line replies start with "nnn-" and end with a line "nnn ...".
 * The last line read stays in buf (needed for the PASV reply).
 */
int recv_reply(int fd, char *buf)
{
    char code[4];
    int reply_code;

    if (read_line(fd, buf) < 0)
        return -1;
    if (strlen(buf) < 3 || !isdigit((unsigned char)buf[0]) ||
        !isdigit((unsigned char)buf[1]) ||
        !isdigit((unsigned char)buf[2])) {
        fprintf(stderr, "Error: invalid reply: %s\n", buf);
        return -1;
    }
    memcpy(code, buf, 3);
    code[3] = '\0';
    reply_code = atoi(code);
    printf("S: %s\n", buf);

    if (buf[3] == '-') {
        for (;;) {
            if (read_line(fd, buf) < 0)
                return -1;
            printf("S: %s\n", buf);
            if (strlen(buf) >= 3 && strncmp(buf, code, 3) == 0 &&
                (buf[3] == ' ' || buf[3] == '\0'))
                break;
        }
    }
    return reply_code;
}
