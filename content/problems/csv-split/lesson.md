### When the same character means different things

In `a,"b,c",d`, the second comma separates fields but the third one doesn't.
What a character means depends on **what came before it**. Code that handles
this with growing piles of boolean flags (`in_quotes`, `just_closed`,
`saw_escape`...) gets hard to follow fast, because nobody can list which
combinations of flags are possible.

### State machines

A **finite state machine** makes the history explicit: the parser is always
in exactly one named **state**, and each input character causes a
**transition**: an action (emit something, end a field) and a next state.
You can draw it, test every arrow, and convince yourself nothing is
missing. In C it's a loop around a `switch`, or a few loops that each handle
one state, where moving to another loop *is* the transition.

Worked example, a related task: decode backslash escapes in place, turning
`a\tb\\c` into `a`, tab, `b\c`.

```
           other char: copy it
        +--------+
        v        |
     NORMAL -----+          '\\' -> go to ESCAPE (emit nothing)
        |  ^
   '\\' |  | 't' -> emit tab; 'n' -> emit newline; other -> emit it
        v  |
       ESCAPE
```

```c
/* Returns 0, or -1 if s ends in the middle of an escape. */
int unescape(char *s)
{
    enum { NORMAL, ESCAPE } st = NORMAL;
    char *r = s, *w = s;                 /* read and write pointers */
    for (; *r; r++) {
        switch (st) {
        case NORMAL:
            if (*r == '\\') st = ESCAPE;
            else *w++ = *r;
            break;
        case ESCAPE:
            *w++ = *r == 't' ? '\t' : *r == 'n' ? '\n' : *r;
            st = NORMAL;
            break;
        }
    }
    *w = '\0';
    return st == NORMAL ? 0 : -1;        /* the final state matters too */
}
```

Two techniques are visible there:

- **The end of input is an event too.** Ending in ESCAPE is an error.
  Decide, for every state, what end-of-input means.
- **In-place compaction.** Decoding only ever removes characters, so the
  write pointer `w` never gets ahead of the read pointer `r`. Writing at `w`
  can never overwrite a character that hasn't been read yet.

### CSV, precisely

CSV has no single standard, but RFC 4180 is the common baseline:

1. A record is fields separated by `,`. Spaces are data, so `a, b` has the
   fields `a` and ` b`.
2. A field may be enclosed in double quotes. Unquoted, it may not contain `"`.
3. Inside quotes, `,` is ordinary data, and a literal `"` is written as `""`.

```
value        encoded
hello        hello   or   "hello"
a,b          "a,b"
say "hi"     "say ""hi"""
(empty)      (nothing)    or   ""
```

So the states are: **start of field** (quoted or not?), **unquoted field**,
**quoted field**, and **just after a quote inside a quoted field**, which is
either the first half of `""` or the closing quote: peek at the next
character to tell. After a closing quote, only a comma or the end of input
is legal. Every comma **starts** a new field, so a record with *k* commas
always has *k* + 1 fields, even if the last one is empty.
