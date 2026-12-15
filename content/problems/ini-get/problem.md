---
title: ini_get
summary: look up a key in an INI file without copying the text
kind: fn
reviews: [robust-parsing, state-machines, bounded-buffers]
rating: 2000
minutes: 25
refs: [ascii, string.h]
---

## SYNOPSIS

```c
#include <stddef.h>

int ini_get(const char *text, const char *section, const char *key,
            char *out, size_t cap);
```

## DESCRIPTION

**ini_get()** finds the value of *key* in *section* of the INI document
*text* (a NUL-terminated string) and copies it to *out*.

*text* is a sequence of lines separated by `\n`. The last line may or may
not end in `\n`. A `\r` immediately before a `\n` (or at the very end) is
part of the line ending, not of the line. Each line is first **trimmed**:
leading and trailing spaces and tabs are removed. Then it is one of:

- **blank** (empty after trimming), or a **comment** (first character `;`
  or `#`): ignored.
- a **section header**: first character `[` and last character `]`. The
  section name is the text between them, trimmed of spaces and tabs.
  `[ net ]` names the section `net`.
- an **assignment**: contains `=`. The key is the text before the
  **first** `=`, and the value is the text after it, each trimmed. A value
  may contain `=`, `;` and `#`; there are no inline comments. If the key is
  empty after trimming, the line is ignored.
- anything else: ignored.

Assignments before the first header belong to the section named `""` (the
empty string). Section names and keys are compared exactly
(case-sensitive). A section may appear more than once; its assignments
accumulate. If *key* is assigned more than once in *section*, the **last**
assignment in the document wins.

*text* must not be modified. *cap* is the size of *out* including the NUL.

## RETURN VALUE

The length of the value, after copying it to *out* NUL-terminated. Returns
-1 if *key* is not set in *section*, or -2 if the value plus its NUL does
not fit in *cap* bytes (nothing past `out[cap - 1]` is written).

## EXAMPLES

```
text:
    ; settings
    name = demo
    [server]
    host = example.org
    port=8080
    [client]
    port = 9
    [server]
    port = 443

ini_get(text, "",       "name", out, 64)  -> 4, "demo"
ini_get(text, "server", "host", out, 64)  -> 11, "example.org"
ini_get(text, "server", "port", out, 64)  -> 3, "443"   (last one wins)
ini_get(text, "client", "host", out, 64)  -> -1
ini_get(text, "server", "host", out, 5)   -> -2
```

## CONSTRAINTS

- No allocation. Lines can be arbitrarily long.
- O(length of *text*) time.
