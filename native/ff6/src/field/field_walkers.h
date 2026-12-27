/* field_walkers.h: people of a map who go on rounds between two of its columns, by order of an event script. */
#ifndef FF6_FIELD_WALKERS_H
#define FF6_FIELD_WALKERS_H

#include "field/field_events.h"
#include "field/field_objects.h"

void ObjectWalkRounds(Object *object);  /* his turn (object_moves.c) */

EventCommand EventObjectRounds;

#endif
