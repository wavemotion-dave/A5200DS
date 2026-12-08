// =====================================================================================
// Copyright (c) 2021-2026 Dave Bernazzani (wavemotion-dave)
//
// Copying and distribution of this emulator, its source code and associated 
// readme files, with or without modification, are permitted in any medium without 
// royalty provided this copyright notice is used and both alekmaul and wavemotion-dave 
// are thanked profusely.
//
// The a5200ds emulator is offered as-is, without any warranty.
//
// Please see the README.md file as it contains much useful info.
// =====================================================================================
#ifndef __HIGHSCORE_H
#define __HIGHSCORE_H

#include <nds.h>

#include "cartridge.h"

extern void highscore_init(void);
extern void highscore_save(void);
extern void highscore_display(void);

#endif
