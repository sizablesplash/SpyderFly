#ifndef SPF_CONF_H
#define SPF_CONF_H

#include <stddef.h>

typedef enum {
    SPF_DIRECTIVE,      /* name arg ... ;  */
    SPF_BLOCK_START,    /* name arg ... {  */
    SPF_BLOCK_END       /* }  (argc == 0)  */
} spf_event_t;

/*
 * Called once per event.  argv[0] is the directive name.  The strings are
 * only valid during the call, so strdup() anything you want to keep.
 * Return 0 to continue, nonzero to stop parsing.
 */
typedef int (*spf_handler_t)(void *ctx, spf_event_t event,
                             size_t argc, char **argv, unsigned line);

/* Returns 0 on success, -1 on error (message printed to stderr). */
int spf_conf_parse(const char *path, spf_handler_t handler, void *ctx);

#endif
