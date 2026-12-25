/* sha256.h  --  FIPS 180-4, for the checksums of imported games */
#ifndef PORT_SHA256_H
#define PORT_SHA256_H

typedef struct Sha256 {
    unsigned state[8];
    unsigned long long bytes;
    unsigned char block[64];
} Sha256;

void sha256_begin(Sha256 *s);
void sha256_add(Sha256 *s, const void *data, unsigned bytes);
void sha256_end(Sha256 *s, char hex[65]);

#endif
