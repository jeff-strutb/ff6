/* kefka_statues.h: Kefka pushes the three Statues out of line (tools/convert/kefka_statues.py). */
#ifndef FF6_FIELD_KEFKA_STATUES_H
#define FF6_FIELD_KEFKA_STATUES_H

#include "field/field_events.h"

/* Whether he is done waiting for the player: a direction was held long enough, or for long nothing was, which sets the
   flag NOT_PUSHED. */
bool KefkaPushes(u16 to_the_left);

#endif
