#ifndef FTP_H
#define FTP_H

#define BUFFER_SIZE 1024

int connect_server(const char *host, int port);
int send_command(int fd, const char *format, ...);
/* buf must hold at least BUFFER_SIZE bytes. */
int read_line(int fd, char *buf);
int recv_reply(int fd, char *buf);

#endif
