/* kefka_events.c: the event command of Kefka's chapters (kefka_events.h). */
#include "data/field_events_tables.h"
#include "field/kefka_events.h"

EventTurn EventOfKefka(const u8 *operand)
{
    enum { LENGTH = 4 };
    u8 order = operand[0];
    u16 value = script_word(operand + 1);

    if (event_place == NO_SCRIPT) {     /* where no event runs: the byte there is this command's number too */
        return EventStay(operand);
    }
    switch (order) {
    default:
        (void)value;
        break;
    }
    return EventNextCommand(LENGTH);
}
