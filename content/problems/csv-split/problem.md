---
title: csv_split
summary: split one RFC 4180 CSV record into fields, in place
kind: fn
introduces: [state-machines]
reviews: [strings, pointer-arith, bounded-buffers]
rating: 2000
minutes: 25
refs: [ascii, string.h]
reading:
  - { title: "RFC 4180: Common Format and MIME Type for CSV Files", url: "https://www.rfc-editor.org/rfc/rfc4180" }
takeaway: "When the meaning of a character depends on what came before, name the states explicitly and write the transitions out; in-place transforms that only shrink can use a write pointer that trails the read pointer."
---

## SYNOPSIS

```c
int csv_split(char *line, char **fields, int max_fields);
```

## DESCRIPTION

**csv_split()** splits the NUL-terminated record *line* into its fields
**in place**, following RFC 4180. On success, `fields[0]` ..
`fields[count - 1]` point into *line*, and each is a NUL-terminated string
holding the field's **value**, with quoting removed.

The grammar:

- Fields are separated by commas. A record with *k* commas has exactly
  *k* + 1 fields. So `""` (the empty line) is one empty field, `a,` is
  `a` and an empty field, and `,` is two empty fields.
- An **unquoted** field is any run of characters other than `,` and `"`.
  Spaces are part of the value; nothing is trimmed.
- A **quoted** field starts with `"` as its first character and ends at the
  matching closing `"`. Inside it, `,` and newlines are ordinary
  characters, and a doubled quote `""` stands for one `"`. The value is
  what is between the quotes, with each `""` collapsed to `"`.

The record is **malformed** if:

- a quoted field has no closing quote (`"abc`);
- a closing quote is followed by anything other than `,` or the end of the
  line (`"a"b`, `"a" ,x`);
- an unquoted field contains a `"` (`ab"c`, `a ""`).

The line contains no record terminator; any `\r` or `\n` in it is data
(and only legal inside quotes or as an unquoted character).

## RETURN VALUE

The number of fields, or -1 if the record is malformed, or -2 if it has
more than *max_fields* fields. On error, the contents of *line* and
*fields* are unspecified, but never write more than *max_fields* entries
to *fields*.

## EXAMPLES

```
a,b,c                -> 3: [a] [b] [c]
a,"b,c",d            -> 3: [a] [b,c] [d]
"say ""hi""",x       -> 2: [say "hi"] [x]
a,,                  -> 3: [a] [] []
(empty line)         -> 1: []
""                   -> 1: []
"abc                 -> -1
a"b                  -> -1
```

## CONSTRAINTS

- No allocation; the values must be written into *line* itself. Unquoting
  only ever makes a field shorter, so this always fits.
- `max_fields >= 1`.
