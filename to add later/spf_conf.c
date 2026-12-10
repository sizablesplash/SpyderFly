/*
 * Configuration parser for SpyderFly.
 *
 * The tokenizer is adapted from NGINX src/core/ngx_conf_file.c:
 * Copyright (C) Igor Sysoev
 * Copyright (C) Nginx, Inc.
 * (BSD 2-clause license; ship NGINX's LICENSE text with this code.)
 */

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "spf_conf.h"

#define SPF_CONF_BUFFER  4096
#define SPF_MAX_DEPTH    32

enum { TOK_ERROR = -1, TOK_OK, TOK_BLOCK_START, TOK_BLOCK_DONE, TOK_FILE_DONE };

typedef struct {
    const char  *path;
    int          fd;
    off_t        size, offset;
    unsigned     line;

    char         buf[SPF_CONF_BUFFER];
    char        *pos, *last;

    char       **argv;          /* words of the current directive */
    size_t       argc, cap;
} spf_conf_t;


static int
fail(const spf_conf_t *cf, const char *msg)
{
    fprintf(stderr, "spyderfly: %s in %s:%u\n", msg, cf->path, cf->line);
    return TOK_ERROR;
}


static int
unexpected(const spf_conf_t *cf, char ch)
{
    char  msg[] = "unexpected \"?\"";

    msg[12] = ch;
    return fail(cf, msg);
}


static void
clear_args(spf_conf_t *cf)
{
    while (cf->argc) {
        free(cf->argv[--cf->argc]);
    }
}


/* replaces ngx_array_push() + ngx_pnalloc() + the unescaping loop */
static int
push_word(spf_conf_t *cf, const char *src, const char *end)
{
    char   *word, *dst, **argv;
    size_t  cap;

    if (cf->argc == cf->cap) {
        cap = cf->cap ? cf->cap * 2 : 8;
        argv = realloc(cf->argv, cap * sizeof(char *));
        if (argv == NULL) {
            return -1;
        }
        cf->argv = argv;
        cf->cap = cap;
    }

    word = malloc((size_t) (end - src) + 1);
    if (word == NULL) {
        return -1;
    }

    for (dst = word; src < end; ) {
        if (*src == '\\') {
            switch (src[1]) {
            case '"':
            case '\'':
            case '\\':
                src++;
                break;

            case 't':
                *dst++ = '\t';
                src += 2;
                continue;

            case 'r':
                *dst++ = '\r';
                src += 2;
                continue;

            case 'n':
                *dst++ = '\n';
                src += 2;
                continue;
            }
        }

        *dst++ = *src++;
    }

    *dst = '\0';
    cf->argv[cf->argc++] = word;

    return 0;
}


static int
read_token(spf_conf_t *cf)
{
    char    *start, ch;
    size_t   len, size;
    ssize_t  n;
    int      found, need_space, last_space, sharp_comment, variable;
    int      quoted, s_quoted, d_quoted;
    unsigned start_line;

    found = need_space = sharp_comment = variable = 0;
    quoted = s_quoted = d_quoted = 0;
    last_space = 1;

    clear_args(cf);
    start = cf->pos;
    start_line = cf->line;

    for ( ;; ) {

        if (cf->pos >= cf->last) {

            if (cf->offset >= cf->size) {
                if (cf->argc > 0 || !last_space) {
                    return fail(cf, "unexpected end of file, "
                                    "expecting \";\" or \"}\"");
                }
                return TOK_FILE_DONE;
            }

            /* keep the partial word, refill the rest of the buffer */

            len = (size_t) (cf->pos - start);

            if (len == SPF_CONF_BUFFER) {
                cf->line = start_line;
                return fail(cf, d_quoted || s_quoted
                                ? "too long parameter, probably missing "
                                  "terminating quote"
                                : "too long parameter");
            }

            if (len) {
                memmove(cf->buf, start, len);
            }

            size = SPF_CONF_BUFFER - len;
            if ((off_t) size > cf->size - cf->offset) {
                size = (size_t) (cf->size - cf->offset);
            }

            do {
                n = read(cf->fd, cf->buf + len, size);
            } while (n == -1 && errno == EINTR);

            if (n <= 0) {
                return fail(cf, "read() failed or file was truncated");
            }

            cf->offset += n;
            cf->pos = cf->buf + len;
            cf->last = cf->pos + n;
            start = cf->buf;
        }

        ch = *cf->pos++;

        if (ch == '\n') {
            cf->line++;
            sharp_comment = 0;
        }

        if (sharp_comment) {
            continue;
        }

        if (quoted) {
            quoted = 0;
            continue;
        }

        if (need_space) {
            if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n') {
                last_space = 1;
                need_space = 0;
                continue;
            }

            if (ch == ';') {
                return TOK_OK;
            }

            if (ch == '{') {
                return TOK_BLOCK_START;
            }

            if (ch != ')') {
                return unexpected(cf, ch);
            }

            last_space = 1;
            need_space = 0;
        }

        if (last_space) {

            start = cf->pos - 1;
            start_line = cf->line;

            if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n') {
                continue;
            }

            switch (ch) {

            case ';':
            case '{':
                if (cf->argc == 0) {
                    return unexpected(cf, ch);
                }
                return ch == '{' ? TOK_BLOCK_START : TOK_OK;

            case '}':
                if (cf->argc != 0) {
                    return unexpected(cf, ch);
                }
                return TOK_BLOCK_DONE;

            case '#':
                sharp_comment = 1;
                continue;

            case '\\':
                quoted = 1;
                last_space = 0;
                continue;

            case '"':
                start++;
                d_quoted = 1;
                last_space = 0;
                continue;

            case '\'':
                start++;
                s_quoted = 1;
                last_space = 0;
                continue;

            case '$':
                variable = 1;
                last_space = 0;
                continue;

            default:
                last_space = 0;
            }

        } else {
            if (ch == '{' && variable) {
                continue;
            }

            variable = 0;

            if (ch == '\\') {
                quoted = 1;
                continue;
            }

            if (ch == '$') {
                variable = 1;
                continue;
            }

            if (d_quoted) {
                if (ch == '"') {
                    d_quoted = 0;
                    need_space = 1;
                    found = 1;
                }

            } else if (s_quoted) {
                if (ch == '\'') {
                    s_quoted = 0;
                    need_space = 1;
                    found = 1;
                }

            } else if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n'
                       || ch == ';' || ch == '{')
            {
                last_space = 1;
                found = 1;
            }

            if (found) {
                if (push_word(cf, start, cf->pos - 1) != 0) {
                    return fail(cf, "out of memory");
                }

                if (ch == ';') {
                    return TOK_OK;
                }

                if (ch == '{') {
                    return TOK_BLOCK_START;
                }

                found = 0;
            }
        }
    }
}


int
spf_conf_parse(const char *path, spf_handler_t handler, void *ctx)
{
    spf_conf_t   cf = { .path = path, .line = 1 };
    struct stat  sb;
    unsigned     depth = 0;
    spf_event_t  event;
    int          rc, result = -1;

    cf.pos = cf.last = cf.buf;

    cf.fd = open(path, O_RDONLY);
    if (cf.fd == -1) {
        fprintf(stderr, "spyderfly: open \"%s\": %s\n", path, strerror(errno));
        return -1;
    }

    if (fstat(cf.fd, &sb) == -1 || !S_ISREG(sb.st_mode)) {
        fprintf(stderr, "spyderfly: \"%s\" is not a regular file\n", path);
        goto done;
    }
    cf.size = sb.st_size;

    for ( ;; ) {
        rc = read_token(&cf);

        if (rc == TOK_ERROR) {
            goto done;
        }

        if (rc == TOK_FILE_DONE) {
            if (depth) {
                fail(&cf, "unexpected end of file, expecting \"}\"");
                goto done;
            }
            result = 0;
            goto done;
        }

        if (rc == TOK_BLOCK_DONE) {
            if (depth == 0) {
                unexpected(&cf, '}');
                goto done;
            }
            depth--;
            event = SPF_BLOCK_END;

        } else if (rc == TOK_BLOCK_START) {
            if (++depth > SPF_MAX_DEPTH) {
                fail(&cf, "blocks nested too deeply");
                goto done;
            }
            event = SPF_BLOCK_START;

        } else {
            event = SPF_DIRECTIVE;
        }

        if (handler(ctx, event, cf.argc, cf.argv, cf.line) != 0) {
            fail(&cf, "directive rejected");
            goto done;
        }
    }

done:

    clear_args(&cf);
    free(cf.argv);
    close(cf.fd);

    return result;
}
