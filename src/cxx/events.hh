/*
 * The events entities send each other: Send(event, arg, from).
 *
 * The names are ours, taken from what the senders and handlers do. The older
 * EVT_ names in Game/entity_events.h have the same values.
 */
#ifndef EVENTS_HH
#define EVENTS_HH

/* From an entity's own animation, and to the game. */
#define EV_ANIM_CUE       1       /* a marked frame; arg = the mark, often a sound id */
#define EV_ANIM_END       2
#define EV_REMOVE         3       /* to the game: take the sender out; arg = its shape, 0 = an Entity, 1 = no shape */

#define EV_HURT           0x1000  /* touched something harmful; arg = how, 2 = harmless */
#define EV_STOMPED        0x1001  /* the player landed on it */
#define EV_SHOT           0x1002  /* hit by one of the player's shots or an Enema */
#define EV_RIDER_ON       0x1004  /* to a platform; arg = the rider's falling speed */
#define EV_RIDER_OFF      0x1005
#define EV_CARRIER_GONE   0x1006  /* to the rider: what carried it is gone */
#define EV_PUSHED         0x1007  /* knocked aside, not hurt */
#define EV_CLAIM          0x1008  /* a homing shot picks its target; false = already taken */
#define EV_GONE           0x1009  /* the sender is being deleted */
#define EV_CHECKPOINT     0x100A
#define EV_FIND_PLATFORM  0x100B  /* a platform answers with itself */
#define EV_SHRINK         0x100C
#define EV_UNSHRINK       0x100D
#define EV_APPEAR         0x100F  /* the player appears at the sender */
#define EV_DISAPPEAR      0x1010  /* the player leaves the level */
#define EV_LIGHT          0x1011  /* the Mage's bolt lights up the platform */
#define EV_COUNTER        0x1013  /* to the HUD: show this counter */
#define EV_SWITCH_ON      0x1014  /* arg = the switch's channel */
#define EV_SWITCH_OFF     0x1015
#define EV_TAKE           0x1016  /* use it up; a pickup answers with itself */
#define EV_CAN_LEAVE      0x1017  /* to the player: may a teleporter take you? */
#define EV_ENEMA          0x1018  /* a Universe Enema went off */

#endif
