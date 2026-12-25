/* library_store.h  --  how an imported game lies on the player's disk
 *
 *   library/<SHA-256 of the image>.txt     the receipt: where the files came from
 *   library/objects/<SHA-256 of the file>  each file once, however many discs have it
 */
#ifndef LIBRARY_STORE_H
#define LIBRARY_STORE_H

#include <stdio.h>

#include "disc.h"
#include "library.h"

enum { STORE_PATH = 1200, SECTOR = 2048, STREAM = 2328, MAX_ASSETS = 64 };
typedef struct Asset {
    char name[32], hash[65];
    unsigned sector, count, stride;     /* sector: on its disc */
} Asset;
typedef struct Receipt {
    LibraryRelease info;
    unsigned count, blb;                /* blb: which of them is GAME.BLB */
    Asset assets[MAX_ASSETS];
} Receipt;

const char *store_dir(void);
void store_path(char *out, const char *hash, int receipt);
int store_load(const char *hash, Receipt *r);
int store_has(const Asset *a);          /* there, and as long as it should be */
int store_verify(const Receipt *r);     /* reads all of it */
GameCheck store_import(const char *path, const char *cue, Receipt *r);

#endif
