#include <stdio.h>
#include "spf_conf.h"

/* Demo handler: prints the tree.  Replace with SpyderFly's own logic. */
static int
print_directive(void *ctx, spf_event_t event, size_t argc, char **argv,
                unsigned line)
{
    int  *depth = ctx;

    (void) line;

    if (event == SPF_BLOCK_END) {
        --*depth;
        printf("%*s}\n", *depth * 4, "");
        return 0;
    }

    printf("%*s", *depth * 4, "");
    for (size_t i = 0; i < argc; i++) {
        printf("[%s]", argv[i]);
    }

    if (event == SPF_BLOCK_START) {
        puts(" {");
        ++*depth;
    } else {
        puts("");
    }

    return 0;
}

int
main(int argc, char **argv)
{
    int  depth = 0;

    if (argc != 2) {
        fprintf(stderr, "usage: %s <config>\n", argv[0]);
        return 2;
    }

    return spf_conf_parse(argv[1], print_directive, &depth) ? 1 : 0;
}
