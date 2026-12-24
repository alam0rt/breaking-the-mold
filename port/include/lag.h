/* =============================================================================
 * lag.h  --  PORT_LOG_LAG=1: how long from a button to the picture
 * =============================================================================
 * Follows one press at a time through the port, and logs every 10 presses, in ms:
 *   step   until the step of the game that uses it
 *   first  until the first picture made after that step is handed over
 *   whole  until a picture shows that step in full (smooth-motion shows it bit by bit)
 * PORT_LOG_LAG=2 also waits for the graphics card after each picture, so that none
 * queue up: if that makes `first` longer than the time between two pictures, they do.
 * On a real window `step` is too short: SDL gives an event the time it was read, not the
 * time it came. So add 0 to 20 ms, the wait for the next step, to all three.
 * Not in it: the keyboard or pad itself, the window system and the monitor.
 * ========================================================================== */
#ifndef PORT_LAG_H
#define PORT_LAG_H

void lag_pressed(unsigned when);    /* a button went down; SDL's time of the event */
void lag_step(void);                /* the pad was read for a step                 */
int  lag_waits(void);               /* 1 = wait for the graphics card after a picture */
void lag_whole(void);               /* the picture drawn next shows the last step in full */
void lag_shown(float part);         /* a picture was handed over: how much of the last step it shows */

#endif
