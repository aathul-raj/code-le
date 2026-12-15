### A string is an array with an end marker

C has no string type. A string is an **array of `char` whose end is marked by
a byte with value 0**, called the NUL terminator and written `'\0'`. The
string literal `"cat"` is four bytes:

```
index   0     1     2     3
      +-----+-----+-----+-----+
      | 'c' | 'a' | 't' | \0  |
      +-----+-----+-----+-----+
```

Its *length* is 3, because the NUL isn't counted, but it needs **4 bytes** of
storage. Forgetting that extra byte is the most common string bug in C.

```c
char name[] = "cat";    /* the compiler sizes the array: 4 chars */
char buf[16];           /* room for a string of up to 15 characters */
```

A `char` is a small integer. Each character is stored as its code in the
**ASCII** table: `'a'` is 97, `'b'` is 98, `'A'` is 65, `'0'` is 48 and so on.
The letters and the digits each sit in one unbroken run.

### Walking a string

A function that receives a string gets no length, just like any array.
Instead of a length it has the terminator, so every loop over a string has
the same shape: keep going until you reach the 0 byte.

```c
for (size_t i = 0; s[i] != '\0'; i++)
    /* s[i] is a real character here */;
```

`s[i] != '\0'` can also be written `s[i]`, because 0 is false and every other
character is true.

### Worked example: counting and changing

Count the spaces in a string, and turn every lowercase letter of another one
into uppercase:

```c
size_t count_spaces(const char s[])
{
    size_t n = 0;
    for (size_t i = 0; s[i] != '\0'; i++)
        if (s[i] == ' ')
            n++;
    return n;
}

void upcase(char s[])            /* no const: this one writes */
{
    for (size_t i = 0; s[i] != '\0'; i++)
        if (s[i] >= 'a' && s[i] <= 'z')
            s[i] = s[i] - 'a' + 'A';   /* letters are consecutive codes */
}
```

Neither function knows the length in advance, and neither needs to.

### Strings in memory are just bytes

To copy a string you copy its bytes, **the terminator too**, because without
it the destination doesn't end where you think it does. Whoever reads it next
walks right past your data into whatever bytes come after.

Two strings are compared byte by byte, and the first difference decides. On
most machines, including this one, a plain `char` is **signed**: the bytes
128 to 255 (accented letters, emoji, any non-ASCII text) show up as negative
numbers. The standard defines string comparison on **unsigned char** values,
so that 'é' (bytes 195 169 in UTF-8) sorts after 'z' (122) rather than before
it. Convert before you compare: `(unsigned char)a[i]`.

### A string literal is read-only

`char *p = "text";` points at bytes the program must never modify. Modifying
them is undefined behaviour, and often a crash. `char buf[] = "text";` makes
a modifiable copy in an array that belongs to you.
