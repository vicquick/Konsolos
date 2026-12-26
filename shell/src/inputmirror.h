#pragma once

class QObject;

// A client may ask for its keyboard and its touch device more than once; Firefox does, once from
// GTK and once itself. Qt sends keys and touches to the last of them only, and GTK, which has the
// first, never hears of them. This passes them on to all of them, as the protocol wants.
void mirrorInputEvents(QObject *compositor);
