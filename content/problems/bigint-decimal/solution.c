#include <string.h>

/* Both functions build the result least-significant digit first in out
   (as digit values 0-9), then reverse it into a canonical string. */

static char *finish(char *out, size_t len)
{
    size_t i;
    /* Drop high-order zeros, but always keep at least one digit. */
    while (len > 1 && out[len - 1] == 0)
        len--;
    for (i = 0; i < len / 2; i++) {
        char t = out[i];
        out[i] = out[len - 1 - i];
        out[len - 1 - i] = t;
    }
    for (i = 0; i < len; i++)
        out[i] = (char)('0' + out[i]);
    out[len] = '\0';
    return out;
}

char *big_add(const char *a, const char *b, char *out)
{
    size_t la = strlen(a), lb = strlen(b), n = la > lb ? la : lb, i;
    int carry = 0;

    for (i = 0; i < n; i++) {
        int s = carry;
        if (i < la) s += a[la - 1 - i] - '0';
        if (i < lb) s += b[lb - 1 - i] - '0';
        out[i] = (char)(s % 10);
        carry = s / 10;
    }
    out[n] = (char)carry; /* n + 1 digits, plus the NUL: max + 2 bytes */
    return finish(out, n + 1);
}

char *big_mul(const char *a, const char *b, char *out)
{
    size_t la = strlen(a), lb = strlen(b), i, j;

    memset(out, 0, la + lb);
    for (i = 0; i < la; i++) {
        int da = a[la - 1 - i] - '0', carry = 0;
        if (da == 0)
            continue;
        for (j = 0; j < lb; j++) {
            int t = out[i + j] + da * (b[lb - 1 - j] - '0') + carry; /* <= 9 + 81 + 9 */
            out[i + j] = (char)(t % 10);
            carry = t / 10;
        }
        /* out[i + lb] has not been touched by this row yet, and the sum
           of everything so far fits in i + lb + 1 digits, so no ripple. */
        out[i + lb] = (char)(out[i + lb] + carry);
    }
    return finish(out, la + lb);
}
