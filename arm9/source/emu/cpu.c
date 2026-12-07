/*
 * cpu.c - 6502 CPU emulation
 *
 * Copyright (C) 1995-1998 David Firth
 * Copyright (C) 1998-2005 Atari800 development team (see DOC/CREDITS)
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

/*
    Configuration symbols
    =====================

    Define CPU65C02 if you don't want 6502 JMP() bug emulation.
    Define NO_V_FLAG_VARIABLE to don't use local (static) variable V for the V flag.

    Limitations & Known bugs
    ========================

    There is no emulation of the bug in the BRK instruction executed simultaneously
    with another interrupt.

    The 6502 emulation ignores memory attributes for instruction fetch.
    This is because the instruction must come from either RAM or ROM.
    A program that executes instructions from within hardware addresses will fail
    since there is never any usable code there.

    The 6502 emulation also ignores memory attributes for accesses to page 0 and page 1.
 */
#include "nds.h"
#include "config.h"
#include <stdio.h>
#include <stdlib.h>

#include "cpu.h"
#include "antic.h"
#include "atari.h"
#include "memory.h"

/* Windows headers define it */
#undef ABSOLUTE

//#define NO_V_FLAG_VARIABLE      // Very slight speedup... we will check the processor status directly in the rare case of needing this...

#define CPU65C02                // Do not emulate the original 6502 bug on JMP

/* 6502 stack handling */
#define PL                  zGetByte(0x0100 + ++S)
#define PH(x)               dPutByte(0x0100 + S--, x)
#define PHW(x)              PH((x) >> 8); PH((x) & 0xff)

/* 6502 code fetching */
#define GET_PC()            PC
#define SET_PC(newpc)       (PC = (newpc))
#define PHPC                PHW(PC)
#define GET_CODE_BYTE()     dGetByte(PC++)
#define PEEK_CODE_BYTE()    dGetByte(PC)
#define PEEK_CODE_WORD()    dGetWord(PC)

/* Don't emulate the first write */
#define RMW_GetByte(x, addr) x = GetByte(addr);

/* 6502 registers. */
ULONG regPC __attribute__((section(".dtcm")));   // UNLONG here buys us a little speed as compiler doesn't have to mask it
UBYTE regA  __attribute__((section(".dtcm")));
UBYTE regX  __attribute__((section(".dtcm")));
UBYTE regY  __attribute__((section(".dtcm")));
UBYTE regP  __attribute__((section(".dtcm")));   // Processor Status Byte (Partial)
UBYTE regS  __attribute__((section(".dtcm")));
UBYTE IRQ   __attribute__((section(".dtcm")));

/* Transfer 6502 registers between global variables and local variables inside GO() - provides tiny speedup */
#define UPDATE_GLOBAL_REGS  regS = S; regPC = PC; regA = A; regX = X; regY = Y
#define UPDATE_LOCAL_REGS   S = regS; PC = regPC; A = regA; X = regX; Y = regY

/* 6502 flags local to this module */
static UBYTE N __attribute__((section(".dtcm")));                   /* bit7 set => N flag set */
#ifndef NO_V_FLAG_VARIABLE
static UBYTE V __attribute__((section(".dtcm")));                   /* non-zero => V flag set */
#endif
static UBYTE Z __attribute__((section(".dtcm")));                   /* zero     => Z flag set */
static UBYTE C __attribute__((section(".dtcm")));                   /* must be 0 or 1 */
/* B, D, I are always in regP */

inline void CPU_GetStatus(void)
{
#ifndef NO_V_FLAG_VARIABLE
    regP = (N & 0x80) + (V ? 0x40 : 0) + (regP & 0x3c) + ((Z == 0) ? 0x02 : 0) + C;
#else
    regP = (N & 0x80) + (regP & 0x7c) + ((Z == 0) ? 0x02 : 0) + C;
#endif
}

inline void CPU_PutStatus(void)
{
    N = regP;
#ifndef NO_V_FLAG_VARIABLE
    V = (regP & 0x40);
#endif
    Z = (regP & 0x02) ^ 0x02;
    C = (regP & 0x01);
}

/* Addressing modes */
inline UWORD zGetWord(UWORD x)
{
    UWORD data = zGetByte(x);
    data |= zGetByte(x+1) << 8;
    return data;
}

#define OP_BYTE     PEEK_CODE_BYTE()
#define OP_WORD     PEEK_CODE_WORD()
#define IMMEDIATE   GET_CODE_BYTE()
#define ABSOLUTE    addr = PEEK_CODE_WORD(); PC += 2
#define ZPAGE       addr = GET_CODE_BYTE()
#define ABSOLUTE_X  addr = PEEK_CODE_WORD() + X; PC += 2
#define ABSOLUTE_Y  addr = PEEK_CODE_WORD() + Y; PC += 2
#define INDIRECT_X  addr = (UBYTE) (GET_CODE_BYTE() + X); addr = zGetWord(addr)
#define INDIRECT_Y  addr = GET_CODE_BYTE(); addr = zGetWord(addr) + Y
#define ZPAGE_X     addr = (UBYTE) (GET_CODE_BYTE() + X)
#define ZPAGE_Y     addr = (UBYTE) (GET_CODE_BYTE() + Y)

/* Instructions */
#define AND(t_data) Z = N = A &= t_data
#define CMP(t_data) data = t_data; Z = N = A - data; C = (A >= data)
#define CPX(t_data) data = t_data; Z = N = X - data; C = (X >= data)
#define CPY(t_data) data = t_data; Z = N = Y - data; C = (Y >= data)
#define EOR(t_data) Z = N = A ^= t_data
#define LDA(t_data) Z = N = A = t_data
#define LDX(t_data) Z = N = X = t_data
#define LDY(t_data) Z = N = Y = t_data
#define ORA(t_data) Z = N = A |= t_data
#ifndef NO_V_FLAG_VARIABLE
#define PHP(x)      data = (N & 0x80) + (V ? 0x40 : 0) + (regP & (x)) + ((Z == 0) ? 0x02 : 0) + C; PH(data)
#define PHPB0       PHP(0x2c)  /* push flags with B flag clear (NMI, IRQ) */
#define PHPB1       PHP(0x3c)  /* push flags with B flag set (PHP, BRK) */
#define PLP         data = PL; N = data; V = (data & 0x40); Z = (data & 0x02) ^ 0x02; C = (data & 0x01); regP = (data & 0x0c) + 0x30
#else /* NO_V_FLAG_VARIABLE */
#define PHP(x)      data = (N & 0x80) + (regP & (x)) + ((Z == 0) ? 0x02 : 0) + C; PH(data)
#define PHPB0       PHP(0x6c)  /* push flags with B flag clear (NMI, IRQ) */
#define PHPB1       PHP(0x7c)  /* push flags with B flag set (PHP, BRK) */
#define PLP         data = PL; N = data; Z = (data & 0x02) ^ 0x02; C = (data & 0x01); regP = (data & 0x4c) + 0x30
#endif /* NO_V_FLAG_VARIABLE */

/* 1 or 2 extra cycles for conditional jumps -- We factored in the assumption that the branch would be taken (80+% of the time it is) so an extra cycle was already counted - we compensate with xpos-- below */
#define BRANCH(cond) \
    if (cond) { \
        int addr = (int) (SBYTE) IMMEDIATE; \
        addr += GET_PC(); \
        if ((addr ^ GET_PC()) & 0xff00) xpos++; \
        SET_PC(addr); \
        DONE \
    } \
    xpos--; \
    PC++; \
    DONE

#define BRANCH_FAST(cond) \
    if (cond) { \
        int addr = (int) (SBYTE) IMMEDIATE; \
        addr += GET_PC(); \
        if ((addr ^ GET_PC()) & 0xff00) xpos++; \
        SET_PC(addr); \
        DONE \
    } \
    xpos--; \
    PC++; \
    DONE_FAST


/* 1 extra cycle for X (or Y) index overflow */
#define NCYCLES_X   if ((UBYTE) addr < X) xpos++
#define NCYCLES_Y   if ((UBYTE) addr < Y) xpos++

/* Triggers a Non-Maskable Interrupt */
void NMI(void)
{
    UBYTE S = regS;
    UBYTE data;

    PHW(regPC);
    PHPB0;
    SetI;
    regPC = dGetWordAligned(0xfffa);
    regS = S;
    xpos += 7; /* handling an interrupt by 6502 takes 7 cycles */
}

/* Check pending IRQ, helps in (not only) Lucasfilm games */
#define CPUCHECKIRQ \
    if (IRQ && !(regP & I_FLAG) && xpos < xpos_limit) { \
        PHPC; \
        PHPB0; \
        SetI; \
        SET_PC(dGetWordAligned(0xfffe)); \
        xpos += 7; \
    }

/*  0  1  2  3  4  5  6  7  8  9  A  B  C  D  E  F */
static UBYTE cycles[256] __attribute__((section(".dtcm"))) =
{
    7, 6, 2, 8, 3, 3, 5, 5, 3, 2, 2, 2, 4, 4, 6, 6,     /* 0x */
    3, 5, 2, 8, 4, 4, 6, 6, 2, 4, 2, 7, 4, 4, 7, 7,     /* 1x */
    6, 6, 2, 8, 3, 3, 5, 5, 4, 2, 2, 2, 4, 4, 6, 6,     /* 2x */
    3, 5, 2, 8, 4, 4, 6, 6, 2, 4, 2, 7, 4, 4, 7, 7,     /* 3x */

    6, 6, 2, 8, 3, 3, 5, 5, 3, 2, 2, 2, 3, 4, 6, 6,     /* 4x */
    3, 5, 2, 8, 4, 4, 6, 6, 2, 4, 2, 7, 4, 4, 7, 7,     /* 5x */
    6, 6, 2, 8, 3, 3, 5, 5, 4, 2, 2, 2, 5, 4, 6, 6,     /* 6x */
    3, 5, 2, 8, 4, 4, 6, 6, 2, 4, 2, 7, 4, 4, 7, 7,     /* 7x */

    2, 6, 2, 6, 3, 3, 3, 3, 2, 2, 2, 2, 4, 4, 4, 4,     /* 8x */
    3, 6, 2, 6, 4, 4, 4, 4, 2, 5, 2, 5, 5, 5, 5, 5,     /* 9x */
    2, 6, 2, 6, 3, 3, 3, 3, 2, 2, 2, 2, 4, 4, 4, 4,     /* Ax */
    3, 5, 2, 5, 4, 4, 4, 4, 2, 4, 2, 4, 4, 4, 4, 4,     /* Bx */

    2, 6, 2, 8, 3, 3, 5, 5, 2, 2, 2, 2, 4, 4, 6, 6,     /* Cx */
    3, 5, 2, 8, 4, 4, 6, 6, 2, 4, 2, 7, 4, 4, 7, 7,     /* Dx */
    2, 6, 2, 8, 3, 3, 5, 5, 2, 2, 2, 2, 4, 4, 6, 6,     /* Ex */
    3, 5, 2, 8, 4, 4, 6, 6, 2, 4, 2, 7, 4, 4, 7, 7      /* Fx */
};

/* 6502 emulation routine - slower but better for banked memory */
void GO_Banked(int limit)
{
#include "cpu_inst.h"
}

/* 6502 emulation routine - fast get/put for non-banked memory */
#define dGetByte(x)   (memory[x])
#define dPutByte(x,y) (memory[x]=y)

ITCM_CODE void GO(int limit)
{
    if (bCartIsBanked) return GO_Banked(limit); // Cart is bigger than 32K so call the CPU handler that can manage banked memory[]

#include "cpu_inst.h"
}

void CPU_Initialise(void)
{
}

void CPU_Reset(void)
{
    IRQ = 0;

    regP = 0x34;        /* The unused bit is always 1, I flag set! */
    CPU_PutStatus();    /* Make sure flags are all updated */
    regS = 0xff;        /* Stack at back end */
    regPC = dGetWordAligned(0xfffc);
}
