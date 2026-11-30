/* Plausible bug: formats "-42" into a scratch buffer first, then pads the
   whole thing, so %05d of -42 gives "00-42". */
#include <stdarg.h>
#include <stddef.h>
#include <string.h>

struct out { char *buf; size_t cap, len; };
static void put(struct out *o, char c) { if (o->len + 1 < o->cap) o->buf[o->len] = c; o->len++; }

int mini_snprintf(char *buf, size_t cap, const char *fmt, ...)
{
    struct out o = { buf, cap, 0 };
    va_list ap;
    va_start(ap, fmt);
    while (*fmt) {
        int left = 0, zero = 0;
        size_t width = 0, slen, i;
        char tmp[20];
        const char *s = tmp;
        if (*fmt != '%') { put(&o, *fmt++); continue; }
        fmt++;
        for (;; fmt++) {
            if (*fmt == '-') left = 1; else if (*fmt == '0') zero = 1; else break;
        }
        while (*fmt >= '0' && *fmt <= '9') width = width * 10 + (size_t)(*fmt++ - '0');
        switch (*fmt++) {
        case '%': put(&o, '%'); continue;
        case 'c': tmp[0] = (char)va_arg(ap, int); slen = 1; zero = 0; break;
        case 's': s = va_arg(ap, const char *); if (!s) s = "(null)"; slen = strlen(s); zero = 0; break;
        default: {
            char conv = fmt[-1];
            unsigned base = conv == 'x' ? 16 : 10, mag;
            char *p = tmp + sizeof tmp;
            int neg = 0;
            if (conv == 'd') { int v = va_arg(ap, int); neg = v < 0; mag = neg ? 0u - (unsigned)v : (unsigned)v; }
            else mag = va_arg(ap, unsigned);
            do { *--p = "0123456789abcdef"[mag % base]; mag /= base; } while (mag);
            if (neg) *--p = '-';
            s = p; slen = (size_t)(tmp + sizeof tmp - p);
        }
        }
        if (left) zero = 0;
        if (!left) for (i = slen; i < width; i++) put(&o, zero ? '0' : ' ');
        for (i = 0; i < slen; i++) put(&o, s[i]);
        if (left) for (i = slen; i < width; i++) put(&o, ' ');
    }
    va_end(ap);
    if (cap > 0) buf[o.len < cap ? o.len : cap - 1] = '\0';
    return (int)o.len;
}
