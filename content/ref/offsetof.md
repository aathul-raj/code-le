---
title: offsetof(3)
summary: byte offset of a struct member, and recovering a struct from a member pointer
---

## SYNOPSIS

```c
#include <stddef.h>

size_t offsetof(type, member);
```

## DESCRIPTION

**offsetof()** expands to an integer constant of type `size_t`: the offset in
bytes of *member* from the start of a struct (or union) of type *type*. It
accounts for any padding the compiler inserted before the member. The first
member of a struct always has offset 0; later members usually do not.

```c
struct rec { char tag; double x; int id; };

offsetof(struct rec, tag)   /* 0 */
offsetof(struct rec, x)     /* 8 on most targets: 7 bytes of padding first */
offsetof(struct rec, id)    /* 16 */
```

## MEMBER TO CONTAINER

Given a pointer to a member, you can recover a pointer to the enclosing
struct by stepping back by the member's offset. Do the subtraction on a
character pointer so it counts bytes:

```c
struct rec *r = (struct rec *)((char *)idp - offsetof(struct rec, id));
```

The Linux kernel wraps this in a macro called `container_of`:

```c
#define container_of(ptr, type, member) \
    ((type *)((char *)(ptr) - offsetof(type, member)))
```

This is only valid when *ptr* really points at that member inside a live
object of that type. Casting a member pointer straight to the container type,
`(struct rec *)idp`, is wrong unless the member's offset is 0.

The pattern lets generic code (lists, trees, hash tables) handle a small
embedded struct while each user embeds it in their own data. It needs no
allocation and no `void *` payload pointer.

## SEE ALSO

pointers(7), alignment(7)
