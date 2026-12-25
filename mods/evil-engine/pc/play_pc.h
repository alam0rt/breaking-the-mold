/* play_pc.h  --  between evil_pc.c and play_pc.c. */
#ifndef PLAY_PC_H
#define PLAY_PC_H
#include "port_saves.h"
extern int g_evilClassic;                               /* the setting */
void play_know(const PortSetting *s);
int  play_kept(const PortSetting *s, int *value);
unsigned char play_mode(void);
void play_begin(const SavedGame *g);                    /* 0 = a new game */
#endif
