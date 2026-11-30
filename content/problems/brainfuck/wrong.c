#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* Bug: stores getchar() straight into the cell, so EOF becomes 255 instead
   of leaving the cell unchanged. */

#define TAPE 30000

static unsigned char tape[TAPE];   /* static: too big for a small stack */

int main(void)
{
    size_t len = 0, cap = 4096, plen, in_pos, in_len, i, pc;
    unsigned char *buf = malloc(cap), *in;

    size_t *jump, *stack, sp = 0, ptr = 0;
    int c;

    if (!buf) return 1;
    while ((c = getchar()) != EOF) {
        if (len == cap) {
            unsigned char *nb = realloc(buf, cap *= 2);
            if (!nb) return 1;
            buf = nb;
        }
        buf[len++] = (unsigned char)c;
    }

    /* Find the separator: a line that is exactly "!" (ending in \n or EOF). */
    plen = len;
    in_pos = len;
    for (i = 0; i < len; i++) {
        if ((i == 0 || buf[i - 1] == '\n') && buf[i] == '!' &&
            (i + 1 == len || buf[i + 1] == '\n')) {
            plen = i;
            in_pos = i + 1 < len ? i + 2 : len;
            break;
        }
    }
    in = buf + in_pos;
    in_len = len - in_pos;

    /* Precompute matching brackets with a stack of '[' offsets. */
    jump = malloc((plen + 1) * sizeof *jump);
    stack = malloc((plen + 1) * sizeof *stack);
    if (!jump || !stack) return 1;
    for (i = 0; i < plen; i++) {
        if (buf[i] == '[') {
            stack[sp++] = i;
        } else if (buf[i] == ']') {
            if (sp == 0) {
                /* Every earlier '[' is matched, so this is the first unmatched bracket. */
                printf("error: unmatched ] at offset %zu\n", i);
                return 0;
            }
            jump[i] = stack[--sp];
            jump[jump[i]] = i;
        }
    }
    if (sp) {
        /* The bottom of the stack is the leftmost unmatched '['. */
        printf("error: unmatched [ at offset %zu\n", stack[0]);
        return 0;
    }

    memset(tape, 0, sizeof tape);
    for (pc = 0; pc < plen; pc++) {
        switch (buf[pc]) {
        case '>': ptr = ptr == TAPE - 1 ? 0 : ptr + 1; break;
        case '<': ptr = ptr == 0 ? TAPE - 1 : ptr - 1; break;
        case '+': tape[ptr]++; break;
        case '-': tape[ptr]--; break;
        case '.': putchar(tape[ptr]); break;
        case ',': tape[ptr] = in_len ? (in_len--, *in++) : (unsigned char)EOF; break;
        case '[': if (!tape[ptr]) pc = jump[pc]; break;   /* loop's pc++ steps past ] */
        case ']': if (tape[ptr]) pc = jump[pc]; break;    /* pc++ steps past [ */
        default: break;
        }
    }
    free(jump);
    free(stack);
    free(buf);
    return 0;
}
