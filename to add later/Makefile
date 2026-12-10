CFLAGS = -std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -pedantic -g

spfconf: main.c spf_conf.c spf_conf.h
	$(CC) $(CFLAGS) -o $@ main.c spf_conf.c

clean:
	rm -f spfconf
