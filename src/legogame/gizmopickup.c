// from saga-pc src/legogame/gizmopickup.cpp

extern unsigned char CoinTab[4];

int IsACoinType(int type) {
    int i;
    for (i = 0; i < 4; ++i) {
        if (CoinTab[i] == type) {
            return 1;
        }
    }
    return 0;
}
