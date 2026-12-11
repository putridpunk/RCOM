/*
 * RCOM Lab 2 - FTP download
 * ./download ftp://[user:password@]host[:port]/path
 */

#include "ftp.h"
#include "url.h"

#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

int main(int argc, char *argv[])
{
    struct Url url;
    char reply[BUFFER_SIZE];
    char buffer[BUFFER_SIZE];
    char ip[64];
    char dir[512];
    char *filename;
    char *slash;
    char *start;
    const char *remote;
    int control, data, code, received, port;
    int h1, h2, h3, h4, p1, p2;
    long total = 0;
    FILE *file;

    if (argc != 2) {
        fprintf(stderr, "Usage: %s ftp://[user:password@]host[:port]/path\n",
                argv[0]);
        return 1;
    }
    if (parse_url(argv[1], &url) < 0)
        return 1;

    slash = strrchr(url.path, '/');
    filename = slash != NULL ? slash + 1 : url.path;
    if (filename[0] == '\0') {
        fprintf(stderr, "Error: URL has no file name\n");
        return 1;
    }

    printf("Host: %s\nPort: %d\nUser: %s\nPath: %s\n",
           url.host, url.port, url.user, url.path);

    control = connect_server(url.host, url.port);
    if (control < 0)
        return 1;

    code = recv_reply(control, reply);
    if (code != 220) {
        fprintf(stderr, "Error: expected 220, got %d\n", code);
        return 1;
    }

    if (send_command(control, "USER %s", url.user) < 0)
        return 1;
    code = recv_reply(control, reply);
    if (code == 331) {
        if (send_command(control, "PASS %s", url.password) < 0)
            return 1;
        code = recv_reply(control, reply);
        if (code != 230) {
            fprintf(stderr, "Error: login failed, got %d\n", code);
            return 1;
        }
    } else if (code != 230) {
        fprintf(stderr, "Error: login failed, got %d\n", code);
        return 1;
    }

    if (send_command(control, "TYPE I") < 0)
        return 1;
    code = recv_reply(control, reply);
    if (code != 200) {
        fprintf(stderr, "Error: expected 200, got %d\n", code);
        return 1;
    }

    /* Enter the directory first; fall back to the full path in RETR. */
    remote = url.path;
    if (slash != NULL && slash != url.path) {
        snprintf(dir, sizeof(dir), "%.*s", (int)(slash - url.path), url.path);
        if (send_command(control, "CWD %s", dir) < 0)
            return 1;
        code = recv_reply(control, reply);
        if (code != 250 && dir[0] != '/') {
            if (send_command(control, "CWD /%s", dir) < 0)
                return 1;
            code = recv_reply(control, reply);
        }
        if (code == 250)
            remote = filename;
    }

    if (send_command(control, "PASV") < 0)
        return 1;
    code = recv_reply(control, reply);
    if (code != 227) {
        fprintf(stderr, "Error: expected 227, got %d\n", code);
        return 1;
    }
    start = strchr(reply, '(');
    if (start == NULL ||
        sscanf(start, "(%d,%d,%d,%d,%d,%d)",
               &h1, &h2, &h3, &h4, &p1, &p2) != 6 ||
        h1 < 0 || h1 > 255 || h2 < 0 || h2 > 255 || h3 < 0 || h3 > 255 ||
        h4 < 0 || h4 > 255 || p1 < 0 || p1 > 255 || p2 < 0 || p2 > 255) {
        fprintf(stderr, "Error: invalid PASV reply: %s\n", reply);
        return 1;
    }
    snprintf(ip, sizeof(ip), "%d.%d.%d.%d", h1, h2, h3, h4);
    port = p1 * 256 + p2;
    printf("Data server: %s port %d\n", ip, port);

    data = connect_server(ip, port);
    if (data < 0)
        return 1;

    if (send_command(control, "RETR %s", remote) < 0)
        return 1;
    code = recv_reply(control, reply);
    if (code != 150 && code != 125) {
        fprintf(stderr, "Error: expected 150, got %d\n", code);
        return 1;
    }

    file = fopen(filename, "wb");
    if (file == NULL) {
        perror("fopen");
        return 1;
    }
    printf("Saving to %s\n", filename);

    while ((received = recv(data, buffer, sizeof(buffer), 0)) > 0) {
        if (fwrite(buffer, 1, received, file) != (size_t)received) {
            perror("fwrite");
            fclose(file);
            remove(filename);
            return 1;
        }
        total += received;
    }
    if (received < 0) {
        perror("recv");
        fclose(file);
        remove(filename);
        return 1;
    }
    if (fclose(file) != 0) {
        perror("fclose");
        remove(filename);
        return 1;
    }
    close(data);

    code = recv_reply(control, reply);
    if (code != 226 && code != 250) {
        fprintf(stderr, "Error: expected 226, got %d\n", code);
        remove(filename);
        return 1;
    }

    send_command(control, "QUIT");
    recv_reply(control, reply);
    close(control);

    printf("Downloaded %s (%ld bytes)\n", filename, total);
    return 0;
}
