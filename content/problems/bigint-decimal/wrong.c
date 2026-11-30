/* Bug: strips every leading '0' of the result, so a zero result becomes the
   empty string instead of "0". */
#include <string.h>

static char *finish(char *out, size_t len)
{
    size_t i, k = 0;
    for (i = 0; i < len / 2; i++) {
        char t = out[i];
        out[i] = out[len - 1 - i];
        out[len - 1 - i] = t;
    }
    for (i = 0; i < len; i++)
        out[i] = (char)('0' + out[i]);
    out[len] = '\0';
    while (out[k] == '0')
        k++;
    memmove(out, out + k, len - k + 1);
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
    out[n] = (char)carry;
    return finish(out, n + 1);
}

char *big_mul(const char *a, const char *b, char *out)
{
    size_t la = strlen(a), lb = strlen(b), i, j;
    memset(out, 0, la + lb);
    for (i = 0; i < la; i++) {
        int da = a[la - 1 - i] - '0', carry = 0;
        for (j = 0; j < lb; j++) {
            int t = out[i + j] + da * (b[lb - 1 - j] - '0') + carry;
            out[i + j] = (char)(t % 10);
            carry = t / 10;
        }
        out[i + lb] = (char)(out[i + lb] + carry);
    }
    return finish(out, la + lb);
}
