/* game_files.h  --  which copy of the game is played, see game_files.c */
#ifndef PORT_GAME_FILES_H
#define PORT_GAME_FILES_H

typedef enum GameCheck {
    GAME_GOOD,
    GAME_MISSING,           /* no such file, or it cannot be read             */
    GAME_OTHER,             /* not an image, or of another disc               */
    GAME_CUT_SHORT,         /* the end is missing: not all of it was copied   */
    GAME_JAPANESE,          /* its levels are arranged in another way         */
    GAME_PACKED,            /* .zip, .7z, .rar, .chd, .pbp ...                */
} GameCheck;

/* Takes the file or folder if the game can be played from it: an image of the disc
 * (.bin, .cue, .img, .iso), GAME.BLB, or a folder with one of these. */
GameCheck game_files_use(const char *path);

/* Finds the game: what the player named when starting the port, the environment, the one
 * used last, the usual folders. If there is none, asks for it in the window.
 * 0 = the player closed the window, or a test has nobody to ask. */
int game_files_ready(const char *named);

/* Where players can put it: with a trailing separator, or "". */
const char *game_files_folder(void);

/* start: the first two sectors (4096 bytes) of a GAME.BLB. */
GameCheck game_files_check_header(const unsigned char *start);

/* plain_font.c: 8 rows of 8 dots, the leftmost is the highest bit. Never 0. */
const unsigned char *port_plain_letter(int c);

#endif
