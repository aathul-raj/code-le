---
title: argv(7)
summary: main's argc and argv, and turning arguments into numbers
---

## SYNOPSIS

```c
int main(int argc, char **argv);
int atoi(const char *s);
long strtol(const char *s, char **end, int base);
```

## DESCRIPTION

A program started as `prog -n 3 file` receives

```
argc == 4
argv[0] = "prog"   argv[1] = "-n"   argv[2] = "3"   argv[3] = "file"
argv[4] == NULL
```

`argv[0]` is the program name (it may be anything, even an empty string).
The arguments proper are `argv[1]` through `argv[argc - 1]`, and
`argv[argc]` is always a null pointer. Each one is an ordinary
NUL-terminated string that the program may read (and even modify). There is
no type information: `"3"` is the two bytes `'3' '\0'`, not the number 3.

Always check `argc` before indexing `argv`; reading `argv[2]` when
`argc == 2` gives NULL, and passing that to `strcmp` or `atoi` crashes.

The return value of `main` is the exit status. `return 0` (or falling off
the end of `main`) means success.

## CONVERTING ARGUMENTS

`atoi(s)` parses optional whitespace, an optional sign and decimal digits,
and stops at the first non-digit. It reports no errors: `atoi("12x")` is
12, `atoi("x")` is 0, and out-of-range values are undefined behaviour.

`strtol(s, &end, 10)` does the same parse but stores in *end* a pointer to
the first unparsed character, so you can check that the whole string was a
number:

```c
char *end;
long v = strtol(argv[1], &end, 10);
if (end == argv[1] || *end != '\0') { /* not a number */ }
```

On overflow it returns `LONG_MAX` or `LONG_MIN` and sets `errno` to
`ERANGE`. Remember that `long` may be only 32 bits; use `strtoll` for 64-bit
values.

## PARSING OPTIONS

Simple fixed-position options can be matched directly:

```c
if (argc == 3 && strcmp(argv[1], "-n") == 0)
    count = atoi(argv[2]);
```

## SEE ALSO

stdint.h(0p)
