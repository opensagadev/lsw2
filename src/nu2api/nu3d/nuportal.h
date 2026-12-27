#ifndef NUPORTAL_H
#define NUPORTAL_H

#include "nu2api/nu3d/nugscn.h"

extern int portals_enabled;
extern NUVEC4 cam_plane;

void NuPortalInit(void);
int NuPortalEnabled(int on);
i16 NuPortalNumRooms(NUGSCN *gsc);
i16 NuPortalWhichRoom(NUGSCN *gsc, NUVEC *campos);
int clipTestSphere(NUVEC4 *sphere, NUFRUSTRUM *frust);
void NuPortalRoomClipTestAll(NUGSCN *gsc, char *RoomList);
int NuPortalClipTest(NUGSCN *gsc, NUVEC *centre, float radius, i16 roomid);
int NuPortalVisibility(NUGSCN *gsc);
int NuPortalClipTestBox(NUVEC *centre, NUVEC *size, NUFRUSTRUM *frust);
int NuPortalRoomVisible(NUGSCN *gsc, i16 roomid);
void NuPortalEnableDebugDraw(int on);
void NuPortalSetOverride(NUVEC *campos);
void NuPortalMaxDepth(NUGSCN *gsc, int depth);
int clipTestBox(NUVEC4 *min, NUVEC4 *max, NUVEC4 *frust, int nplanes);

extern unsigned char PortalVisiFlags[625];

void clipRoomAgainstFrustrum_nodisplaylist(NUGSCN *gsc, NUROOM *room, NUFRUSTRUM *frust);
void Initialise_PS(NUGSCN *gsc);
void FlagRoomInstancesAsVisible(NUROOM *room, NUGSCN *gsc);
void SetAllInstancesVisible(NUGSCN *gsc);
void SetAllInstancesHidden(NUGSCN *gsc);
void clipRoomAgainstFrustrum(NUGSCN *gsc, NUROOM *room, NUFRUSTRUM *frust);

void NuRndrSphere(NUVEC *pos, float radius, unsigned int col, float yscale);

#endif
