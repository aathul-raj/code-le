void caesar(char s[], int shift)
{
    /* Reduce the shift to 0..25 once. % can be negative, so add 26 back.
       This never overflows: shift % 26 is within -25..25. */
    int k = shift % 26;
    if (k < 0)
        k += 26;
    for (int i = 0; s[i] != '\0'; i++) {
        char c = s[i];
        if (c >= 'a' && c <= 'z')
            s[i] = (char)('a' + (c - 'a' + k) % 26);
        else if (c >= 'A' && c <= 'Z')
            s[i] = (char)('A' + (c - 'A' + k) % 26);
    }
}

void letter_counts(const char s[], int counts[26])
{
    for (int i = 0; i < 26; i++)
        counts[i] = 0;
    for (int i = 0; s[i] != '\0'; i++) {
        char c = s[i];
        /* Range-check before computing an index: bytes >= 0x80 are negative here. */
        if (c >= 'a' && c <= 'z')
            counts[c - 'a']++;
        else if (c >= 'A' && c <= 'Z')
            counts[c - 'A']++;
    }
}
