#ifndef CXX_VEHICLE_HH
#define CXX_VEHICLE_HH
/*
 * Shared by the four files built as whole C++ objects: glide, soar, runn, finn.
 */
#include "game.hh"
#include "Game/asset_ids.h"

/* Every file from the HUD on has its own copy of this string (the secret ending's
   movie) before its constants. An inline function in a shared header leaves one
   behind even where nothing calls it. The body is a guess; only the string shows. */
static inline const char *SecretEndingMovie() { return "END2"; }

/* One sprite for each of the sixteen directions. */
#define GLIDE_HEADINGS \
    SPR_SUB_TRAVEL_01, SPR_SUB_TRAVEL_02, SPR_SUB_TRAVEL_03, SPR_SUB_TRAVEL_04, \
    SPR_SUB_TRAVEL_05, SPR_SUB_TRAVEL_06, SPR_SUB_TRAVEL_07, SPR_SUB_TRAVEL_08, \
    SPR_SUB_TRAVEL_09, SPR_SUB_TRAVEL_10, SPR_SUB_TRAVEL_11, SPR_SUB_TRAVEL_12, \
    SPR_SUB_TRAVEL_13, SPR_SUB_TRAVEL_14, SPR_SUB_TRAVEL_15, SPR_SUB_TRAVEL_16

#endif
