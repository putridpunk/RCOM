#include "url.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

/* Split ftp://[user[:password]@]host[:port]/path into a struct Url. */
int parse_url(const char *url, struct Url *u)
{
    char copy[1024];
    char *p, *slash, *at, *colon, *host, *user, *password;

    if (strncasecmp(url, "ftp://", 6) != 0) {
        fprintf(stderr, "Error: URL must start with ftp://\n");
        return -1;
    }
    if (strlen(url) >= sizeof(copy)) {
        fprintf(stderr, "Error: URL is too long\n");
        return -1;
    }
    strcpy(copy, url);
    p = copy + 6;

    slash = strchr(p, '/');
    if (slash == NULL || slash[1] == '\0') {
        fprintf(stderr, "Error: URL has no path\n");
        return -1;
    }
    *slash = '\0';

    at = strrchr(p, '@');
    if (at != NULL) {
        *at = '\0';
        host = at + 1;
        user = p;
        password = "";
        colon = strchr(p, ':');
        if (colon != NULL) {
            *colon = '\0';
            password = colon + 1;
        }
    } else {
        host = p;
        user = "anonymous";
        password = "anonymous@";
    }

    u->port = 21;
    colon = strchr(host, ':');
    if (colon != NULL) {
        *colon = '\0';
        char *end;
        long port = strtol(colon + 1, &end, 10);

        if (colon[1] == '\0' || *end != '\0' || port < 1 || port > 65535) {
            fprintf(stderr, "Error: invalid port\n");
            return -1;
        }
        u->port = (int)port;
    }
    if (host[0] == '\0') {
        fprintf(stderr, "Error: URL has no host\n");
        return -1;
    }
    if (strlen(user) >= sizeof(u->user) ||
        strlen(password) >= sizeof(u->password) ||
        strlen(host) >= sizeof(u->host) ||
        strlen(slash + 1) >= sizeof(u->path)) {
        fprintf(stderr, "Error: URL is too long\n");
        return -1;
    }
    strcpy(u->user, user);
    strcpy(u->password, password);
    strcpy(u->host, host);
    strcpy(u->path, slash + 1);

    return 0;
}
