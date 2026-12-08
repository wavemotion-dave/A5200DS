/*
 * cartridge.c - cartridge emulation
 *
 * Copyright (C) 2001-2003 Piotr Fusik
 * Copyright (C) 2001-2005 Atari800 development team (see DOC/CREDITS)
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
#include <nds.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "a5200utils.h"
#include "atari.h"
#include "cartridge.h"
#include "memory.h"
#include "antic.h"
#include "pia.h"
#include "input.h"

uint8_t bCartIsBanked    __attribute__((section(".dtcm"))) = 0;
uint8_t SuperCart_bank   __attribute__((section(".dtcm"))) = 15;
uint8_t *shadow_bank     __attribute__((section(".dtcm"))) = (uint8_t *)0x06820000; // Slightly faster for memcpy()

extern void restore_bottom_screen(void);

static const struct config_t cart_table[] =
{
    {0xDEADBEEF,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,YES_FSL,    256,    256,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Default Cart - If no other cart type found...
    {0xc7d41db3,    CART_5200_NS_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,24,  0,  X_FIRE,    X_FIRE, 1},  // Ant Eater.a52
    {0x55c0d66a,    CART_5200_NS_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,22,  0,  X_FIRE,    X_FIRE, 0},  // Atari 5200 Calibration Cart
    {0xce07d9ad,    CART_5200_EE_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    239,    32,16,  0,  X_FIRE,    X_FIRE, 0},  // Atari Diagnostics v2.3
    {0xf43e7cd0,    CART_5200_NS_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,YES_FSH,    256,    256,    32,18,  0,  X_FIRE,    X_FIRE, 0},  // Activision Decathlon, The (USA).a52
    {0x69cc2cd6,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    252,    32,22,  0,  X_FIRE,    X_FIRE, 0},  // Adventure II-a.a52
    {0xaa600fac,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    252,    32,22,  0,  X_FIRE,    X_FIRE, 0},  // Adventure II-b.a52
    {0x68aa7b0a,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    252,    32,22,  0,  X_FIRE,    X_FIRE, 0},  // Adventure II.a52
    {0x3b1326c6,    CART_5200_8,        CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Alien Ambush(XL Conversion).a52
    {0x897d2366,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,22,  0,  X_FIRE,    X_FIRE, 0},  // Alien Swarm (XL Conversion).a52
    {0x35484751,    CART_5200_NS_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,24,  2,  X_FIRE,    X_FIRE, 0},  // A.E. (Anti-Enviormental Encounter).a52
    {0x3e382e45,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    250,    32,17,  0,  X_FIRE,    X_FIRE, 0},  // ANALOG Multicart (XL Conversion).a52
    {0x0db8dd03,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    252,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Archon (XL Conversion).a52
    {0x4019ecec,    CART_5200_EE_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    240,    32,16,  0,  X_FIRE,    X_FIRE, 0},  // Astro Chase (USA).a52
    {0x18417ada,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    248,    32,18,  0,  X_FIRE,    X_FIRE, 0},  // Astro Grover (XL Conversion).a52
    {0xc99db95f,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,19,  0,  X_FIRE,    X_FIRE, 0},  // Atlantis (XL Conversion).a52
    {0x15cafede,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,20,  0,  X_FIRE,    X_FIRE, 0},  // Attack of the Mutant Camels (XL Conversion).a52
    {0x4a2056d5,    CART_5200_8,        CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Bacterion (XL Conversion).a52
    {0xdef2a207,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_30,MAX_185,    1,  NO_FS,    256,    256,    32,16,  0,  X_FIRE,    X_FIRE, 0},  // Ballblazer (USA).a52
    {0x67261f79,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    246,    32,25,  0,  X_PANUP,   X_FIRE, 0},  // Batty Builders (XL Conversion).a52
    {0xb3b8e314,    CART_5200_EE_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    252,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Battlezone.a52
    {0x0624e6e7,    CART_5200_NS_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    252,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Blueprint (1982) (CBS).a52
    {0xa3a16596,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // BCs Quest For Tires (XL Conversion).a52
    {0xd9d71dce,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,24,  0,  X_PANDN,   X_FIRE, 0},  // Biscuits From Hell.bin
    {0x266d9324,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    228,    32,17,  0,  X_FIRE,    X_FIRE, 0},  // Blaster.a52
    {0xc8f9c094,    CART_5200_NS_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    228,    32,17,  0,  X_FIRE,    X_FIRE, 0},  // Blaster.a52
    {0x3aa7bc0e,    CART_5200_NS_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    248,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // BlowSub.a52
    {0x9bae58dc,    CART_5200_NS_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    247,    32,20,  0,  X_FIRE,    X_FIRE, 1},  // Beamrider (USA).a52
    {0xbe3cd348,    CART_5200_NS_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,25,  0,  X_FIRE,    X_FIRE, 0},  // Berzerk (USA).a52
    {0x56aca9c3,    CART_5200_64,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,28,  0,  X_FIRE,    X_FIRE, 0},  // Berks4.a52
    {0x55545848,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,31,  0,  X_PANU2,   X_FIRE, 0},  // Beef Drop Ultimate SD Edition.a52
    {0x344132b3,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,31,  0,  X_PANU2,   X_FIRE, 0},  // Beef Drop + (Beef Drop Hack).a52
    {0xc44858e5,    CART_5200_128,      CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,YES_FSH,    256,    217,    32, 8,  0,  X_FIRE,    X_FIRE, 1},  // Bosconian (128k AtariMaxSD conversion).a52
    {0xb049115d,    CART_5200_128,      CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,YES_FSH,    256,    217,    32, 8,  0,  X_FIRE,    X_FIRE, 1},  // Bosconian 1.5f (128k AtariMaxSD conversion).a52
    {0xbbc7d63c,    CART_5200_512,      CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,YES_FSH,    256,    217,    32, 8,  0,  X_FIRE,    X_FIRE, 1},  // Bosconian 1.5f (128k AtariMaxSD conversion).a52
    {0x57e7945e,    CART_5200_40,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    254,    24,28,  0,  X_PANUP,   X_FIRE, 0},  // Bounty Bob Strikes Back (Merged) (Big Five Software) (U).a52
    {0x04807705,    CART_5200_EE_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_30,MAX_185,    1,  NO_FS,    256,    256,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Buck Rogers - Planet of Zoom (USA).a52
    {0x1d161671,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Buried Bucks (XL Conversion).a52
    {0x2b760c6e,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,YES_FSL,    256,    256,    32,23,  0,  X_FIRE,    X_FIRE, 0},  // Captain Beeble (XL Conversion).a52
    {0xd1d31e79,    CART_5200_NS_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,YES_FSH,    320,    241,    64,21,  0,  X_FIRE,    X_FIRE, 1},  // Capture the Flag.a52
    {0x09fc7648,    CART_5200_8,        CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_30,MAX_185,    1,  NO_FS,    256,    256,    32,15,  0,  X_FIRE,    X_FIRE, 0},  // Carol Shaw's River Raid (USA).a52
    {0x7c988054,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,22,  0,  X_FIRE,    X_FIRE, 0},  // Castle Blast (USA) (Unl).a52
    {0xd50e4061,    CART_5200_32,       CTRL_JOY,   ANALOG,      ANA_FASTEST, MIN_5, MAX_220,    1,  NO_FS,    256,    240,    32,16,  0,  X_FIRE,    X_FIRE, 0},  // Castle Crisis (USA) (Unl).a52
    {0xd1b64581,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,YES_FSL,    256,    256,    32,15,  0,  X_PANDN,   X_FIRE, 1},  // Caverns of Mars (Conv).a52
    {0x2fdb70c1,    CART_5200_NS_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Caverns Of Mars 2 (Conv).a52
    {0x2fb8412a,    CART_5200_NS_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    0,  NO_FS,    256,    250,    32,25,  0,  X_FIRE,    X_FIRE, 0},  // Caverns Of Mars 3 (Phobos).a52
    {0x536a70fe,    CART_5200_EE_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_45,MAX_165,    1,  NO_FS,    256,    251,    32,16,  0,  X_FIRE,    X_FIRE, 0},  // Centipede (USA).a52
    {0x0f6c1af4,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Chess (XL Conversion).a52
    {0x0244c402,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,YES_FSH,    256,    240,    32,19,  0,  X_FIRE,    X_FIRE, 0},  // Chop Suey.a52
    {0x9ad53bbc,    CART_5200_NS_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,30,  2,  X_FIRE,    X_FIRE, 0},  // Choplifter! (USA).a52
    {0xb2d018b1,    CART_5200_32,       CTRL_JOY,   ANALOG,      ANA_FASTER,  MIN_5, MAX_220,    1,  NO_FS,    256,    240,    32,19,  2,  X_FIRE,    X_FIRE, 0},  // Chicken (XL Conversion).a52
    {0x855367eb,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,22,  0,  X_FIRE,    X_FIRE, 0},  // Claim Jumper (XL Conversion).a52
    {0xb0553a77,    CART_5200_NS_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,22,  0,  X_FIRE,    X_FIRE, 0},  // Claim Jumper (XL Converion Alternate).a52
    {0x0dafa507,    CART_5200_32,       CTRL_JOY,   ANALOG,      ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Clowns & Balloons (XL Conversion).a52
    {0x58a0d074,    CART_5200_NS_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    252,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Cloudburst.a52
    {0xf1f42bbd,    CART_5200_EE_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    254,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Congo Bongo (USA).a52
    {0x82b91800,    CART_5200_EE_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    254,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Congo Bongo (USA).a52 (alt)
    {0xfd541c80,    CART_5200_EE_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    252,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Countermeasure (USA).a52
    {0x219615d9,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    240,    32,19,  0,  X_FIRE,    X_FIRE, 0},  // COSMI (XL Conversion).a52
    {0xd56be4bc,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Crossfire (XL Conversion).a52
    {0x596f61d1,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,23,  0,  X_FIRE,    X_FIRE, 0},  // Crystal Castles (Final Conversion).a52
    {0x60e91390,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,23,  0,  X_FIRE,    X_FIRE, 0},  // Curse of the Lost Miner.a52
    {0x4b910461,    CART_5200_NS_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,23,  0,  X_FIRE,    X_FIRE, 0},  // David Crane's Pitfall II - Lost Caverns (USA).a52
    {0xbd52623b,    CART_5200_EE_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_30,MAX_185,    1,  NO_FS,    256,    256,    32,23,  0,  X_FIRE,    X_FIRE, 0},  // Defender (1982) (Atari).a52
    {0x2174730e,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,18,  0,  X_FIRE,    X_FIRE, 0},  // Demon Attack (XL Conversion).a52
    {0x1273a5d1,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,18,  0,  X_FIRE,    X_FIRE, 0},  // Desmonds Dungeon (XL Conversion).a52
    {0x7882a1c0,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,24,  2,  X_FIRE,    X_FIRE, 0},  // Diamond Mine (XL Conversion).a52
    {0x6a687f9c,    CART_5200_EE_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    340,    256,    34,22,  0,  X_FIRE,    X_FIRE, 0},  // Dig Dug (1983) (Atari).a52
    {0x8eee62a0,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,31,  0,  X_PANUP,   X_FIRE, 0},  // Donkey Kong Arcade.a52
    {0xe902c79e,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,31,  0,  X_PANUP,   X_FIRE, 0},  // Donkey Kong (XL Conversion).a52
    {0x27bb7061,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,31,  0,  X_PANUP,   X_FIRE, 0},  // Donkey Kong Encore.a52
    {0x383a9157,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    248,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Donkey Kong Jr Enhanded.a52
    {0x8871b8ed,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    248,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Donkey Kong Jr (XL Conversion).a52
    {0x624cf75c,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    248,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Donkey Kong Jr (Arcade Gfx).a52
    {0x460def2d,    CART_5200_8,        CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    254,    32,27,  0,  X_FIRE,    X_FIRE, 0},  // Dreadnaught Factor, The (USA).a52
    {0x5bd8d5ef,    CART_5200_NS_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    254,    32,27,  0,  X_FIRE,    X_FIRE, 0},  // Dreadnaught Factor II, The (USA).a52
    {0xbce9e1c2,    CART_5200_NS_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    244,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Drelbs.a52
    {0x42214594,    CART_5200_64_SWAP,  CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,25,  0,  X_FIRE,    X_FIRE, 0},  // Dropzone (64k conversion).a52
    {0x7a10c551,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    246,    32,23,  0,  X_PANUP,   X_FIRE, 0},  // Ducks Ahoy.a52    
    {0x6bd0efea,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,YES_FSH,    256,    240,    32,20,  0,  X_FIRE,    X_FIRE, 0},  // Encounter.a52
    {0x5e82a934,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,22,  0,  X_FIRE,    X_FIRE, 0},  // ET (32k).a52
    {0x2619c4f2,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_15,MAX_200,    1,  NO_FS,    256,    256,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Fairy Force (homebrew).a52
    {0xfef8c657,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,26,  0,  X_FIRE,    X_FIRE, 0},  // Fast Eddie (XL Conversion).a52
    {0x246bc200,    CART_5200_8,        CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,25,  0,  X_FIRE,    X_FIRE, 0},  // Falcon (XL Conversion).a52
    {0x89b2d7e5,    CART_5200_8,        CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    259,    244,    32,15,  0,  X_FIRE,    X_FIRE, 0},  // Floyd The Droid (XL Conversion).a52
    {0x04b299a4,    CART_5200_EE_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    250,    32,25,  0,  X_FIRE,    X_FIRE, 0},  // Frisky Tom (USA) (Proto).a52
    {0x37622411,    CART_5200_EE_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    250,    32,25,  0,  X_FIRE,    X_FIRE, 0},  // Frisky Tom (USA) (Hack).a52
    {0x1b809acc,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,26,  0,  X_FIRE,    X_FIRE, 0},  // Fort Apocalypse (XL Conversion).a52
    {0xae7e3444,    CART_5200_8,        CTRL_FROG,  DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    251,    32,25,  0,  X_PANUP,   X_FIRE, 0},  // Frogger (1983) (Parker Bros).a52
    {0x70a04f6d,    CART_5200_NS_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    251,    32,25,  0,  X_PANUP,   X_FIRE, 0},  // Frogger (no button hack).a52
    {0x0af19345,    CART_5200_EE_16,    CTRL_FROG,  DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    249,    32,17,  0,  X_FIRE,    X_FIRE, 0},  // Frogger II - Threeedeep! (USA).a52
    {0x4c5f1847,    CART_5200_8,        CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    248,    32,11,  0,  X_FIRE,    X_FIRE, 0},  // Galactic_Chase.a52
    {0x3ef4a23f,    CART_5200_8,        CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    238,    32,17,  0,  X_FIRE,    X_FIRE, 0},  // Galaxian (1982) (Atari).a52
    {0x59ec9114,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Gateway to Apshai (XL Conversion).a52
    {0xc05ff97c,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    267,    254,    40,18,  0,  X_FIRE,    X_FIRE, 0},  // Gebelli (XL Conversion).a52
    {0xe955db74,    CART_5200_8,        CTRL_JOY,   ANALOG,      ANA_SLOWEST, MIN_5, MAX_220,    1,  NO_FS,    256,    251,    32,23,  0,  X_FIRE,    X_FIRE, 0},  // Gorf (1982) (CBS).a52
    {0x7f732dc9,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    251,    32,23,  0,  X_FIRE,    X_FIRE, 0},  // Gorf Converted (1982) (CBS).a52
    {0x063ec2c4,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    249,    32,22,  0,  X_FIRE,    X_FIRE, 0},  // Gremlins (USA).a52
    {0x8deefa2f,    CART_5200_8,        CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,31,  0,  X_PANDN,   X_FIRE, 0},  // GunPowderCharlie (XL Conversion).a52
    {0xcfd4a7f9,    CART_5200_EE_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,22,  0,  X_FIRE,    X_FIRE, 0},  // Gyruss (USA).a52
    {0x44ecaee7,    CART_5200_EE_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,22,  0,  X_FIRE,    X_FIRE, 0},  // Gyruss (Autofire Hack).a52
    {0x10a4cd71,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,22,  0,  X_FIRE,    X_FIRE, 0},  // Gyruss (Autofire Hack - Updated 2024).a52
    {0x18a73af3,    CART_5200_NS_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,16,  0,  X_PANDN,   X_FIRE, 0},  // H.E.R.O. (USA).a52
    {0x90875ff3,    CART_5200_EE_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    278,    256,    44,24,  0,  X_PANUP,   X_FIRE, 0},  // Hangly Pollux.a52
    {0xc5392cba,    CART_5200_EE_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    278,    256,    44,24,  0,  X_PANUP,   X_FIRE, 0},  // Hangly Man.a52
    {0x41fcee82,    CART_5200_EE_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    278,    256,    44,24,  0,  X_PANUP,   X_FIRE, 0},  // Hangly Man Plus.a52
    {0x731fd47d,    CART_5200_EE_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    278,    256,    44,24,  0,  X_PANUP,   X_FIRE, 0},  // Hangly Man Plus (Ghost Eyes).a52
    {0x34ce6d88,    CART_5200_NS_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Heavy Metal.a52
    {0xf30aa678,    CART_5200_8,        CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,27,  0,  X_FIRE,    X_FIRE, 0},  // Hot Blocks.a52
    {0x5ae93e04,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    224,    32,13,  0,  X_FIRE,    X_FIRE, 0},  // Hyperblast! (XL Conversion).a52
    {0xe76a0fb6,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Intellidiscs Final Version.a52
    {0xa84e68b9,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Ixion (XL Conversion).a52
    {0xd9ae4518,    CART_5200_EE_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    246,    32,22,  0,  X_FIRE,    X_FIRE, 0},  // James Bond 007 (USA).a52
    {0xb6150460,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,YES_FSL,    320,    256,    52,24,  2,  X_FIRE,    X_FIRE, 0},  // Jawbreaker (XL Conversion).a52
    {0xbfd30c01,    CART_5200_EE_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,22,  0,  X_FIRE,    X_FIRE, 0},  // Joust (USA).a52
    {0x59983c40,    CART_5200_EE_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,22,  0,  X_FIRE,    X_FIRE, 0},  // Jr. Pac-Man (USA) (Proto).a52
    {0x7c30592c,    CART_5200_EE_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,22,  0,  X_FIRE,    X_FIRE, 0},  // Jr Pac-Man (1984) (Atari) (U).a52
    {0xfb35d43b,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    244,    32,18,  0,  X_FIRE,    X_FIRE, 0},  // Jumpman Jr (Conv).a52
    {0xeca59908,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    244,    32,18,  0,  X_FIRE,    X_FIRE, 0},  // Jumpman Jr (XL Conversion).a52
    {0x70b03683,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    244,    32,18,  0,  X_FIRE,    X_FIRE, 0},  // Jumpman Jr (XL Conversion - fixed 2024).a52
    {0x2c676662,    CART_5200_EE_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    252,    32,23,  0,  X_FIRE,    X_FIRE, 0},  // Jungle Hunt (USA).a52
    {0x41cee3bb,    CART_5200_EE_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    252,    32,23,  0,  X_FIRE,    X_FIRE, 0},  // Jungle Hunt (Pirate Pete Hack v3).a52
    {0x85582743,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    252,    32,23,  0,  X_FIRE,    X_FIRE, 0},  // Jungle Hunt (32K Pirate Pete Hack v3).a52
    {0x34928a3f,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    248,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Juno First (XL Conversion).a52
    {0x420f5d0b,    CART_5200_4,        CTRL_JOY,   ANALOG,      ANA_FASTEST, MIN_5, MAX_220,    1,  NO_FS,    256,    250,    32,22,  0,  X_FIRE,    X_FIRE, 0},  // Kaboom! (USA).a52
    {0xb04635db,    CART_5200_NS_16,    CTRL_JOY,   ANALOG,      ANA_FASTEST, MIN_5, MAX_220,    1,  NO_FS,    256,    250,    32,22,  0,  X_FIRE,    X_FIRE, 0},  // Kaboom! (No 1812).a52
    {0xecfa624f,    CART_5200_EE_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Kangaroo (USA).a52
    {0x8fe3bb2c,    CART_5200_8,        CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,23,  0,  X_FIRE,    X_FIRE, 0},  // Keystone Kapers (USA).a52
    {0x917be656,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    249,    32,26,  0,  X_FIRE,    X_FIRE, 0},  // Koffi - Yellow Kopter (USA) (Unl).a52
    {0x2ad24e49,    CART_5200_8,        CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,22,  0,  X_FIRE,    X_FIRE, 0},  // Kid Grid.a52
    {0xee702214,    CART_5200_8,        CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,22,  0,  X_FIRE,    X_FIRE, 0},  // K-Razy Shoot-Out (USA).a52
    {0x5e8cbf78,    CART_5200_8,        CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,22,  0,  X_FIRE,    X_FIRE, 0},  // K-Razy Shoot-Out (1982) (CBS) [h1] (Two Port).a52
    {0xcb5355b9,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // K-Star Patrol (XL Conversion).a52
    {0x73a3f5f4,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,YES_FSH,    256,    256,    32,24,  0,  X_FIRE,    X_FIRE, 1},  // Laser Gates (Conversion).a52
    {0x2e2bee02,    CART_5200_64_SWAP,  CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Laser Hawk (64k conversion).a52
    {0x83517703,    CART_5200_NS_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,22,  0,  X_FIRE,    X_FIRE, 0},  // Last Starfighter, The (USA) (Proto).a52
    {0x3761527f,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,22,  0,  X_FIRE,    X_FIRE, 0},  // Last Starfighter, The (USA) (Proto).a52
    {0x240a1e1a,    CART_5200_8,        CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,12,  0,  X_PANDN,   X_FIRE, 0},  // Megamania (1983) (Activision).a52
    {0xfe9abd19,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_15,MAX_200,    1,  NO_FS,    256,    256,    32,28,  0,  X_PANUP,   X_FIRE, 0},  // MajorBlink_5200_V2 (XL Conversion).a52
    {0x873742f1,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    252,    32,22,  0,  X_FIRE,    X_FIRE, 0},  // Mario Brothers (1983) (Atari).a52
    {0xefe10da1,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    252,    32,22,  0,  X_FIRE,    X_FIRE, 0},  // Mario Brothers Encore.a52
    {0x01555a88,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    252,    32,22,  0,  X_FIRE,    X_FIRE, 0},  // MarioBros52_Encore_improved.a52
    {0xab8e035b,    CART_5200_NS_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    251,    32,25,  0,  X_FIRE,    X_FIRE, 0},  // Meteorites (USA).a52
    {0x9fb13411,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Meebzork (1983) (Atari).a52
    {0x931a454a,    CART_5200_EE_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    276,    256,    41,24,  1,  X_FIRE,    X_FIRE, 0},  // Microgammon.a52
    {0x969cfe1a,    CART_5200_NS_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_30,MAX_185,    0,  NO_FS,    256,    255,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Millipede (USA) (Proto).a52
    {0x57050d5d,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_30,MAX_185,    0,  NO_FS,    256,    255,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Millipede (USA) (Refined 2024).a52
    {0x7df1adfb,    CART_5200_NS_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Miner 2049er Starring Bounty Bob (USA).a52
    {0xc597c087,    CART_5200_EE_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    0,  NO_FS,    256,    240,    32,19,  1,  X_FIRE,    X_FIRE, 0},  // Miniature Golf (1983) (Atari).a52
    {0x44d3ff6f,    CART_5200_8,        CTRL_JOY,   ANALOG,      ANA_SLOWER,  MIN_20,MAX_185,    1,  NO_FS,    256,    256,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Missile Command (USA).a52
    {0xda25c34a,    CART_5200_32,       CTRL_JOY,   ANALOG,      ANA_SLOWER,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // MC+final.a52
    {0x2a640143,    CART_5200_EE_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    244,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Montezuma's Revenge featuring Panama Joe (USA).a52
    {0xeb0b4bba,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    244,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Montezuma's Revenge (Rexux - final).a52
    {0xd0b2f285,    CART_5200_NS_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Moon Patrol (USA).a52
    {0x2cf25fa0,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    254,    32,25,  0,  X_FIRE,    X_FIRE, 0},  // Moon Patrol Redux.a52
    {0x0f24243c,    CART_5200_8,        CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,YES_FSH,    256,    256,    32,22,  0,  X_FIRE,    X_FIRE, 1},  // Mountain King (USA).a52
    {0x7e12baf7,    CART_5200_8,        CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,YES_FSH,    256,    256,    32,22,  0,  X_FIRE,    X_FIRE, 1},  // Mountain King (1984) (Sunrise Software) [h1] (Two Port).a52
    {0x1f21446e,    CART_5200_64,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    246,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // M.U.L.E. (64k conversion).a52
    {0xb132a38d,    CART_5200_32,       CTRL_QBERT, DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    255,    244,    32,19,  0,  X_FIRE,    X_FIRE, 0},  // Mr Cool (XL Conversion).a52
    {0xaa55f9be,    CART_5200_8,        CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    277,    247,    32,21,  0,  X_FIRE,    X_FIRE, 0},  // Mr. Do!'s Castle (USA).a52
    {0x752f5efd,    CART_5200_EE_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    254,    32,25,  0,  X_FIRE,    X_FIRE, 0},  // Ms. Pac-Man (USA).a52
    {0xdaeae9ad,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    254,    32,25,  0,  X_FIRE,    X_FIRE, 0},  // Ms. Pac-Man Encore.a52
    {0xf5aa8208,    CART_5200_NS_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,YES_FSH,    256,    256,    32,17,  0,  X_PANDN,   X_FIRE, 0},  // Munchy (XL Conversion).a52
    {0x0b37ef0b,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    240,    32,19,  0,  X_FIRE,    X_FIRE, 0},  // Necromancer.a52
    {0x3ddb8ace,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    240,    32,19,  2,  X_FIRE,    X_FIRE, 0},  // Night Mission(XL Conversion).a52    
    {0x0f77eb0d,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,22,  0,  X_FIRE,    X_FIRE, 0},  // Oils Well (XL Conversion).a52
    {0x646bbe82,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    240,    32,19,  0,  X_FIRE,    X_FIRE, 0},  // O'Riley's Mine (XL Conversion).a52
    {0x2368cb24,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,YES_FSH,    256,    240,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Overflow Santa.a52    
    {0x8873ef51,    CART_5200_EE_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,25,  0,  X_FIRE,    X_FIRE, 0},  // Pac-Man (USA).a52
    {0x21966b5c,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,25,  0,  X_FIRE,    X_FIRE, 0},  // Pac-Man (Fixed Munch V2).a52
    {0x4cc139d0,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,YES_FSH,    269,    240,    34,14,  2,  X_FIRE,    X_FIRE, 0},  // Pacific Coast Hwy (XL Conversion).a52
    {0x366c9c2a,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    0,  NO_FS,    256,    240,    32,19,  0,  X_FIRE,    X_FIRE, 0},  // Pastfinder (XL Conversion).a52
    {0x52763af4,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    0,  NO_FS,    256,    240,    32,19,  0,  X_FIRE,    X_FIRE, 0},  // Pastfinder (HIP Demo).a52
    {0xe4f8ba8c,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    254,    32,24,  0,  X_PANUP,   X_FIRE, 0},  // Pengo (USA).a52
    {0x2af2aa4b,    CART_5200_NS_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,23,  0,  X_FIRE,    X_FIRE, 0},  // Pinhead.a52
    {0xb2887833,    CART_5200_8,        CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,25,  0,  X_FIRE,    X_FIRE, 0},  // Pitfall! (USA).a52 (original)
    {0x78cd4061,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Pitfall (classics fix).a52
    {0xc23d81f5,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Pitstop (XL Conversion).a52
    {0x2c1615d0,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,24,  2,  X_FIRE,    X_FIRE, 0},  // Protector II (XL Conversion).a52
    {0xabc2d1e4,    CART_5200_EE_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_30,MAX_185,    1,  NO_FS,    256,    256,    32,22,  0,  X_FIRE,    X_FIRE, 0},  // Pole Position (USA).a52
    {0x28210510,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Pooyan.a52
    {0xa18a9a40,    CART_5200_EE_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,22,  0,  X_FIRE,    X_FIRE, 0},  // Popeye (USA).a52
    {0x87c94e0b,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,25,  0,  X_FIRE,    X_FIRE, 0},  // Popeye Arcade Final (Hack).a52
    {0xecaadc22,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,25,  0,  X_FIRE,    X_FIRE, 0},  // Popeye Encore.a52
    {0x68ea7baa,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,25,  0,  X_FIRE,    X_FIRE, 0},  // Popeye Encore - Mono Punch.a52
    {0xf922efee,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,21,  0,  X_FIRE,    X_FIRE, 0},  // Preppie (XL Conversion).a52
    {0x47dc1314,    CART_5200_NS_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,21,  0,  X_FIRE,    X_FIRE, 0},  // Preppie (XL Conversion).a52
    {0x790a8be1,    CART_5200_NS_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,21,  0,  X_FIRE,    X_FIRE, 0},  // Preppie II (XL Conversion).a52    
    {0x28278cd6,    CART_5200_8,        CTRL_JOY,   ANALOG,      ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,22,  0,  X_FIRE,    X_FIRE, 0},  // Pete's Diagnostics (1982) (Atari).a52
    {0x3fe4a401,    CART_5200_8,        CTRL_QBERT, DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    37,34,  0,  X_PANUP,   X_FIRE, 0},  // Q-bert (USA).a52
    {0xaaf3d843,    CART_5200_8,        CTRL_QBERT, DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    37,34,  0,  X_PANUP,   X_FIRE, 0},  // Q-bert No Button Hack.a52
    {0xf109cb53,    CART_5200_NS_16,    CTRL_QBERT, DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    37,34,  0,  X_PANUP,   X_FIRE, 0},  // Q-bert No Button Hack.a52
    {0xeacc4f14,    CART_5200_NS_16,    CTRL_QBERT, DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    37,34,  0,  X_PANUP,   X_FIRE, 0},  // Q-bert No Button Hack.a52
    {0xaea6d2c2,    CART_5200_EE_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    254,    32,22,  0,  X_FIRE,    X_FIRE, 0},  // QIX (USA).a52
    {0xb5f3402b,    CART_5200_NS_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    0,  NO_FS,    256,    256,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Quest for Quintana Roo (USA).a52
    {0xcfe4aa0c,    CART_5200_NS_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,20,  0,  X_FIRE,    X_FIRE, 0},  // RainbowWalker.a52
    {0xd9e3fb4d,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    240,    32,19,  0,  X_FIRE,    X_FIRE, 0},  // Rally (XL Conversion).a52
    {0x1af6982c,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,22,  0,  X_FIRE,    X_FIRE, 0},  // Ratcatcher.a52
    {0x44166592,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    240,    32,17,  0,  X_FIRE,    X_FIRE, 0},  // RealSports Baseball (USA).a52
    {0xdd217276,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    248,    32,17,  0,  X_FIRE,    X_FIRE, 0},  // RealSports Basketball (USA).a52
    {0xc90196fa,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // RealSports Basketball (USA).a52
    {0x4336c2cc,    CART_5200_EE_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    246,    32,21,  0,  X_FIRE,    X_FIRE, 0},  // RealSports Football (USA).a52
    {0xecbd1853,    CART_5200_EE_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    240,    32,16,  0,  X_FIRE,    X_FIRE, 0},  // RealSports Soccer (USA).a52
    {0x10f33c90,    CART_5200_EE_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,16,  0,  X_FIRE,    X_FIRE, 0},  // RealSports Tennis (USA).a52
    {0x762c591b,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    252,    32,20,  0,  X_FIRE,    X_FIRE, 0},  // Rescue on Fractalus! (USA).a52
    {0xa97606ab,    CART_5200_EE_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    220,    32,10,  0,  X_FIRE,    X_FIRE, 0},  // Road Runner (USA) (Proto).a52
    {0x9c34cc76,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Robnbanks.a52
    {0x49f6595e,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Robnbanks-Arcade.a52
    {0x2478b1fd,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Robnbanks-Arcade v2.a52
    {0x4252abd9,    CART_5200_NS_16,    CTRL_ROBO,  DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    250,    32,23,  0,  X_FIRE,    X_FIRE, 0},  // Robotron 2084 (USA).a52
    {0x40e48084,    CART_5200_32,       CTRL_ROBO,  DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    250,    32,23,  0,  X_FIRE,    X_FIRE, 0},  // Robotron 2084 (Arcade Hack).a52
    {0xe4b96594,    CART_5200_32,       CTRL_ROBO,  DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    250,    32,23,  0,  X_FIRE,    X_FIRE, 0},  // Robotron 2084 (Alt Colors).a52
    {0x9a4f1056,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    246,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Runner Bear.a52
    {0xfdf0f296,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    250,    32,28,  0,  X_PANUP,   X_FIRE, 0},  // Satans Hollow (Conv).a52
    {0xdc90ea67,    CART_5200_NS_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,22,  0,  X_FIRE,    X_FIRE, 0},  // Savage Pond (XL Conversion).a52
    {0x41e48cff,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    254,    32,16,  0,  X_PANDN,   X_FIRE, 0},  // Scramble.a52
    {0xa87c92e0,    CART_5200_NS_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    250,    32,25,  0,  X_FIRE,    X_FIRE, 0},  // Sea Chase.a52
    {0x66b4ea6b,    CART_5200_64_SWAP,  CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,YES_FSL,    256,    252,    32,24,  0,  X_FIRE,    X_FIRE, 1},  // Sea Dragon 64.a52
    {0x20b68254,    CART_5200_NS_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    252,    32,24,  0,  X_FIRE,    X_FIRE, 1},  // Sea Dragon.a52
    {0x04eb6f41,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,23,  0,  X_FIRE,    X_FIRE, 0},  // Shamus (XL Conversion).a52
    {0xa0e29983,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,13,  0,  X_FIRE,    X_FIRE, 0},  // Shamus Case II (XL Conversion).a52
    {0xfb1429b4,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    252,    32,25,  0,  X_FIRE,    X_FIRE, 0},  // Sinistar.a52
    {0xb68d61e8,    CART_5200_EE_16,    CTRL_ROBO,  DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    252,    32,20,  0,  X_PANDN,   X_FIRE, 0},  // Space Dungeon (USA).a52
    {0xde5c354a,    CART_5200_8,        CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    254,    32,20,  0,  X_PANDN,   X_FIRE, 0},  // Space Invaders (USA).a52
    {0x4f724cd8,    CART_5200_NS_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    254,    32,20,  0,  X_PANDN,   X_FIRE, 0},  // Space Invaders - 60 point UFO Fix.a52
    {0x6f0b4b34,    CART_5200_NS_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    254,    32,20,  0,  X_PANDN,   X_FIRE, 0},  // Space Invaders Arcade.a52
    {0xaf796cfc,    CART_5200_NS_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,YES_FSH,    256,    256,    32,23,  0,  X_PANDN,   X_FIRE, 0},  // Space Invaders Deluxe.a52
    {0x387365dc,    CART_5200_NS_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    248,    32,20,  0,  X_FIRE,    X_FIRE, 0},  // Space Shuttle - A Journey Into Space (USA).a52
    {0x4e35e0fc,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,YES_FSH,    284,    256,    46,19,  0,  X_FIRE,    X_FIRE, 1},  // SpeedAce5200.a52
    {0x3c311303,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    0,  NO_FS,    256,    256,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Spitfire (1984) (Atari) (Prototype).a52
    {0x4eff1e32,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    254,    32,25,  0,  X_PANUP,   X_FIRE, 0},  // Spy Hunter (XL Conversion).a52
    {0x1d1cee27,    CART_5200_EE_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Stargate (Proto).a52
    {0xb29028f9,    CART_5200_NS_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,22,  0,  X_FIRE,    X_FIRE, 0},  // Star Island.a52
    {0x7d819a9f,    CART_5200_EE_16,    CTRL_SR,    DIGITAL,     ANA_NORMAL,  MIN_30,MAX_185,    0,  NO_FS,    256,    251,    32,25,  0,  X_FIRE,    X_FIRE, 0},  // Star Raiders (USA).a52
    {0xb9a9a96b,    CART_5200_NS_16,    CTRL_JOY,   ANALOG,      ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Star Rider.a52
    {0x69f23548,    CART_5200_EE_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,16,  0,  X_FIRE,    X_FIRE, 0},  // Star Trek - Strategic Operations Simulator (USA).a52
    {0x75f566df,    CART_5200_EE_16,    CTRL_JOY,   ANALOG,      ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    250,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Star Wars - The Arcade Game (USA).a52
    {0x0675f0a5,    CART_5200_8,        CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,22,  0,  X_FIRE,    X_FIRE, 0},  // Star Wars - ROTJ - Death Star Battle (1983) (Parker Bros).a52
    {0xa0642110,    CART_5200_4,        CTRL_JOY,   ANALOG,      ANA_FASTER,  MIN_5, MAX_220,    1,  NO_FS,    280,    256,    36,18,  0,  X_FIRE,    X_FIRE, 0},  // Super Breakout (USA).a52
    {0x97debcd2,    CART_5200_8,        CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    255,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Super Cobra (USA).a52
    {0xfd8f0cd4,    CART_5200_EE_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,35,  0,  X_PANUP,   X_FIRE, 0},  // Super Pac Man Final (5200).a52
    {0x0a4ddb1e,    CART_5200_NS_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,35,  0,  X_PANUP,   X_FIRE, 0},  // Super Pac Man.a52
    {0x66ab8451,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,35,  0,  X_PANUP,   X_FIRE, 0},  // Super Pac Man Final Hack (5200).a52
    {0x549ce415,    CART_5200_NS_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Superfly (XL Conversion).a52
    {0x295e6a27,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,23,  0,  X_FIRE,    X_FIRE, 0},  // Tapper (XL Conversion).a52
    {0xc18d30fa,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,23,  0,  X_FIRE,    X_FIRE, 0},  // Tapper (XL Conversion).a52
    {0x1187342f,    CART_5200_NS_16,    CTRL_JOY,   ANALOG,      ANA_SLOWER,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,22,  0,  X_FIRE,    X_FIRE, 0},  // Tempest (1983) (Atari) (Prototype) [!].a52
    {0x2f02d826,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,YES_FSH,    256,    256,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Thetris
    {0x97a9e3f7,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    244,    32,20,  0,  X_FIRE,    X_FIRE, 0},  // Timeslip_5200 (XL Conversion).a52
    {0x99e9c00b,    CART_5200_NS_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Time Runner (XL Conversion).a52
    {0xe3ae4170,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Turmoil (XL Conversion).a52
    {0x217ae174,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Tutankahman.a52
    {0xb08ca999,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    0,  NO_FS,    256,    240,    32,19,  0,  X_FIRE,    X_FIRE, 0},  // Up'n Down (XL Conversion).a52
    {0xcaaea0a4,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Vanguard (USA).a52
    {0x6472502f,    CART_5200_64,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,YES_FSH,    256,    252,    32,23,  0,  X_FIRE,    X_FIRE, 1},  // Wee Ninja RC5.a52
    {0xcd12f58c,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    286,    256,    58,24,  2,  X_FIRE,    X_FIRE, 0},  // Wing War.a52
    {0xd6f7ddfd,    CART_5200_NS_16,    CTRL_SWAP,  DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,18,  0,  X_FIRE,    X_FIRE, 0},  // Wizard of Wor (USA).a52
    {0x271fdab5,    CART_5200_32,       CTRL_JOY,   ANALOG,      ANA_FASTER,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,20,  0,  X_FIRE,    X_FIRE, 0},  // Worm War I (XL Conversion).a52
    {0x338769e3,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    0,  NO_FS,    256,    256,    32,24,  0,  X_FIRE,    X_FIRE, 0},  // Xagon (XL Conversion).a52
    {0xb8faaec3,    CART_5200_EE_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    248,    32,18,  0,  X_FIRE,    X_FIRE, 0},  // Xari Arena (USA) (Proto).a52
    {0xd1c6f325,    CART_5200_8,        CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    248,    32,20,  0,  X_FIRE,    X_FIRE, 0},  // Yars Strike (XL Conversion).a52
    {0x741746d1,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,18,  0,  X_FIRE,    X_FIRE, 0},  // Zaxxon (USA).a52
    {0x9d9d3b5d,    CART_5200_32,       CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,19,  0,  X_FIRE,    X_FIRE, 0},  // Zaxxon 32k_final.a52
    {0xda228530,    CART_5200_8,        CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    250,    32,23,  0,  X_FIRE,    X_FIRE, 0},  // Zenji (USA).a52
    {0x2959d827,    CART_5200_NS_16,    CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,  NO_FS,    256,    256,    32,22,  0,  X_FIRE,    X_FIRE, 0},  // Zone Ranger (USA).a52
    {0x00000000,    CART_NONE,          CTRL_JOY,   DIGITAL,     ANA_NORMAL,  MIN_5, MAX_220,    1,YES_FSL,    256,    240,    32,30,  0,  X_FIRE,    X_FIRE, 0},  // End of List
};

UBYTE           cart_image[CART_MAX_SIZE] __attribute__ ((aligned (4)));    // This is the full cartridge image - up to 512K for the largest Super Banked carts...
struct config_t myConfig __attribute__((section(".dtcm")));

/* Rewinds the stream to its beginning. */
#define Util_rewind(fp) fseek(fp, 0, SEEK_SET)

/* Returns the length of an open stream.
   May change the current position. */
int Util_flen(FILE *fp)
{
    fseek(fp, 0, SEEK_END);
    return (int) ftell(fp);
}

/* special support of Bounty Bob on Atari5200 */

inline void bounty_bob_bank4_set(UBYTE b)
{
    mem_map[0x4] = cart_image + (b * 0x1000) - 0x4000;
}

inline void bounty_bob_bank5_set(UBYTE b)
{
    mem_map[0x5] = cart_image + 0x4000 + (b * 0x1000) - 0x5000;
}

ITCM_CODE UBYTE BountyBob1_GetByte(UWORD addr)
{
    if ((addr >= 0x4ff6) && (addr <= 0x4ff9))
    {
        bounty_bob_bank4_set(addr-0x4ff6);
    }
    return dGetByte(addr);
}

ITCM_CODE UBYTE BountyBob2_GetByte(UWORD addr)
{
    if ((addr >= 0x5ff6) && (addr <= 0x5ff9))
    {
        bounty_bob_bank5_set(addr-0x5ff6);
    }
    return dGetByte(addr);
}

ITCM_CODE void BountyBob1_PutByte(UWORD addr, UBYTE value)
{
    (void)BountyBob1_GetByte(addr);
}

ITCM_CODE void BountyBob2_PutByte(UWORD addr, UBYTE value)
{
    (void)BountyBob2_GetByte(addr);
}


// ------------------------------------------------
// Setup the memory map to point to the right bank
// ------------------------------------------------
ITCM_CODE void SuperCart_bank_set(UBYTE b)
{
    UBYTE *bank_ptr = cart_image + (b * 0x8000);
    mem_map[0x4] = bank_ptr - 0x4000;
    mem_map[0x5] = bank_ptr - 0x4000;
    mem_map[0x6] = bank_ptr - 0x4000;
    mem_map[0x7] = bank_ptr - 0x4000;
    mem_map[0x8] = bank_ptr - 0x4000;
    mem_map[0x9] = bank_ptr - 0x4000;
    mem_map[0xA] = bank_ptr - 0x4000;
    mem_map[0xB] = bank_ptr - 0x4000;
}

// --------------------------------------------------------
// Access to $BFE0-BFFF resets to home bank 1.
// Access to $BFD0-BFDF selects bank according to A2.
// --------------------------------------------------------
ITCM_CODE UBYTE SuperCart_GetByte64(UWORD addr)
{
    if (addr >= 0xBFD0) // Are we in the banking region?
    {
        UBYTE b = (addr & 0x04) ? 1:0;
        SuperCart_bank_set((addr < 0xBFE0) ? b : 1);    // If above 0xBFE0, select "top" bank
    }

    return dGetByte(addr);
}

// --------------------------------------------------------
// Access to $BFE0-BFFF resets to home bank 1.
// Access to $BFD0-BFDF selects bank according to A2.
// This version swaps actual memory - it's slower than the
// banking version but allows us to use the fast CPU driver.
// We do this with hand-tuned assembly that requires that 
// both the source and destination be 8-bit aligned.
// --------------------------------------------------------
ITCM_CODE UBYTE SuperCart_GetByte64_Swap(UWORD addr)
{
    if (addr >= 0xBFD0) // Are we in the banking region?
    {
        UBYTE bank = (addr < 0xBFE0) ? ((addr & 0x04) ? 1:0) : 1;

        if (bank != SuperCart_bank)
        {
            uint32_t *dst = (uint32_t *) (memory + 0x4000);
            const uint32_t *src = (uint32_t *) (shadow_bank + (bank * 0x8000));

            size_t count = 0x8000 >> 5;

            while (count--)
            {
                asm volatile(
                    "ldmia %0!, {r2, r3}\n"
                    "stmia %1!, {r2, r3}\n"
                    "ldmia %0!, {r2, r3}\n"
                    "stmia %1!, {r2, r3}\n"
                    "ldmia %0!, {r2, r3}\n"
                    "stmia %1!, {r2, r3}\n"
                    "ldmia %0!, {r2, r3}\n"
                    "stmia %1!, {r2, r3}\n"
                    : "+r"(src), "+r"(dst)
                    :
                    : "r2", "r3", "memory"
                );
            }
            
            SuperCart_bank = bank;
        }
    }
    
    return dGetByte(addr);
}


// -------------------------------------------------------------
// Access to $BFE0-BFFF resets to home bank 3.
// Access to $BFD0-BFDF changes lower two bank bits by A2-A3.
// Access to $BFC0-BFCF changes upper two bank bits by A2-A3. (should always be zero on 128K)
// -------------------------------------------------------------
ITCM_CODE UBYTE SuperCart_GetByte128(UWORD addr)
{
    if (addr >= 0xBFD0)
    {
        uint8_t bank = (addr >= 0xBFE0) ? 3 : ((addr >> 2) & 0x03);   // $BFE0+: home bank, $BFD0-$BFDF: A2-A3

        if (bank != SuperCart_bank)
        {
            SuperCart_bank = bank;
            SuperCart_bank_set(bank);
        }
    }

    return dGetByte(addr);
}

// -----------------------------------------------------------
// Access to $BFE0-BFFF resets to home bank 7.
// - a read from $BFC0-$BFC3 or $BFC8-$BFCB sets bit 2 to 0,
// - a read from $BFC4-$BFC7 or $BFCC-$BFCF sets bit 2 to 1,
// - a read from $BFD0-$BFD3 sets bits 0-1 to 00,
// - a read from $BFD4-$BFD7 sets bits 0-1 to 01,
// - a read from $BFD8-$BFDB sets bits 0-1 to 10,
// - a read from $BFDC-$BFDF sets bits 0-1 to 11,
// -----------------------------------------------------------
ITCM_CODE UBYTE SuperCart_GetByte256(UWORD addr)
{
    if (addr >= 0xBFC0)
    {
        uint8_t bank = SuperCart_bank;

        if (addr >= 0xBFE0)     bank = 7;                                       // $BFE0+: home bank
        else if (addr & 0x10)   bank = (bank & 0xFC) | ((addr >> 2) & 0x03);    // $BFD0-$BFDF: bits 0-1
        else                    bank = (bank & 0xFB) | (addr & 0x04);           // $BFC0-$BFCF: bit 2

        if (bank != SuperCart_bank)
        {
            SuperCart_bank = bank;
            SuperCart_bank_set(bank);
        }
    }

    return dGetByte(addr);
}

// -------------------------------------------------
// Access to $BFE0-BFFF resets to home bank 15.
// - a read from $BFC0-$BFC3 sets bits 2-3 to 00,
// - a read from $BFC4-$BFC7 sets bits 2-3 to 01,
// - a read from $BFC8-$BFCB sets bits 2-3 to 10,
// - a read from $BFCC-$BFCF sets bits 2-3 to 11,

// - a read from $BFD0-$BFD3 sets bits 0-1 to 00,
// - a read from $BFD4-$BFD7 sets bits 0-1 to 01,
// - a read from $BFD8-$BFDB sets bits 0-1 to 10,
// - a read from $BFDC-$BFDF sets bits 0-1 to 11,
// -------------------------------------------------
UBYTE SuperCart_GetByte512(UWORD addr)
{
    if (addr >= 0xBFC0)
    {
        uint8_t bank = SuperCart_bank;

        if (addr >= 0xBFE0)     bank = 15;                                      // $BFE0+: home bank
        else if (addr & 0x10)   bank = (bank & 0xFC) | ((addr >> 2) & 0x03);    // $BFD0-$BFDF: bits 0-1
        else                    bank = (bank & 0xF3) | (addr & 0x0C);           // $BFC0-$BFCF: bits 2-3

        if (bank != SuperCart_bank)
        {
            SuperCart_bank = bank;
            SuperCart_bank_set(bank);
        }
    }

    return dGetByte(addr);
}

int CART_Insert(const char *filename)
{
    FILE *fp;
    int len;

    /* remove currently inserted cart */
    CART_Remove();

    /* open file */
    fp = fopen(filename, "rb");
    if (fp == NULL) {
        return CART_CANT_OPEN;
    }
    /* check file length */
    len = Util_flen(fp);
    Util_rewind(fp);

    // This will enable the GO_banked() CPU driver which is optimized to handling bank switching
    if (len > 32*1024) bCartIsBanked = 1;
    else bCartIsBanked = 0;
    
    MEMORY_SetupMemoryMap();

    /* limit length of cart ... add 16 bytes to allow for possible .CAR header */
    if (len <= (CART_MAX_SIZE+16))
    {
        fread(cart_image, 1, 16, fp); // Possibly .CAR header
        
        uint8_t car_file_type = CART_NONE;
        if ((cart_image[0] == 'C') && (cart_image[1] == 'A') && (cart_image[2] == 'R') && (cart_image[3] == 'T'))
        {
            car_file_type = cart_image[7];
            fread(cart_image, 1, len-16, fp);
            len -= 16;
        }
        else // Not a .CAR so just read the rest of the binary
        { 
            fread(cart_image+16, 1, len-16, fp);
        }
        fclose(fp);

        // -----------------------------------------------------------------------
        // Go grab the CRC32 and see if we find it in our master table of games...
        // -----------------------------------------------------------------------
        myConfig.crc32 = getCRC32(cart_image, len);
        
        // ----------------------------------------------------------------------------
        // Try to find the configuration from the user-saved a5200.dat and if not
        // found, then try to locate the best defaults we can from our internal table.
        // ----------------------------------------------------------------------------
        if (FindConfig(myConfig.crc32) == 0)
        {
            short int idx=0;
            while (cart_table[idx].type != CART_NONE)
            {
                if (cart_table[idx].crc32 == myConfig.crc32)
                {
                    memcpy(&myConfig, &cart_table[idx], sizeof(myConfig));
                    
                    // The DSi never needs either as it has enough speed...
                    if (isDSiMode())
                    {
                        myConfig.border_boost = 0;
                        myConfig.frame_skip = 0;
                    }
                    break;
                }
                idx++;
            }
        }
       
        // If the user selected NONE/GUESS
        if (myConfig.type == CART_NONE)
        {
            if (car_file_type == CART_NONE) // Guess based on size...
            {
                short int len_kb = len >> 10; /* number of kilobytes */
                if (len_kb == 4)   myConfig.type = CART_5200_4;
                if (len_kb == 8)   myConfig.type = CART_5200_8;
                if (len_kb == 16)  myConfig.type = CART_5200_NS_16;  // This is the more popular of the 16K carts with homebrews (since we've got most every EE_16 covered in our table)
                if (len_kb == 32)  myConfig.type = CART_5200_32;
                if (len_kb == 40)  myConfig.type = CART_5200_40;
                if (len_kb == 64)  myConfig.type = CART_5200_64;
                if (len_kb == 128) myConfig.type = CART_5200_128;
                if (len_kb == 256) myConfig.type = CART_5200_256;
                if (len_kb == 512) myConfig.type = CART_5200_512;
            }
            else // Use the .CAR as the type
            {
                switch (car_file_type)
                {
                    case 4:  myConfig.type = CART_5200_32;    break;
                    case 6:  myConfig.type = CART_5200_NS_16; break;
                    case 7:  myConfig.type = CART_5200_40;    break;
                    case 16: myConfig.type = CART_5200_EE_16; break;
                    case 19: myConfig.type = CART_5200_4;     break;
                    case 20: myConfig.type = CART_5200_8;     break;
                    case 71: myConfig.type = CART_5200_64;    break;
                    case 72: myConfig.type = CART_5200_128;   break;
                    case 73: myConfig.type = CART_5200_256;   break;
                    case 74: myConfig.type = CART_5200_512;   break;
                }
            }
        }

        ANTIC_UpdateArtifacting();

        extern char bStarRaiders;
        if (myConfig.control == CTRL_SR) bStarRaiders=1; else bStarRaiders=0;
        restore_bottom_screen();

        if (myConfig.type != CART_NONE)
        {
            CART_Start();
            return 0;
        }
    }

    return CART_BAD_FORMAT;
}

void CART_Remove(void)
{
    myConfig.type = CART_NONE;
    dFillMem(0x0000, 0x00, 0xC000);     /* Fill memory - blank it out */

    for (int i=0x4000; i < 0xC000; i++)
    {
        readmap[i>>8] = MEM_GetByte;
        writemap[i>>8] = ROM_PutByte;
    }
    
    // Undo any special cart banking that might have occurred (BBSB or SuperCart64, etc)
    mem_map[0x4] = memory; mem_map[0x5] = memory; mem_map[0x6] = memory; mem_map[0x7] = memory;
    mem_map[0x8] = memory; mem_map[0x9] = memory; mem_map[0xA] = memory; mem_map[0xB] = memory;
}

void CART_Start(void)
{
    switch (myConfig.type)
    {
    case CART_5200_32:
        CopyROM(0x4000, 0xbfff, cart_image);
        break;
    case CART_5200_EE_16:
        CopyROM(0x4000, 0x5fff, cart_image);
        CopyROM(0x6000, 0x9fff, cart_image);
        CopyROM(0xa000, 0xbfff, cart_image + 0x2000);
        break;
    case CART_5200_NS_16:
        CopyROM(0x8000, 0xbfff, cart_image);
        break;
    case CART_5200_8:
        CopyROM(0x8000, 0x9fff, cart_image);
        CopyROM(0xa000, 0xbfff, cart_image);
        break;
    case CART_5200_4:
        CopyROM(0x8000, 0x8fff, cart_image);
        CopyROM(0x9000, 0x9fff, cart_image);
        CopyROM(0xa000, 0xafff, cart_image);
        CopyROM(0xb000, 0xbfff, cart_image);
        break;
    case CART_5200_40:
        CopyROM(0x8000, 0x9fff, cart_image + 0x8000);   // Fixed bank 8K
        CopyROM(0xa000, 0xbfff, cart_image + 0x8000);   // Fixed bank mirror
        bounty_bob_bank4_set(0);
        bounty_bob_bank5_set(1);
        readmap[0x4f] = BountyBob1_GetByte;
        readmap[0x5f] = BountyBob2_GetByte;
        writemap[0x4f] = BountyBob1_PutByte;
        writemap[0x5f] = BountyBob2_PutByte;
        break;
    case CART_5200_64:
        SuperCart_bank_set(1);
        memcpy(memory+0x4000, cart_image+0x8000, 0x8000);
        readmap[0xbf] = SuperCart_GetByte64;
        break;
    case CART_5200_64_SWAP: // Same as normal 5200_64 except this one will actually swap memory!
        memcpy(memory+0x4000, cart_image+0x8000, 0x8000);
        memcpy(shadow_bank, cart_image, 0x10000);  // Slightly faster to memcpy() from
        readmap[0xbf] = SuperCart_GetByte64_Swap;
        bCartIsBanked = 0; // Use the faster CPU driver...
        break;
    case CART_5200_128:
        SuperCart_bank = 3;
        SuperCart_bank_set(3);
        memcpy(memory+0x4000, cart_image+(3*0x8000), 0x8000);
        readmap[0xbf] = SuperCart_GetByte128;
        break;
    case CART_5200_256:
        SuperCart_bank = 7;
        SuperCart_bank_set(7);
        memcpy(memory+0x4000, cart_image+(7*0x8000), 0x8000);
        readmap[0xbf] = SuperCart_GetByte256;
        break;
    case CART_5200_512:
        SuperCart_bank = 15;
        SuperCart_bank_set(15);
        memcpy(memory+0x4000, cart_image+(15*0x8000), 0x8000);
        readmap[0xbf] = SuperCart_GetByte512;
        break;
    default:
        /* clear cartridge area so the 5200 will crash */
        dFillMem(0x4000, 0x00, 0x8000);
        break;
    }
}

