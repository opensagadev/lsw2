// from saga-pc src/legogame/customise.cpp

typedef struct MISSION_MENU_PACKET {
    short player_model[2];
    unsigned char active_player[2];
    unsigned char customise_other_player[2];
    unsigned char selected[2];
} MISSION_MENU_PACKET;
extern struct MISSION_MENU_PACKET MissionMenuPacket;

void Customiser_GetActiveWeirdoIndex(int *index, int *count) {
    if (MissionMenuPacket.active_player[0] != 0) {
        if (MissionMenuPacket.active_player[1] == 0) {
            *index = 0;
            *count = 1;
            return;
        }
    } else if (MissionMenuPacket.active_player[1] != 0) {
        *index = 1;
        *count = 1;
        return;
    }
    *index = 0;
    *count = 2;
}
