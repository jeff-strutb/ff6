/* kefka_events.h: the event command of Kefka's chapters. */
#ifndef FF6_KEFKA_EVENTS_H
#define FF6_KEFKA_EVENTS_H

#include "field/field_events.h"

/* What it asks for, by a number of one byte, and a value of two that belongs to it. Each chapter has sixteen numbers
   (tools/convert/kefka_slots.py: Slot.orders). */
typedef enum KefkaChapterOrders {
    ORDERS_FACTORY = 0x00, ORDERS_GATE = 0x10, ORDERS_STATUES = 0x20, ORDERS_WORLD_FALLS = 0x30, ORDERS_JUDGMENT = 0x40,
    ORDERS_FIGARO = 0x50, ORDERS_NARSHE = 0x60
} KefkaChapterOrders;

/* The flasks of the fourth chapter (infusion.c): a flask of a kind in a place, and Kefka's running out or being filled. */
void infusion_flask_set(u8 place, u8 kind);
void infusion_flask_pours(bool into_it);

void JudgmentPartyComes(unsigned which);        /* kefka_judgment_party.c */

EventCommand EventOfKefka;              /* the command, the number, the value */

#endif
