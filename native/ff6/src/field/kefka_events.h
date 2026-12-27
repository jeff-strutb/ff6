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

EventCommand EventOfKefka;              /* the command, the number, the value */

#endif
