#ifndef URL_H
#define URL_H

struct Url {
    char user[256];
    char password[256];
    char host[256];
    int port;
    char path[512];
};

int parse_url(const char *url, struct Url *u);

#endif
