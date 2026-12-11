all: download

download: download.c ftp.c url.c
	cc -Wall -Wextra -o download download.c ftp.c url.c

clean:
	rm -f download

.PHONY: all clean
