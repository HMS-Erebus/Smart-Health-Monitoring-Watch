#ifndef __KEY_H
#define __KEY_H

#include "main.h"

typedef enum {
    KEY_NONE = 0,
    KEY_UP,
    KEY_DOWN,
    KEY_ENTER
} KeyState;

void KEY_Init(void);
KeyState KEY_Scan(void);

#endif