/* kefka_events.c: the event command of Kefka's chapters (kefka_events.h). */
#include "battle/kefka_judgment.h"
#include "data/field_events_tables.h"
#include "field/kefka_events.h"
#include "field/kefka_factory.h"
#include "field/kefka_statues.h"
#include "field/kefka_narshe.h"

EventTurn EventOfKefka(const u8 *operand)
{
    enum { LENGTH = 4 };
    u8 order = operand[0];
    u16 value = script_word(operand + 1);

    if (event_place == NO_SCRIPT) {     /* where no event runs: the byte there is this command's number too */
        return EventStay(operand);
    }
    if (order < ORDERS_GATE) {
        return factory_order((FactoryOrder)(order - ORDERS_FACTORY), value, LENGTH);
    }
    if (order >= ORDERS_NARSHE && order <= ORDERS_NARSHE + NARSHE_NEXT_COLUMN) {
        kefka_narshe_order((NarsheOrder)(order - ORDERS_NARSHE), value);
    }
    switch (order) {
    case ORDERS_GATE:
        infusion_flask_set((u8)value, (u8)(value >> 8));
        break;
    case ORDERS_GATE + 1:
        infusion_flask_pours(value != 0);
        break;
    case ORDERS_STATUES:                /* the one order of that chapter; it is asked again until he is done */
        if (!KefkaPushes(value)) {
            return EventStay(operand);
        }
        break;
    case JUDGMENT_PARTY_TAKE:
        judgment_party_take();
        break;
    case JUDGMENT_PARTY_RESTS:
        judgment_party_rests();
        break;
    case JUDGMENT_PARTY_COMES:
        JudgmentPartyComes(value);
        break;
    default:
        break;
    }
    return EventNextCommand(LENGTH);
}
