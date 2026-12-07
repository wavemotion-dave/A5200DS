/*
 * memory.c - memory emulation
 *
 * Copyright (C) 1995-1998 David Firth
 * Copyright (C) 1998-2006 Atari800 development team (see DOC/CREDITS)
 *
 * This file is part of the Atari800 emulator project which emulates
 * the Atari 400, 800, 800XL, 130XE, and 5200 8-bit computers.
 *
 * Atari800 is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * Atari800 is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with Atari800; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
*/

#include "config.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "atari.h"
#include "antic.h"
#include "cpu.h"
#include "cartridge.h"
#include "gtia.h"
#include "memory.h"
#include "pia.h"
#include "pokeysnd.h"

wrfunc writemap[256]    __attribute__((section(".dtcm")));  // The write map in 256 banks of 256 bytes. Enough granularity. 
rdfunc readmap[256]     __attribute__((section(".dtcm")));  // The read map in 256 banks of 256 bytes. Enough granularity.
UBYTE  memory[65536]    __attribute__ ((aligned (16)));     // This is the full 64K of Atari5200 memory map. For normal cart games, this is all there is!
UBYTE *mem_map[16]      __attribute__((section(".dtcm")));  // This is the magic that allows us to index into banks of memory quickly. 16 banks of 4K cover the entire 5200 memory map.

void ROM_PutByte(UWORD addr, UBYTE value)
{
    // ROM normally doesn't respond to a write...
    (void)addr;
    (void)value;
}

void RAM_PutByte(UWORD addr, UBYTE value)
{
    // RAM is always writable and directly so (no banking)
    memory[addr] = value;
}

UBYTE PIA_GetByte(UWORD addr)
{
    return (addr>>8) & 0xff; // Floating bus. Not accurate but good enough for games like Star Raiders who read from a non-existent PIA on the 5200
}

void PIA_PutByte(UWORD addr, UBYTE value) // PIA doesn't exist on the 5200... but that doesn't stop Star Raiders from writing it
{
    (void)addr;
    (void)value;
}

uint8_t MEM_GetByteBanked(UWORD addr) // For when we are banked
{
    return mem_map[addr >> 12][addr];
}

uint8_t MEM_GetByte(UWORD addr) // For when we are not banked
{
    return memory[addr];
}

void MEMORY_InitialiseMap(void)
{
    // Set the memory map back to pointing to main memory
    for (int i=0; i<16; i++)
    {
        mem_map[i] = memory + (0x1000 * i) - (0x1000 * i);  // Yes, pointless except to get across the point that we are offsetting the memory map to avoid having to mask the addr in memory.h
    }
}

void MEMORY_SetupMemoryMap(void)
{
    unsigned int i;
    
    // Setup the memory read/write maps... in general RAM is writable, ROM is not. Everything is readable.
    for (i=0x0000; i <= 0x3fff; i++) writemap[i>>8] = RAM_PutByte;
    for (i=0x4000; i <= 0xffff; i++) writemap[i>>8] = ROM_PutByte;
    for (i=0x0000; i <= 0xffff; i++) readmap[i>>8]  = (bCartIsBanked ? MEM_GetByteBanked : MEM_GetByte);
    
    for (i=0xc000; i <= 0xcfff; i++) readmap[i>>8]  = GTIA_GetByte;
    for (i=0xc000; i <= 0xcfff; i++) writemap[i>>8] = GTIA_PutByte;

    for (i=0xd300; i <= 0xd3ff; i++) readmap[i>>8]  = PIA_GetByte;
    for (i=0xd300; i <= 0xd3ff; i++) writemap[i>>8] = PIA_PutByte;

    for (i=0xd400; i <= 0xd4ff; i++) readmap[i>>8]  = ANTIC_GetByte;
    for (i=0xd400; i <= 0xd4ff; i++) writemap[i>>8] = ANTIC_PutByte;
    
    for (i=0xe800; i <= 0xefff; i++) readmap[i>>8]  = POKEY_GetByte;       
    for (i=0xe800; i <= 0xefff; i++) writemap[i>>8] = POKEY_PutByte;
}

void MEMORY_InitialiseMachine(void) 
{
    MEMORY_InitialiseMap();
    
    dFillMem(0x0000, 0x00, 0x4000);
    dFillMem(0x4000, 0xff, 0x8000);
    dFillMem(0xC000, 0x00, 0x4000);
    memcpy(memory + 0xf800, atari_os, 0x800);
    
    MEMORY_SetupMemoryMap();
    
    Coldstart();
}
