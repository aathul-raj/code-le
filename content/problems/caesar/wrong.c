/* % keeps the sign of the left operand, so a negative shift produces positions
   below 0, and the result is not a letter. */
void caesar(char s[], int shift)
{
    for (int i = 0; s[i] != '\0'; i++) {
        char c = s[i];
        if (c >= 'a' && c <= 'z')
            s[i] = (char)('a' + (c - 'a' + shift) % 26);
        else if (c >= 'A' && c <= 'Z')
            s[i] = (char)('A' + (c - 'A' + shift) % 26);
    }
}

void letter_counts(const char s[], int counts[26])
{
    for (int i = 0; i < 26; i++)
        counts[i] = 0;
    for (int i = 0; s[i] != '\0'; i++) {
        char c = s[i];
        if (c >= 'a' && c <= 'z')
            counts[c - 'a']++;
        else if (c >= 'A' && c <= 'Z')
            counts[c - 'A']++;
    }
}
