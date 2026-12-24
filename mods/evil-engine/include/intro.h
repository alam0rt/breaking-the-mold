/* intro.h  --  going straight to the menu when the game starts. */
#ifndef INTRO_H
#define INTRO_H
#ifdef __cplusplus
extern "C" {
#endif

/* Before the game goes on with the running order of the disc. The first time that is
 * the warnings, the films and the pages before the title page: it leaves them out. */
void evil_skip_intro(void *level);
int  evil_intro_unwanted(void);             /* the setting: pc/evil_pc.c */

#ifdef __cplusplus
}
#endif
#endif
