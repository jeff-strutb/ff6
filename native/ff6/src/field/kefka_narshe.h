/* kefka_narshe.h: the snowfield of Narshe, seen from below (tools/convert/kefka_narshe.py): the heroes who hold the three
   ways up it and come down to Kefka's columns. */
#ifndef FF6_FIELD_KEFKA_NARSHE_H
#define FF6_FIELD_KEFKA_NARSHE_H

#include "field/field_objects.h"

/* What the chapter's scripts ask for, behind ORDERS_NARSHE (kefka_events.h), each with its value. */
typedef enum NarsheOrder {
    NARSHE_HOLD_THE_WAYS,               /* the three pairs do so from now on; the value is the first one's number */
    NARSHE_FALL_BACK,                   /* this pair, 0 to 2, goes back up and rests */
    NARSHE_STAND_STILL,                 /* all three */
    NARSHE_WHO_WAS_MET,                 /* of three event flags from this one on, that of the column that was met is set */
    NARSHE_NEXT_COLUMN                  /* the player leads the one he led before, or if that is no more, another */
} NarsheOrder;

void kefka_narshe_order(NarsheOrder order, u16 value);
void ObjectHoldWay(Object *object);     /* the turn of one of the pairs (object_moves.c) */

#endif
