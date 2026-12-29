/* kefka_factory.h: the belt and the crane of the night on which Kefka takes two Espers out of the Magitek Factory. */
#ifndef FF6_KEFKA_FACTORY_H
#define FF6_KEFKA_FACTORY_H

#include "field/field_events.h"

/* Of the event command EventOfKefka, from ORDERS_FACTORY on (tools/convert/kefka_factory.py). */
typedef enum FactoryOrder {
    FACTORY_BELT_STARTS,                /* value: the way, 0 or 1, and above it the tiles that the first is on it */
    FACTORY_BELT_STOPS,
    FACTORY_BELT_WAITS,                 /* value 1: while a script runs, as it does from the start; 0: it goes on */
    FACTORY_CRANE,                      /* the player works it, until it is over */
    FACTORY_CRANE_STANDS                /* it is there and nobody works it yet; value 1: neither is across */
} FactoryOrder;

EventTurn factory_order(FactoryOrder order, u16 value, u32 length);
void factory_belt_turn(void);           /* once a turn, with those who watch */
void factory_place_hook(void);          /* with the frame's own sprites and colours */

#endif
