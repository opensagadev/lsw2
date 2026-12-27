// from saga-pc src/legoapi/doors.cpp

extern char DoorExitName[64];
extern int Door_Start;
extern int Door_NextSock;

void Door_Reset(void) {
    DoorExitName[0] = '\0';
    Door_Start = 0;
    Door_NextSock = -1;
}
