#include <stdarg.h>
#include <stddef.h>
#include <string.h>

/* All output goes through put(): it stores while there is room for the
   character *and* a NUL, and always counts. That one rule gives snprintf
   semantics for free. */
struct out { char *buf; size_t cap, len; };

static void put(struct out *o, char c)
{
    if (o->len + 1 < o->cap)
        o->buf[o->len] = c;
    o->len++;
}

static void pad(struct out *o, char c, size_t n)
{
    while (n--)
        put(o, c);
}

int mini_snprintf(char *buf, size_t cap, const char *fmt, ...)
{
    struct out o = { buf, cap, 0 };
    va_list ap;

    va_start(ap, fmt);
    while (*fmt) {
        int left = 0, zero = 0;
        size_t width = 0, len, slen = 0;
        char tmp[16], sign = 0;
        const char *s;

        if (*fmt != '%') { put(&o, *fmt++); continue; }
        fmt++;
        for (;; fmt++) {
            if (*fmt == '-') left = 1;
            else if (*fmt == '0') zero = 1;
            else break;
        }
        while (*fmt >= '0' && *fmt <= '9')
            width = width * 10 + (size_t)(*fmt++ - '0');

        switch (*fmt++) {
        case '%':
            put(&o, '%');
            continue;
        case 'c':
            tmp[0] = (char)(unsigned char)va_arg(ap, int);
            s = tmp; slen = 1; zero = 0;
            break;
        case 's':
            s = va_arg(ap, const char *);
            if (!s) s = "(null)";
            slen = strlen(s); zero = 0;
            break;
        case 'd': case 'u': case 'x': {
            char conv = fmt[-1];
            unsigned base = conv == 'x' ? 16 : 10;
            unsigned mag;
            char *p = tmp + sizeof tmp;
            if (conv == 'd') {
                int v = va_arg(ap, int);
                /* negate in unsigned space: -INT_MIN overflows int */
                mag = v < 0 ? 0u - (unsigned)v : (unsigned)v;
                if (v < 0) sign = '-';
            } else {
                mag = va_arg(ap, unsigned);
            }
            do {
                *--p = "0123456789abcdef"[mag % base];
                mag /= base;
            } while (mag);
            s = p; slen = (size_t)(tmp + sizeof tmp - p);
            break;
        }
        default:            /* not in the supported subset */
            va_end(ap);
            return -1;
        }

        len = slen + (sign != 0);
        if (left) zero = 0;
        if (!left && !zero && width > len) pad(&o, ' ', width - len);
        if (sign) put(&o, sign);
        if (zero && width > len) pad(&o, '0', width - len);
        while (slen--) put(&o, *s++);
        if (left && width > len) pad(&o, ' ', width - len);
    }
    va_end(ap);

    if (cap > 0)
        buf[o.len < cap ? o.len : cap - 1] = '\0';
    return (int)o.len;
}
