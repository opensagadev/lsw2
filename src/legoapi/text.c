// from saga-pc src/legoapi/text.cpp

void Text_InsertCommasIntoNumber(char *number, char *text, int length);

void Text_MakeScore(unsigned int score, char *text) {
    char digits[64];
    char *end = &digits[63];
    char *first = end - 1;
    *end = '\0';
    *first = (char)('0' + score % 10);
    score /= 10;
    while (score != 0) {
        *--first = (char)('0' + score % 10);
        score /= 10;
    }

    Text_InsertCommasIntoNumber(first, text, end - first);
}
