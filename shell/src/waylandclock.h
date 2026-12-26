#pragma once

class QObject;

// Clients compare the time of an input event with the monotonic clock. Qt counts from the start
// of the compositor instead, so Firefox takes every key and touch for an old one and drops it.
void useMonotonicEventTimes(QObject *compositor);
