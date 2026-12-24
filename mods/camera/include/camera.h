/* camera.h  --  a calmer camera (camera = 1, or PORT_CAMERA=1 in tests) */
#ifndef MOD_CAMERA_H
#define MOD_CAMERA_H
#ifdef __cplusplus
extern "C" {
#endif

int camera_wanted(void);        /* the setting */
int camera_move(void *world);   /* instead of World::MoveCamera; 0 = the original is to do it */

#ifdef __cplusplus
}
#endif
#endif
