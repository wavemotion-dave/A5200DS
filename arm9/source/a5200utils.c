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
#include <nds.h>
#include <nds/fifomessages.h>

#include <stdio.h>
#include <fat.h>
#include <dirent.h>
#include <unistd.h>

#include "a5200utils.h"
#include "atari.h"
#include "cartridge.h"
#include "highscore.h"
#include "input.h"
#include "emu/pia.h"

#include "clickNoQuit_wav.h"
#include "bgBottom.h"
#include "bgStarRaiders.h"
#include "bgTop.h"
#include "bgFileSel.h"
#include "printf.h"

#include "altirra_5200_os.h"

#define WAITVBL swiWaitForVBlank();swiWaitForVBlank();swiWaitForVBlank();

FICA5200 a5200romlist[MAX_FILES];  
unsigned int counta5200=0, countfiles=0, ucFicAct=0;
int gTotalAtariFrames = 0;
int bg0, bg1, bg0b, bg1b, bg2, bg3;
unsigned short int etatEmu;
int atari_frames=0;        
uint8_t  unMuteSoon = 0;

char padKey[]   = {AKEY_5200_0,AKEY_5200_1,AKEY_5200_2,AKEY_5200_3,AKEY_5200_4,AKEY_5200_5,AKEY_5200_6,AKEY_5200_7,AKEY_5200_8,AKEY_5200_9,AKEY_5200_HASH,AKEY_5200_ASTERISK};
char padKeySR[] = {AKEY_5200_1,AKEY_5200_2,AKEY_5200_3,AKEY_5200_4,AKEY_5200_5,AKEY_5200_6,AKEY_5200_7,AKEY_5200_8,AKEY_5200_9,AKEY_5200_ASTERISK,AKEY_5200_0,AKEY_5200_HASH};

#define  cxBG (myConfig.offset_x<<8)
#define  cyBG (myConfig.offset_y<<8)
#define  xdxBG (((320 / myConfig.scale_x) << 8) | (320 % myConfig.scale_x))
#define  ydyBG (((256 / myConfig.scale_y) << 8) | (256 % myConfig.scale_y))
  
unsigned char sound_buffer[16] __attribute__ ((aligned (4))) = {0}; // Never fast memory as it's shared with ARM7
uint16_t* aptr __attribute__((section(".dtcm"))) = (uint16_t*) ((uint32_t)&sound_buffer[0] + 0xA000000); 
uint16_t* bptr __attribute__((section(".dtcm"))) = (uint16_t*) ((uint32_t)&sound_buffer[2] + 0xA000000);

static int last_key_code = 0x00;
static UWORD keys_dampen = 0;
char bStarRaiders=0;
char lcd_swap_counter = 0;
extern volatile int ds_vblank_count;

uint16_t myPokeyBufIdx            __attribute__((section(".dtcm"))) = 0;

#define MAX_DEBUG 16
ULONG debug[MAX_DEBUG]={0};
char DEBUG_DUMP = 0;

static void DumpDebugData(void)
{
    if (DEBUG_DUMP)
    {
        char dbgbuf[40];
        sprintf(dbgbuf, "Cart.crc32:      %08X", myConfig.crc32);         dsPrintValue(1,0,0, dbgbuf);
        sprintf(dbgbuf, "Cart.offset_x:   %03d", myConfig.offset_x);      dsPrintValue(1,2,0, dbgbuf);
        sprintf(dbgbuf, "Cart.offset_y:   %03d", myConfig.offset_y);      dsPrintValue(1,3,0, dbgbuf);
        sprintf(dbgbuf, "Cart.scale_x:    %03d", myConfig.scale_x);       dsPrintValue(1,4,0, dbgbuf);
        sprintf(dbgbuf, "Cart.scale_y:    %03d", myConfig.scale_y);       dsPrintValue(1,5,0, dbgbuf);

        for (int i=0; i<MAX_DEBUG; i++)
        {
            sprintf(dbgbuf, "%02d: %-9d %08X", i, debug[i], debug[i]);
            dsPrintValue(0,7+i,0, dbgbuf);
        }
    }
}

extern unsigned char pokey_buffer[];
extern uint16_t pokeyBufIdx;
extern void PokeyClearBuffer(void);

void SetMute(uint8_t mute)
{
    if (mute)
    {
        irqDisable(IRQ_TIMER2);
        *aptr = *bptr;
    } 
    else // Unmute
    {
        irqEnable(IRQ_TIMER2);
    }
}

void VsoundClear(void)
{
    PokeyClearBuffer();
    myPokeyBufIdx = pokeyBufIdx = 0;
}

// For the DS we need to process 2 samples per interrupt for max speed...
ITCM_CODE void VsoundHandler(void) 
{
  if (myPokeyBufIdx != pokeyBufIdx)
  {
      *aptr = pokey_buffer[myPokeyBufIdx] << 8;
      myPokeyBufIdx = (myPokeyBufIdx+1) & (SNDLENGTH-1);
      if (myPokeyBufIdx != pokeyBufIdx)
      {
          *bptr = pokey_buffer[myPokeyBufIdx] << 8;
          myPokeyBufIdx = (myPokeyBufIdx+1) & (SNDLENGTH-1);
      } else *bptr = *aptr;
  }
}

ITCM_CODE void VsoundHandlerDSi(void) 
{
  // If there is a fresh sample... 
  if (myPokeyBufIdx != pokeyBufIdx)
  {
      *aptr = *bptr = pokey_buffer[myPokeyBufIdx] << 8;
      myPokeyBufIdx = (myPokeyBufIdx+1) & (SNDLENGTH-1);
  }
}


volatile int ds_vblank_count __attribute__((section(".dtcm"))) = 0;
ITCM_CODE void irqVCount(void)
{
    ds_vblank_count++; // This is our key to DS 'True Sync' at 60Hz.
}

void restore_bottom_screen(void)
{
    if (bStarRaiders)
    {
      decompress(bgStarRaidersTiles, bgGetGfxPtr(bg0b), LZ77Vram);
      decompress(bgStarRaidersMap, (void*) bgGetMapPtr(bg0b), LZ77Vram);
      dmaCopy((void *) bgStarRaidersPal,(uint16_t*) BG_PALETTE_SUB,256*2);
      unsigned short dmaVal = *(bgGetMapPtr(bg1b) +31*32);
      dmaFillWords(dmaVal | (dmaVal<<16),(void*) bgGetMapPtr(bg1b),32*24*2);
    }
    else
    {
      decompress(bgBottomTiles, bgGetGfxPtr(bg0b), LZ77Vram);
      decompress(bgBottomMap, (void*) bgGetMapPtr(bg0b), LZ77Vram);
      dmaCopy((void *) bgBottomPal,(uint16_t*) BG_PALETTE_SUB,256*2);
      unsigned short dmaVal = *(bgGetMapPtr(bg1b) +31*32);
      dmaFillWords(dmaVal | (dmaVal<<16),(void*) bgGetMapPtr(bg1b),32*24*2);
    }
}

// Color fading effect
void FadeToColor(unsigned char ucSens, unsigned short ucBG, unsigned char ucScr, unsigned char valEnd, unsigned char uWait) {
  unsigned short ucFade;
  unsigned char ucBcl;

  // Fade-out (towards black)
  if (ucScr & 0x01) REG_BLDCNT=ucBG;
  if (ucScr & 0x02) REG_BLDCNT_SUB=ucBG;
  if (ucSens == 1) {
    for(ucFade=0;ucFade<valEnd;ucFade++) {
      if (ucScr & 0x01) REG_BLDY=ucFade;
      if (ucScr & 0x02) REG_BLDY_SUB=ucFade;
      for (ucBcl=0;ucBcl<uWait;ucBcl++) {
        swiWaitForVBlank();
      }
    }
  }
  else {
    for(ucFade=16;ucFade>valEnd;ucFade--) {
      if (ucScr & 0x01) REG_BLDY=ucFade;
      if (ucScr & 0x02) REG_BLDY_SUB=ucFade;
      for (ucBcl=0;ucBcl<uWait;ucBcl++) {
        swiWaitForVBlank();
      }
    }
  }
}

UWORD sIndex                __attribute__((section(".dtcm"))) = 0;
UBYTE dampen_slide_y        __attribute__((section(".dtcm"))) = 0;
short int screen_slide_y    __attribute__((section(".dtcm"))) = 0;

ITCM_CODE void vblankIntr() 
{
    REG_BG2PA = xdxBG; 
    REG_BG2PD = ydyBG; 
    REG_BG2X = cxBG; 

    if (++sIndex & 1)
    {
        // Slight jitter to help with X-screen scaling...
        REG_BG2Y = cyBG+0x40 + (screen_slide_y<<8);
        if (dampen_slide_y == 0)
        {
            if (screen_slide_y < 0) screen_slide_y++;
            else if (screen_slide_y > 0) screen_slide_y--;
        } else dampen_slide_y--;
    }    
    else
    {
        REG_BG2Y = cyBG + (screen_slide_y<<8);
    }
}

void dsInitScreenMain(void) 
{
    // Init vbl and hbl func
    SetYtrigger(isDSiMode() ? 128:100); //trigger 64 lines before vsync (or 92 lines before for older DS hardware)
    irqSet(IRQ_VCOUNT, irqVCount);
    irqSet(IRQ_VBLANK, vblankIntr);
    irqEnable(IRQ_VBLANK | IRQ_VCOUNT);
    vramSetBankB(VRAM_B_LCD);                 // Not using this for video but faster RAM always useful!  128K Mapped at 0x06820000
    vramSetBankD(VRAM_D_LCD );                // Not using this for video but faster RAM always useful!  128K Mapped at 0x06860000
    vramSetBankE(VRAM_E_LCD );                // Not using this for video but faster RAM always useful!   64K Mapped at 0x06880000
    vramSetBankF(VRAM_F_LCD );                // Not using this for video but faster RAM always useful!   16K Mapped at 0x06890000
    vramSetBankG(VRAM_G_LCD );                // Not using this for video but faster RAM always useful!   16K Mapped at 0x06894000
    vramSetBankH(VRAM_H_LCD );                // Not using this for video but faster RAM always useful!   32K Mapped at 0x06898000
    vramSetBankI(VRAM_I_LCD );                // Not using this for video but faster RAM always useful!   16K Mapped at 0x068A0000 (using for grafp_lookup[] table)
}

void dsInitTimer(void) 
{
    TIMER0_DATA=0;
    TIMER0_CR=TIMER_ENABLE|TIMER_DIV_1024; 
}

void dsShowScreenEmu(void) 
{
  // Change vram
  videoSetMode(MODE_5_2D | DISPLAY_BG2_ACTIVE);
  vramSetBankA(VRAM_A_MAIN_BG_0x06000000);
  bg2 = bgInit(2, BgType_Bmp8, BgSize_B8_512x512, 0,0);

  REG_BG2PB = 0;
  REG_BG2PC = 0;

  REG_BG2X = cxBG; 
  REG_BG2Y = cyBG; 
  REG_BG2PA = xdxBG; 
  REG_BG2PD = ydyBG; 
    
  REG_BLDCNT=0; REG_BLDCNT_SUB=0; REG_BLDY=0; REG_BLDY_SUB=0;
}

void dsShowScreenMain(void) {
  // Init BG mode for 16 bits colors
  videoSetMode(MODE_0_2D | DISPLAY_BG0_ACTIVE );
  videoSetModeSub(MODE_0_2D | DISPLAY_BG0_ACTIVE | DISPLAY_BG1_ACTIVE);
  vramSetBankA(VRAM_A_MAIN_BG); vramSetBankC(VRAM_C_SUB_BG);
  bg0 = bgInit(0, BgType_Text8bpp, BgSize_T_256x256, 31,0);
  bg0b = bgInitSub(0, BgType_Text8bpp, BgSize_T_256x256, 31,0);
  bg1b = bgInitSub(1, BgType_Text8bpp, BgSize_T_256x256, 30,0);
  bgSetPriority(bg0b,1);bgSetPriority(bg1b,0);

  decompress(bgTopTiles, bgGetGfxPtr(bg0), LZ77Vram);
  decompress(bgTopMap, (void*) bgGetMapPtr(bg0), LZ77Vram);
  dmaCopy((void *) bgTopPal,(uint16_t*) BG_PALETTE,256*2);

  restore_bottom_screen();

  REG_BLDCNT=0; REG_BLDCNT_SUB=0; REG_BLDY=0; REG_BLDY_SUB=0;
  
  swiWaitForVBlank();
}

void dsFreeEmu(void) {
  // Stop timer of sound
  TIMER2_CR=0; irqDisable(IRQ_TIMER2); 
}

#define PALETTE_SIZE 768

byte palette_data[PALETTE_SIZE] = {  // NTSC_LUM1_HOT 5200 from Trebor 
  0x00, 0x00, 0x00, 0x1A, 0x1A, 0x1A, 0x2C, 0x2C, 0x2C, 0x3C, 0x3C, 0x3C, 0x4B, 0x4B, 0x4B, 0x59, 0x59, 0x59, 0x66, 0x66, 0x66, 0x73, 0x73, 0x73, 0x7F, 0x7F, 0x7F, 0x8B, 0x8B, 0x8B, 0x97, 0x97, 0x97, 0xA3, 0xA3, 0xA3, 0xAE, 0xAE, 0xAE, 0xB9,
  0xB9, 0xB9, 0xC4, 0xC4, 0xC4, 0xCE, 0xCE, 0xCE, 0x27, 0x15, 0x00, 0x37, 0x28, 0x00, 0x46, 0x38, 0x00, 0x54, 0x47, 0x00, 0x62, 0x55, 0x00, 0x6F, 0x63, 0x00, 0x7C, 0x70, 0x00, 0x88, 0x7C, 0x00, 0x94, 0x88, 0x00, 0x9F, 0x94, 0x07, 0xAA, 0xA0,
  0x1D, 0xB6, 0xAB, 0x2F, 0xC0, 0xB6, 0x3F, 0xCB, 0xC1, 0x4D, 0xD6, 0xCC, 0x5B, 0xE0, 0xD6, 0x68, 0x46, 0x00, 0x00, 0x54, 0x0A, 0x00, 0x62, 0x1F, 0x00, 0x6F, 0x31, 0x00, 0x7B, 0x40, 0x00, 0x87, 0x4F, 0x00, 0x93, 0x5D, 0x00, 0x9F, 0x6A, 0x00,
  0xAA, 0x76, 0x07, 0xB5, 0x83, 0x1D, 0xC0, 0x8F, 0x2F, 0xCB, 0x9A, 0x3F, 0xD5, 0xA6, 0x4D, 0xE0, 0xB1, 0x5B, 0xEA, 0xBC, 0x69, 0xF4, 0xC7, 0x75, 0x56, 0x00, 0x00, 0x63, 0x00, 0x00, 0x70, 0x00, 0x00, 0x7D, 0x1A, 0x00, 0x89, 0x2C, 0x00, 0x95,
  0x3C, 0x00, 0xA0, 0x4B, 0x1A, 0xAC, 0x59, 0x2C, 0xB7, 0x66, 0x3C, 0xC2, 0x73, 0x4B, 0xCC, 0x7F, 0x59, 0xD7, 0x8B, 0x66, 0xE1, 0x97, 0x73, 0xEB, 0xA3, 0x7F, 0xF6, 0xAE, 0x8B, 0xFF, 0xB9, 0x97, 0x56, 0x00, 0x00, 0x64, 0x00, 0x00, 0x71, 0x00,
  0x19, 0x7D, 0x06, 0x2B, 0x89, 0x1D, 0x3B, 0x95, 0x2E, 0x4A, 0xA1, 0x3E, 0x58, 0xAC, 0x4D, 0x65, 0xB7, 0x5B, 0x72, 0xC2, 0x68, 0x7F, 0xCD, 0x75, 0x8B, 0xD7, 0x81, 0x97, 0xE1, 0x8D, 0xA2, 0xEC, 0x99, 0xAD, 0xF6, 0xA4, 0xB8, 0xFF, 0xB0, 0xC3,
  0x47, 0x00, 0x3E, 0x55, 0x00, 0x4D, 0x63, 0x00, 0x5B, 0x70, 0x00, 0x68, 0x7C, 0x19, 0x75, 0x88, 0x2B, 0x81, 0x94, 0x3B, 0x8D, 0xA0, 0x4A, 0x99, 0xAB, 0x58, 0xA4, 0xB6, 0x66, 0xB0, 0xC1, 0x73, 0xBB, 0xCC, 0x7F, 0xC5, 0xD6, 0x8B, 0xD0, 0xE1,
  0x97, 0xDB, 0xEB, 0xA2, 0xE5, 0xF5, 0xAE, 0xEF, 0x28, 0x00, 0x6E, 0x39, 0x00, 0x7B, 0x48, 0x00, 0x87, 0x56, 0x0F, 0x93, 0x63, 0x23, 0x9E, 0x70, 0x34, 0xAA, 0x7D, 0x43, 0xB5, 0x89, 0x52, 0xC0, 0x95, 0x5F, 0xCA, 0xA0, 0x6C, 0xD5, 0xAC, 0x79,
  0xDF, 0xB7, 0x85, 0xEA, 0xC2, 0x91, 0xF4, 0xCC, 0x9D, 0xFE, 0xD7, 0xA8, 0xFF, 0xE1, 0xB3, 0xFF, 0x00, 0x00, 0x86, 0x0E, 0x00, 0x92, 0x22, 0x11, 0x9E, 0x33, 0x25, 0xA9, 0x43, 0x35, 0xB4, 0x51, 0x45, 0xBF, 0x5F, 0x53, 0xCA, 0x6C, 0x60, 0xD5,
  0x79, 0x6E, 0xDF, 0x85, 0x7A, 0xE9, 0x91, 0x86, 0xF3, 0x9C, 0x92, 0xFD, 0xA8, 0x9E, 0xFF, 0xB3, 0xA9, 0xFF, 0xBE, 0xB4, 0xFF, 0xC9, 0xBF, 0xFF, 0x00, 0x00, 0x86, 0x00, 0x1A, 0x92, 0x00, 0x2C, 0x9E, 0x08, 0x3C, 0xA9, 0x1E, 0x4B, 0xB4, 0x30,
  0x59, 0xBF, 0x3F, 0x66, 0xCA, 0x4E, 0x73, 0xD4, 0x5C, 0x7F, 0xDF, 0x69, 0x8B, 0xE9, 0x76, 0x97, 0xF3, 0x82, 0xA3, 0xFD, 0x8E, 0xAE, 0xFF, 0x9A, 0xB9, 0xFF, 0xA5, 0xC4, 0xFF, 0xB0, 0xCE, 0xFF, 0x00, 0x22, 0x6D, 0x00, 0x33, 0x7A, 0x00, 0x42,
  0x86, 0x00, 0x51, 0x92, 0x00, 0x5E, 0x9E, 0x12, 0x6B, 0xA9, 0x26, 0x78, 0xB4, 0x36, 0x84, 0xBF, 0x45, 0x90, 0xCA, 0x54, 0x9C, 0xD4, 0x61, 0xA7, 0xDF, 0x6E, 0xB3, 0xE9, 0x7B, 0xBD, 0xF3, 0x87, 0xC8, 0xFD, 0x93, 0xD3, 0xFF, 0x9E, 0xDD, 0xFF,
  0x00, 0x34, 0x3D, 0x00, 0x44, 0x4C, 0x00, 0x52, 0x5A, 0x00, 0x60, 0x67, 0x00, 0x6D, 0x74, 0x03, 0x79, 0x80, 0x1B, 0x85, 0x8C, 0x2D, 0x91, 0x98, 0x3D, 0x9D, 0xA4, 0x4B, 0xA8, 0xAF, 0x59, 0xB4, 0xBA, 0x67, 0xBE, 0xC5, 0x74, 0xC9, 0xCF, 0x80,
  0xD4, 0xDA, 0x8C, 0xDE, 0xE4, 0x98, 0xE9, 0xEE, 0x00, 0x3C, 0x00, 0x00, 0x4B, 0x00, 0x00, 0x59, 0x17, 0x00, 0x66, 0x2A, 0x00, 0x73, 0x3A, 0x11, 0x80, 0x49, 0x25, 0x8C, 0x57, 0x36, 0x97, 0x64, 0x45, 0xA3, 0x71, 0x53, 0xAE, 0x7E, 0x61, 0xB9,
  0x8A, 0x6E, 0xC4, 0x96, 0x7A, 0xCF, 0xA1, 0x87, 0xD9, 0xAD, 0x93, 0xE4, 0xB8, 0x9E, 0xEE, 0xC2, 0x00, 0x3A, 0x00, 0x00, 0x48, 0x00, 0x00, 0x57, 0x00, 0x06, 0x64, 0x00, 0x1D, 0x71, 0x00, 0x2F, 0x7D, 0x00, 0x3E, 0x8A, 0x18, 0x4D, 0x95, 0x2B,
  0x5B, 0xA1, 0x3B, 0x68, 0xAC, 0x4A, 0x75, 0xB7, 0x58, 0x81, 0xC2, 0x65, 0x8D, 0xCD, 0x72, 0x99, 0xD7, 0x7E, 0xA5, 0xE2, 0x8B, 0xB0, 0xEC, 0x96, 0x00, 0x2C, 0x00, 0x0C, 0x3C, 0x00, 0x21, 0x4B, 0x00, 0x32, 0x59, 0x00, 0x42, 0x66, 0x00, 0x50,
  0x73, 0x00, 0x5E, 0x7F, 0x00, 0x6B, 0x8C, 0x00, 0x78, 0x97, 0x06, 0x84, 0xA3, 0x1D, 0x90, 0xAE, 0x2E, 0x9C, 0xB9, 0x3E, 0xA7, 0xC4, 0x4D, 0xB2, 0xCF, 0x5B, 0xBD, 0xD9, 0x68, 0xC8, 0xE3, 0x75, 0x27, 0x14, 0x00, 0x38, 0x27, 0x00, 0x47, 0x38,
  0x00, 0x55, 0x47, 0x00, 0x63, 0x55, 0x00, 0x70, 0x62, 0x00, 0x7C, 0x6F, 0x00, 0x88, 0x7C, 0x00, 0x94, 0x88, 0x00, 0xA0, 0x94, 0x07, 0xAB, 0x9F, 0x1D, 0xB6, 0xAB, 0x2F, 0xC1, 0xB6, 0x3F, 0xCC, 0xC1, 0x4D, 0xD6, 0xCB, 0x5B, 0xE1, 0xD6, 0x68,
  0x46, 0x00, 0x00, 0x54, 0x09, 0x00, 0x62, 0x1F, 0x00, 0x6F, 0x30, 0x00, 0x7C, 0x40, 0x00, 0x88, 0x4E, 0x00, 0x94, 0x5C, 0x00, 0x9F, 0x69, 0x00, 0xAA, 0x76, 0x08, 0xB6, 0x82, 0x1E, 0xC0, 0x8E, 0x30, 0xCB, 0x9A, 0x3F, 0xD6, 0xA6, 0x4E, 0xE0,
  0xB1, 0x5C, 0xEA, 0xBC, 0x69, 0xF5, 0xC7, 0x76
};

char filetmp[256];
  
char *bios_filename     = "5200.rom";
char *bios_filename_alt = "a5200.rom";
int load_os(void) 
{
  FILE *romfile = fopen(bios_filename, "rb");
    
  if (romfile == NULL)
  {
      sprintf(filetmp, "/roms/bios/%s", bios_filename);
      romfile = fopen(filetmp, "rb");
  }
    
  if (romfile == NULL)
  {
      sprintf(filetmp, "/data/bios/%s", bios_filename);
      romfile = fopen(filetmp, "rb");
  }

  if (romfile == NULL)
  {
      romfile = fopen(bios_filename_alt, "rb");
  }
  
  if (romfile == NULL)
  {
      sprintf(filetmp, "/roms/bios/%s", bios_filename_alt);
      romfile = fopen(filetmp, "rb");
  }
    
  if (romfile == NULL)
  {
      sprintf(filetmp, "/data/bios/%s", bios_filename_alt);
      romfile = fopen(filetmp, "rb");
  }
      
  if (romfile == NULL)
  {
     memcpy(atari_os, ROM_altirra_5200_os, 0x800);    // No 5200.rom found... use open source Altirra OS instead
  }
  else
  {
    fread(atari_os, 0x800, 1, romfile);
    fclose(romfile);  
  }
  
    return 0;
} /* end load_os */

static uint8_t bFirstTimeLoad = 1;
void dsLoadGame(char *filename) 
{
    // Initialize the virtual console emulation 
    dsShowScreenEmu();

    // load card game if ok
    if (Atari800_OpenFile(filename, true, 1, true) != AFILE_ERROR) 
    {   
      INPUT_Initialise();
        
      // Init palette
      for(uint16_t index = 0; index < 256; index++) {
        unsigned short r = palette_data[(index * 3) + 0];
        unsigned short g = palette_data[(index * 3) + 1];
        unsigned short b = palette_data[(index * 3) + 2];
        BG_PALETTE[index] = RGB8(r, g, b);
      }
      
      if (bFirstTimeLoad)
      {
          bFirstTimeLoad = 0;
          SetMute(1);
          //*aptr = *bptr = 99;
          TIMER2_CR = 0;
          if (isDSiMode())
          {
              TIMER2_DATA = TIMER_FREQ(SOUND_FREQ+20);  // keep this a little faster than our Pokey sound generation 
              irqSet(IRQ_TIMER2, VsoundHandlerDSi);
          }
          else // Older DS uses lower sound quality
          {
              TIMER2_DATA = TIMER_FREQ((SOUND_FREQ/2)+10);  // keep this a little faster than our Pokey sound generation 
              irqSet(IRQ_TIMER2, VsoundHandler);
          }
          TIMER2_CR = TIMER_DIV_1 | TIMER_IRQ_REQ | TIMER_ENABLE;
          irqEnable(IRQ_TIMER2);
      }
        
      TIMER0_CR=0;
      TIMER0_DATA=0;
      TIMER0_CR=TIMER_ENABLE|TIMER_DIV_1024;
      atari_frames=0;        
    }
    else
    {
        dsPrintValue(0,2,0, "UNABLE TO LOAD GAME!!");
    }
}

unsigned int dsReadPad(void) {
    unsigned short int keys_pressed, ret_keys_pressed;

    do {
        keys_pressed = keysCurrent();
    } while ((keys_pressed & (KEY_LEFT | KEY_RIGHT | KEY_DOWN | KEY_UP | KEY_A | KEY_B | KEY_L | KEY_R))!=0);

    do {
        keys_pressed = keysCurrent();
    } while ((keys_pressed & (KEY_LEFT | KEY_RIGHT | KEY_DOWN | KEY_UP | KEY_A | KEY_B | KEY_L | KEY_R))==0);
    ret_keys_pressed = keys_pressed;

    do {
        keys_pressed = keysCurrent();
    } while ((keys_pressed & (KEY_LEFT | KEY_RIGHT | KEY_DOWN | KEY_UP | KEY_A | KEY_B | KEY_L | KEY_R))!=0);

    return ret_keys_pressed;
}

bool dsWaitOnQuit(void) {
  char bRet=false, bDone=false;
  unsigned int keys_pressed;
  char posdeb=0;
  static char szName[32];
  
  decompress(bgFileSelTiles, bgGetGfxPtr(bg0b), LZ77Vram);
  decompress(bgFileSelMap, (void*) bgGetMapPtr(bg0b), LZ77Vram);
  dmaCopy((void *) bgFileSelPal,(uint16_t*) BG_PALETTE_SUB,256*2);
  unsigned short dmaVal = *(bgGetMapPtr(bg1b) +31*32);
  dmaFillWords(dmaVal | (dmaVal<<16),(void*) bgGetMapPtr(bg1b),32*24*2);
  
  strcpy(szName,"Quit A5200DS ?");
  dsPrintValue(4,2,0,szName);
  sprintf(szName,"%s","A TO CONFIRM, B TO GO BACK");
  dsPrintValue(16-strlen(szName)/2,23,0,szName);
      
  while(!bDone) {
    strcpy(szName,"          YES          ");
    dsPrintValue(5,10+0,(posdeb == 0 ? 1 :  0),szName);
    strcpy(szName,"          NO           ");
    dsPrintValue(5,14+1,(posdeb == 2 ? 1 :  0),szName);
    swiWaitForVBlank();
  
    // Check pad
    keys_pressed=dsReadPad();
    if (keys_pressed & KEY_UP) {
      if (posdeb) posdeb-=2;
    }
    if (keys_pressed & KEY_DOWN) {
      if (posdeb<1) posdeb+=2;
    }
    if (keys_pressed & KEY_A) {
      bRet = (posdeb ? false : true);
      bDone = true;
    }
    if (keys_pressed & KEY_B) {
      bDone = true;
    }
  }

  restore_bottom_screen();

  return bRet;
}


#define CRC32_POLY 0x04C11DB7

const uint32_t crc32_table[256] = {
    0x00000000, 0x77073096, 0xEE0E612C, 0x990951BA, 0x076DC419, 0x706AF48F, 0xE963A535, 0x9E6495A3,  //   0 [0x00 .. 0x07]
    0x0EDB8832, 0x79DCB8A4, 0xE0D5E91E, 0x97D2D988, 0x09B64C2B, 0x7EB17CBD, 0xE7B82D07, 0x90BF1D91,  //   8 [0x08 .. 0x0F]
    0x1DB71064, 0x6AB020F2, 0xF3B97148, 0x84BE41DE, 0x1ADAD47D, 0x6DDDE4EB, 0xF4D4B551, 0x83D385C7,  //  16 [0x10 .. 0x17]
    0x136C9856, 0x646BA8C0, 0xFD62F97A, 0x8A65C9EC, 0x14015C4F, 0x63066CD9, 0xFA0F3D63, 0x8D080DF5,  //  24 [0x18 .. 0x1F]
    0x3B6E20C8, 0x4C69105E, 0xD56041E4, 0xA2677172, 0x3C03E4D1, 0x4B04D447, 0xD20D85FD, 0xA50AB56B,  //  32 [0x20 .. 0x27]
    0x35B5A8FA, 0x42B2986C, 0xDBBBC9D6, 0xACBCF940, 0x32D86CE3, 0x45DF5C75, 0xDCD60DCF, 0xABD13D59,  //  40 [0x28 .. 0x2F]
    0x26D930AC, 0x51DE003A, 0xC8D75180, 0xBFD06116, 0x21B4F4B5, 0x56B3C423, 0xCFBA9599, 0xB8BDA50F,  //  48 [0x30 .. 0x37]
    0x2802B89E, 0x5F058808, 0xC60CD9B2, 0xB10BE924, 0x2F6F7C87, 0x58684C11, 0xC1611DAB, 0xB6662D3D,  //  56 [0x38 .. 0x3F]
    0x76DC4190, 0x01DB7106, 0x98D220BC, 0xEFD5102A, 0x71B18589, 0x06B6B51F, 0x9FBFE4A5, 0xE8B8D433,  //  64 [0x40 .. 0x47]
    0x7807C9A2, 0x0F00F934, 0x9609A88E, 0xE10E9818, 0x7F6A0DBB, 0x086D3D2D, 0x91646C97, 0xE6635C01,  //  72 [0x48 .. 0x4F]
    0x6B6B51F4, 0x1C6C6162, 0x856530D8, 0xF262004E, 0x6C0695ED, 0x1B01A57B, 0x8208F4C1, 0xF50FC457,  //  80 [0x50 .. 0x57]
    0x65B0D9C6, 0x12B7E950, 0x8BBEB8EA, 0xFCB9887C, 0x62DD1DDF, 0x15DA2D49, 0x8CD37CF3, 0xFBD44C65,  //  88 [0x58 .. 0x5F]
    0x4DB26158, 0x3AB551CE, 0xA3BC0074, 0xD4BB30E2, 0x4ADFA541, 0x3DD895D7, 0xA4D1C46D, 0xD3D6F4FB,  //  96 [0x60 .. 0x67]
    0x4369E96A, 0x346ED9FC, 0xAD678846, 0xDA60B8D0, 0x44042D73, 0x33031DE5, 0xAA0A4C5F, 0xDD0D7CC9,  // 104 [0x68 .. 0x6F]
    0x5005713C, 0x270241AA, 0xBE0B1010, 0xC90C2086, 0x5768B525, 0x206F85B3, 0xB966D409, 0xCE61E49F,  // 112 [0x70 .. 0x77]
    0x5EDEF90E, 0x29D9C998, 0xB0D09822, 0xC7D7A8B4, 0x59B33D17, 0x2EB40D81, 0xB7BD5C3B, 0xC0BA6CAD,  // 120 [0x78 .. 0x7F]
    0xEDB88320, 0x9ABFB3B6, 0x03B6E20C, 0x74B1D29A, 0xEAD54739, 0x9DD277AF, 0x04DB2615, 0x73DC1683,  // 128 [0x80 .. 0x87]
    0xE3630B12, 0x94643B84, 0x0D6D6A3E, 0x7A6A5AA8, 0xE40ECF0B, 0x9309FF9D, 0x0A00AE27, 0x7D079EB1,  // 136 [0x88 .. 0x8F]
    0xF00F9344, 0x8708A3D2, 0x1E01F268, 0x6906C2FE, 0xF762575D, 0x806567CB, 0x196C3671, 0x6E6B06E7,  // 144 [0x90 .. 0x97]
    0xFED41B76, 0x89D32BE0, 0x10DA7A5A, 0x67DD4ACC, 0xF9B9DF6F, 0x8EBEEFF9, 0x17B7BE43, 0x60B08ED5,  // 152 [0x98 .. 0x9F]
    0xD6D6A3E8, 0xA1D1937E, 0x38D8C2C4, 0x4FDFF252, 0xD1BB67F1, 0xA6BC5767, 0x3FB506DD, 0x48B2364B,  // 160 [0xA0 .. 0xA7]
    0xD80D2BDA, 0xAF0A1B4C, 0x36034AF6, 0x41047A60, 0xDF60EFC3, 0xA867DF55, 0x316E8EEF, 0x4669BE79,  // 168 [0xA8 .. 0xAF]
    0xCB61B38C, 0xBC66831A, 0x256FD2A0, 0x5268E236, 0xCC0C7795, 0xBB0B4703, 0x220216B9, 0x5505262F,  // 176 [0xB0 .. 0xB7]
    0xC5BA3BBE, 0xB2BD0B28, 0x2BB45A92, 0x5CB36A04, 0xC2D7FFA7, 0xB5D0CF31, 0x2CD99E8B, 0x5BDEAE1D,  // 184 [0xB8 .. 0xBF]
    0x9B64C2B0, 0xEC63F226, 0x756AA39C, 0x026D930A, 0x9C0906A9, 0xEB0E363F, 0x72076785, 0x05005713,  // 192 [0xC0 .. 0xC7]
    0x95BF4A82, 0xE2B87A14, 0x7BB12BAE, 0x0CB61B38, 0x92D28E9B, 0xE5D5BE0D, 0x7CDCEFB7, 0x0BDBDF21,  // 200 [0xC8 .. 0xCF]
    0x86D3D2D4, 0xF1D4E242, 0x68DDB3F8, 0x1FDA836E, 0x81BE16CD, 0xF6B9265B, 0x6FB077E1, 0x18B74777,  // 208 [0xD0 .. 0xD7]
    0x88085AE6, 0xFF0F6A70, 0x66063BCA, 0x11010B5C, 0x8F659EFF, 0xF862AE69, 0x616BFFD3, 0x166CCF45,  // 216 [0xD8 .. 0xDF]
    0xA00AE278, 0xD70DD2EE, 0x4E048354, 0x3903B3C2, 0xA7672661, 0xD06016F7, 0x4969474D, 0x3E6E77DB,  // 224 [0xE0 .. 0xE7]
    0xAED16A4A, 0xD9D65ADC, 0x40DF0B66, 0x37D83BF0, 0xA9BCAE53, 0xDEBB9EC5, 0x47B2CF7F, 0x30B5FFE9,  // 232 [0xE8 .. 0xEF]
    0xBDBDF21C, 0xCABAC28A, 0x53B39330, 0x24B4A3A6, 0xBAD03605, 0xCDD70693, 0x54DE5729, 0x23D967BF,  // 240 [0xF0 .. 0xF7]
    0xB3667A2E, 0xC4614AB8, 0x5D681B02, 0x2A6F2B94, 0xB40BBE37, 0xC30C8EA1, 0x5A05DF1B, 0x2D02EF8D,  // 248 [0xF8 .. 0xFF]
};

// --------------------------------------------------
// Compute the CRC of a memory buffer of any size...
// --------------------------------------------------
uint32_t getCRC32(uint8_t *buf, int size)
{
    uint32_t crc = 0xFFFFFFFF;

    for (int i=0; i < size; i++)
    {
        crc = (crc >> 8) ^ crc32_table[(crc & 0xFF) ^ (uint8_t)buf[i]];
    }

    return ~crc;
}

#define MAX_FAVS  1024

typedef struct
{
  uint32_t   name_hash;  // Repurpose the lower bit for love vs like
} Favorites_t;

Favorites_t myFavs[MAX_FAVS]; // Total of 4K of space with 32 bit hash

// --------------------------------------------------------------
// Provide an array of filename hashes to store game "Favorites"
// --------------------------------------------------------------
void LoadFavorites(void)
{
    memset(myFavs, 0x00, sizeof(myFavs));
    FILE *fp = fopen("/data/a5200ds.fav", "rb");
    if (fp)
    {
        fread(&myFavs, sizeof(myFavs), 1, fp);
        fclose(fp);
    }
}

void SaveFavorites(void)
{
    // --------------------------------------------------
    // Now save the favorites file out o the SD card...
    // --------------------------------------------------
    DIR* dir = opendir("/data");
    if (dir)
    {
        closedir(dir);  // directory exists.
    }
    else
    {
        mkdir("/data", 0777);   // Doesn't exist - make it...
    }

    FILE *fp = fopen("/data/a5200ds.fav", "wb");
    if (fp)
    {
        fwrite(&myFavs, sizeof(myFavs), 1, fp);
        fclose(fp);
    }
}

uint8_t IsFavorite(char *name)
{
    uint32_t filename_crc32 = getCRC32((uint8_t *)name, strlen(name));

    for (int i=0; i<MAX_FAVS; i++)
    {
        if ((myFavs[i].name_hash & 0xFFFFFFFE) == (filename_crc32 & 0xFFFFFFFE)) return (1 + (myFavs[i].name_hash&1));
    }
    return 0;
}

void ToggleFavorite(char *name)
{
    int firstZero = 0;
    uint32_t filename_crc32 = getCRC32((uint8_t *)name, strlen(name));

    for (int i=0; i<MAX_FAVS; i++)
    {
        // We use the lower bit of the filename hash (CRC32) as the flag for 'like' vs 'love'
        // Basically there are 3 states:
        //    - No hash found... not a favorite
        //    - Hash found with lower bit 0... Love
        //    - Hash found with lower bit 1... Like
        if ((myFavs[i].name_hash & 0xFFFFFFFE) == (filename_crc32 & 0xFFFFFFFE))
        {
            if ((myFavs[i].name_hash & 1) == 0)
            {
                myFavs[i].name_hash |= 1;
                return;
            }
            else
            {
                myFavs[i].name_hash = 0x00000000;
                return;
            }
        }

        if (myFavs[i].name_hash == 0x00000000)
        {
            if (!firstZero) firstZero = i;
        }
    }

    myFavs[firstZero].name_hash = (filename_crc32 & 0xFFFFFFFE);
}

void dsDisplayFiles(unsigned int NoDebGame,uint32_t ucSel)
{
  unsigned short int ucBcl,ucGame;
  uint8_t maxLen;
  static char szName[256];
  
  // Display all games if possible
  unsigned short dmaVal = *(bgGetMapPtr(bg1b) +31*32);
  dmaFillWords(dmaVal | (dmaVal<<16),(void*) (bgGetMapPtr(bg1b)),32*24*2);
  countfiles ? sprintf(szName,"%04d/%04d GAMES",(int)(1+ucSel+NoDebGame),countfiles) : sprintf(szName,"%04d/%04d FOLDERS",(int)(1+ucSel+NoDebGame),counta5200);
  dsPrintValue(2,1,0,szName);
  dsPrintValue(31,5,0,(char *) (NoDebGame>0 ? "<" : " "));
  dsPrintValue(31,22,0,(char *) (NoDebGame+14<counta5200 ? ">" : " "));
  sprintf(szName,"%s","A=PLAY GAME, SELECT=FAVS, B=BACK");
  dsPrintValue(0,23,0,szName);
  for (ucBcl=0;ucBcl<17; ucBcl++) {
    ucGame= ucBcl+NoDebGame;
    if (ucGame < counta5200) 
    {
      static char szName2[256];
      maxLen=strlen(a5200romlist[ucGame].filename);
      strcpy(szName,a5200romlist[ucGame].filename);
      if (maxLen>29) szName[29]='\0';
      if (a5200romlist[ucGame].directory) 
      {
        char szName3[36];
        sprintf(szName3,"[%s]",szName);
        sprintf(szName2,"%-29s",szName3);
        dsPrintValue(0,5+ucBcl,(ucSel == ucBcl ? 1 :  0),szName2);
      }
      else 
      {
        sprintf(szName2,"%-29s",strupr(szName));
        dsPrintValue(1,5+ucBcl,(ucSel == ucBcl ? 1 : 0),szName2);
        
        // Show favorites...
        if (IsFavorite(a5200romlist[ucGame].filename))
        {
            dsPrintValue(0,5+ucBcl,(IsFavorite(a5200romlist[ucGame].filename) == 1) ? 1:0,(char*)"@");
        }
        else
        {
            dsPrintValue(0,5+ucBcl,0,(char*)" ");
        }        
      }
    }
  }
}

unsigned int dsWaitForRom(void) 
{
  char bDone=false, bRet=false;
  uint16_t ucHaut=0x00, ucBas=0x00,ucSHaut=0x00, ucSBas=0x00,romSelected= 0, firstRomDisplay=0,nbRomPerPage, uNbRSPage;
  s16 uLenFic=0,ucFlip=0, ucFlop=0;
  static char szName[64];

  decompress(bgFileSelTiles, bgGetGfxPtr(bg0b), LZ77Vram);
  decompress(bgFileSelMap, (void*) bgGetMapPtr(bg0b), LZ77Vram);
  dmaCopy((void *) bgFileSelPal,(uint16_t*) BG_PALETTE_SUB,256*2);
  unsigned short dmaVal = *(bgGetMapPtr(bg1b) +31*32);
  dmaFillWords(dmaVal | (dmaVal<<16),(void*) bgGetMapPtr(bg1b),32*24*2);
  
  nbRomPerPage = (counta5200>=17 ? 17 : counta5200);
  uNbRSPage = (counta5200>=5 ? 5 : counta5200);
  if (ucFicAct>counta5200-nbRomPerPage) {
    firstRomDisplay=counta5200-nbRomPerPage;
    romSelected=ucFicAct-counta5200+nbRomPerPage;
  }
  else {
    firstRomDisplay=ucFicAct;
    romSelected=0;
  }
  dsDisplayFiles(firstRomDisplay,romSelected);
  while (!bDone) {
    if (keysCurrent() & KEY_UP) {
      if (!ucHaut) {
        ucFicAct = (ucFicAct>0 ? ucFicAct-1 : counta5200-1);
        if (romSelected>uNbRSPage) { romSelected -= 1; }
        else {
          if (firstRomDisplay>0) { firstRomDisplay -= 1; }
          else {
            if (romSelected>0) { romSelected -= 1; }
            else {
              firstRomDisplay=counta5200-nbRomPerPage;
              romSelected=nbRomPerPage-1;
            }
          }
        }
        ucHaut=0x01;
        dsDisplayFiles(firstRomDisplay,romSelected);
      }
      else {
        ucHaut++;
        if (ucHaut>10) ucHaut=0;
      } 
      uLenFic=0; ucFlip=-50;
    }
    else {
      ucHaut = 0;
    }  
    if (keysCurrent() & KEY_DOWN) {
      if (!ucBas) {
        ucFicAct = (ucFicAct< counta5200-1 ? ucFicAct+1 : 0);
        if (romSelected<uNbRSPage-1) { romSelected += 1; }
        else {
          if (firstRomDisplay<counta5200-nbRomPerPage) { firstRomDisplay += 1; }
          else {
            if (romSelected<nbRomPerPage-1) { romSelected += 1; }
            else {
              firstRomDisplay=0;
              romSelected=0;
            }
          }
        }
        ucBas=0x01;
        dsDisplayFiles(firstRomDisplay,romSelected);
      }
      else {
        ucBas++;
        if (ucBas>10) ucBas=0;
      }
      uLenFic=0; ucFlip=-50;
    }
    else {
      ucBas = 0;
    }  
    if ((keysCurrent() & KEY_R) || (keysCurrent() & KEY_RIGHT)) {
      if (!ucSBas) {
        ucFicAct = (ucFicAct< counta5200-nbRomPerPage ? ucFicAct+nbRomPerPage : counta5200-nbRomPerPage);
        if (firstRomDisplay<counta5200-nbRomPerPage) { firstRomDisplay += nbRomPerPage; }
        else { firstRomDisplay = counta5200-nbRomPerPage; }
        if (ucFicAct == counta5200-nbRomPerPage) romSelected = 0;
        ucSBas=0x01;
        dsDisplayFiles(firstRomDisplay,romSelected);
      }
      else {
        ucSBas++;
        if (ucSBas>10) ucSBas=0;
      } 
    }
    else {
      ucSBas = 0;
    }  
    if ((keysCurrent() & KEY_L) || (keysCurrent() & KEY_LEFT)) {
      if (!ucSHaut) {
        ucFicAct = (ucFicAct> nbRomPerPage ? ucFicAct-nbRomPerPage : 0);
        if (firstRomDisplay>nbRomPerPage) { firstRomDisplay -= nbRomPerPage; }
        else { firstRomDisplay = 0; }
        if (ucFicAct == 0) romSelected = 0;
        if (romSelected > ucFicAct) romSelected = ucFicAct;
        ucSHaut=0x01;
        dsDisplayFiles(firstRomDisplay,romSelected);
      }
      else {
        ucSHaut++;
        if (ucSHaut>10) ucSHaut=0;
      } 
    }
    else {
      ucSHaut = 0;
    }
    
    // The SELECT key will toggle favorites
    if (keysCurrent() & KEY_SELECT)
    {
        if (!a5200romlist[ucFicAct].directory)
        {
            ToggleFavorite(a5200romlist[ucFicAct].filename);
            dsDisplayFiles(firstRomDisplay,romSelected);
            SaveFavorites();
            while (keysCurrent() & KEY_SELECT)
            {
                WAITVBL;
            }
        }
    }
    
    if ( keysCurrent() & KEY_B ) 
    {
      bDone=true;
      while (keysCurrent() & KEY_B);
    }

    if (keysCurrent() & KEY_A)
    {
      if (!a5200romlist[ucFicAct].directory) 
      {
        if (keysCurrent() & KEY_X) DEBUG_DUMP=1; else DEBUG_DUMP=0;
        bRet=true;
        bDone=true;
      }
      else 
      {
        chdir(a5200romlist[ucFicAct].filename);
        a52FindFiles();
        ucFicAct = 0;
        nbRomPerPage = (counta5200>=16 ? 16 : counta5200);
        uNbRSPage = (counta5200>=5 ? 5 : counta5200);
        if (ucFicAct>counta5200-nbRomPerPage) {
          firstRomDisplay=counta5200-nbRomPerPage;
          romSelected=ucFicAct-counta5200+nbRomPerPage;
        }
        else {
          firstRomDisplay=ucFicAct;
          romSelected=0;
        }
        dsDisplayFiles(firstRomDisplay,romSelected);
        while (keysCurrent() & KEY_A);
      }
    }
      
      
    // Scroll the current selection
    if (strlen(a5200romlist[ucFicAct].filename) > 29) {
      ucFlip++;
      if (ucFlip >= 10) {
        ucFlip = 0;
        uLenFic++;
        if ((uLenFic+29)>strlen(a5200romlist[ucFicAct].filename)) {
          ucFlop++;
          if (ucFlop >= 10) {
            uLenFic=0;
            ucFlop = 0;
          }
          else
            uLenFic--;
        }
        strncpy(szName,a5200romlist[ucFicAct].filename+uLenFic,29);
        szName[29] = '\0';
        dsPrintValue(1,5+romSelected,1,szName);
      }
    }

    swiWaitForVBlank();
  }
  
  restore_bottom_screen();  
  return bRet;
}

unsigned int dsWaitOnMenu(unsigned int actState) {
  unsigned int uState=A5200_PLAYINIT;
  unsigned int keys_pressed;
  bool bDone=false, romSel;
  int iTx,iTy;
  
  while (!bDone) {
    // wait for stylus or button press
    keys_pressed = keysCurrent();
    
    // See if we should quit!
    if ((keys_pressed & KEY_START) && (keys_pressed & KEY_L) && (keys_pressed & KEY_R))
    {
      soundPlaySample(clickNoQuit_wav, SoundFormat_16Bit, clickNoQuit_wav_size, 44100, 127, 64, false, 0);
      bDone=dsWaitOnQuit();
      if (bDone) uState=A5200_QUITSTDS;
    }
    
    if (keys_pressed & KEY_TOUCH) {
      touchPosition touch;
      touchRead(&touch);
      iTx = touch.px;
      iTy = touch.py;
      if ((iTx>71) && (iTx<183) && (iTy>7) && (iTy<43)) {     // 72,8 -> 182,42 cartridge slot
        bDone=true; 
        // Find files in current directory and show it 
        a52FindFiles();
        romSel=dsWaitForRom();
        if (romSel) { uState=A5200_PLAYINIT; 
          dsLoadGame(a5200romlist[ucFicAct].filename); }
        else { uState=actState; }
      }
    }
    swiWaitForVBlank();
  }
  
  return uState;
}

void dsPrintValue(int x, int y, unsigned int isSelect, char *pchStr)
{
  uint16_t *pusEcran,*pusMap;
  uint16_t usCharac;
  char *pTrTxt=pchStr;
  char ch;

  pusEcran=(uint16_t*) (bgGetMapPtr(bg1b))+x+(y<<5);
  pusMap=(uint16_t*) (bgGetMapPtr(bg0b)+(2*isSelect+24)*32);

  while((*pTrTxt)!='\0' )
  {
    ch = *pTrTxt;
    if (ch >= 'a' && ch <= 'z') ch -= 32; // Faster than strcpy/strtoupper
    usCharac=0x0000;
    if ((ch) == '|')
      usCharac=*(pusMap);
    else if (((ch)<' ') || ((ch)>'_'))
      usCharac=*(pusMap);
    else if((ch)<'@')
      usCharac=*(pusMap+(ch)-' ');
    else
      usCharac=*(pusMap+32+(ch)-'@');
    *pusEcran++=usCharac;
    pTrTxt++;
  }
}


//----------------------------------------------------------------------------------
// Find files (a78 / bin) available
int a52Filescmp (const void *c1, const void *c2) {
  FICA5200 *p1 = (FICA5200 *) c1;
  FICA5200 *p2 = (FICA5200 *) c2;
  if (p1->filename[0] == '.' && p2->filename[0] != '.')
      return -1;
  if (p2->filename[0] == '.' && p1->filename[0] != '.')
      return 1;
  if (p1->directory && !(p2->directory))
      return -1;
  if (p2->directory && !(p1->directory))
      return 1;
  return strcasecmp (p1->filename, p2->filename);
}

void a52FindFiles(void) {
  DIR *pdir;
  struct dirent *pent;
  static char filenametmp[MAX_FILENAME_LEN];
  
  counta5200 = countfiles= 0;
  
  pdir = opendir(".");

  if (pdir) {

    while (((pent=readdir(pdir))!=NULL)) 
    {
      strcpy(filenametmp,pent->d_name);
      if (pent->d_type == DT_DIR)
      {
        if (!( (filenametmp[0] == '.') && (strlen(filenametmp) == 1))) {
          a5200romlist[counta5200].directory = true;
          strcpy(a5200romlist[counta5200].filename,filenametmp);
          counta5200++;
        }
      }
      else {
        if (strlen(filenametmp)>4) {
          if ( (strcasecmp(strrchr(filenametmp, '.'), ".a52") == 0) )  {
            a5200romlist[counta5200].directory = false;
            strcpy(a5200romlist[counta5200].filename,filenametmp);
            counta5200++;countfiles++;
          }
          if ( (strcasecmp(strrchr(filenametmp, '.'), ".bin") == 0) )  {
            a5200romlist[counta5200].directory = false;
            strcpy(a5200romlist[counta5200].filename,filenametmp);
            counta5200++;countfiles++;
          }
          if ( (strcasecmp(strrchr(filenametmp, '.'), ".rom") == 0) )  {
            a5200romlist[counta5200].directory = false;
            strcpy(a5200romlist[counta5200].filename,filenametmp);
            counta5200++;countfiles++;
          }
          if ( (strcasecmp(strrchr(filenametmp, '.'), ".car") == 0) )  {
            a5200romlist[counta5200].directory = false;
            strcpy(a5200romlist[counta5200].filename,filenametmp);
            counta5200++;countfiles++;
          }
        }
      }
    }
    closedir(pdir);
  }
  if (counta5200)
  {
    qsort (a5200romlist, counta5200, sizeof (FICA5200), a52Filescmp);
  }
  else  // Failsafe... always provide a back directory...
  {
    a5200romlist[counta5200].directory = true;
    strcpy(a5200romlist[counta5200].filename,"..");
    counta5200 = 1;
  }
}

//---------------------------------------------------------------------------------
void dsInstallSoundEmuFIFO(void) 
{
    if (isDSiMode())
    {
        aptr = (uint16_t*) ((uint32_t)&sound_buffer[0] + 0xA000000); 
        bptr = (uint16_t*) ((uint32_t)&sound_buffer[2] + 0xA000000);
    }
    else
    {
        aptr = (uint16_t*) ((uint32_t)&sound_buffer[0] + 0x00400000);
        bptr = (uint16_t*) ((uint32_t)&sound_buffer[2] + 0x00400000);
    }
        
    FifoMessage msg;
    msg.SoundPlay.data = &sound_buffer;
    msg.SoundPlay.freq = SOUND_FREQ*2;
    msg.SoundPlay.volume = 127;
    msg.SoundPlay.pan = 64;
    msg.SoundPlay.loop = 1;
    msg.SoundPlay.format = ((1)<<4) | SoundFormat_16Bit;
    msg.SoundPlay.loopPoint = 0;
    msg.SoundPlay.dataSize = 4 >> 2;
    msg.type = EMUARM7_PLAY_SND;
    fifoSendDatamsg(FIFO_USER_01, sizeof(msg), (uint8_t*)&msg);
}

extern uint16_t trig0, trig1;
extern uint16_t stick0;
extern uint16_t stick1;
char full_speed = 0;

void dsMainLoop(void) {
  static char fpsbuf[32];
  unsigned short int keys_pressed,keys_touch=0, romSel;
  short int iTx,iTy, shiftctrl;
  char showFps=false;
  
  // Timers are fed with 33.513982 MHz clock.
  // With DIV_1024 the clock is 32,728.5 ticks per sec...
  TIMER0_DATA=0;
  TIMER0_CR=TIMER_ENABLE|TIMER_DIV_1024;
  TIMER1_DATA=0;
  TIMER1_CR=TIMER_ENABLE | TIMER_DIV_1024;  
  
  while(etatEmu != A5200_QUITSTDS) 
  {
        switch (etatEmu) 
        {    
          case A5200_MENUINIT:
            dsShowScreenMain();
            etatEmu = A5200_MENUSHOW;
            break;

          case A5200_MENUSHOW:
            etatEmu =  dsWaitOnMenu(A5200_MENUSHOW);
            Atari800_Initialise();
            break;

          case A5200_PLAYINIT:
            dsShowScreenEmu();
            VsoundClear();
            unMuteSoon = 5;
            memset(debug, 0x00, sizeof(debug));
            etatEmu = A5200_PLAYGAME;
            atari_frames=0;
            TIMER0_CR=0;
            TIMER0_DATA=0;
            TIMER0_CR=TIMER_ENABLE|TIMER_DIV_1024;
            TIMER1_DATA=0;
            TIMER1_CR=TIMER_ENABLE | TIMER_DIV_1024;  
            break;

          case A5200_PLAYGAME:

            // 32,728.5 ticks = 1 second
            // 1 frame = 1/50 or 1/60 (0.02 or 0.016)
            // 655 -> 50 fps and 546 -> 60 fps
            if (!full_speed)
            {
                while(ds_vblank_count < (atari_frames+1))
                    ;
            }
            
            if (unMuteSoon)
            {
                if (--unMuteSoon == 0) SetMute(0);
            }

            // Execute one frame
            Atari800_Frame();

            if (++atari_frames == 60)
            {
                TIMER0_CR=0;
                TIMER0_DATA=0;
                TIMER0_CR=TIMER_ENABLE|TIMER_DIV_1024;
                atari_frames=0;
                ds_vblank_count=0;
            }            

            // -------------------------------------------------------------
            // Stuff to do once/second such as FPS display and Debug Data
            // -------------------------------------------------------------
            if (TIMER1_DATA >= 32728)   // 1000MS (1 sec)
            {
                TIMER1_CR = 0;
                TIMER1_DATA = 0;
                TIMER1_CR=TIMER_ENABLE | TIMER_DIV_1024;

                if (!full_speed && (gTotalAtariFrames > 60)) gTotalAtariFrames--;   // We tend to overshoot... 
                if (showFps) // Show FPS
                {
                    if (gTotalAtariFrames == 59) gTotalAtariFrames = 60;
                    
                    if (gTotalAtariFrames/100) fpsbuf[0] = '0' + gTotalAtariFrames/100;
                    else fpsbuf[0] = ' ';
                    fpsbuf[1] = '0' + (gTotalAtariFrames%100) / 10;
                    fpsbuf[2] = '0' + (gTotalAtariFrames%100) % 10;
                    fpsbuf[3] = 0;
                    dsPrintValue(0,0,0, fpsbuf); 
                }
                DumpDebugData();
                gTotalAtariFrames = 0;
            }

            // Read keys
            keys_pressed=keysCurrent();
            key_consol = CONSOL_NONE;
            shiftctrl = 0; key_shift = 0;
            
            if ((keys_pressed & KEY_X) && (myConfig.x_function == X_FIRE)) trig0 = 0;
            else if ((keys_pressed & KEY_Y) && (myConfig.y_function == X_FIRE)) trig0 = 0;
            else trig0 = (keys_pressed & KEY_A) ? 0 : 1;
            
            // Autofire is ON for 4 frames, off for 4 frames
            if (myConfig.autofire)
            {
                if ((trig0 == 0) && (gTotalAtariFrames & 0x4))
                {
                    trig0 = 1;
                }
            }
            
            stick0 = STICK_CENTRE;
            stick1 = STICK_CENTRE;

            if (keys_pressed & KEY_B) { shiftctrl ^= AKEY_SHFT; key_shift = 1; }
            key_code = shiftctrl ? 0x40 : 0x00;

            // See if we should quit!
            if ((keys_pressed & KEY_START) && (keys_pressed & KEY_L) && (keys_pressed & KEY_R))
            {
              SetMute(1);
              soundPlaySample(clickNoQuit_wav, SoundFormat_16Bit, clickNoQuit_wav_size, 44100, 127, 64, false, 0);
              if (dsWaitOnQuit()) etatEmu=A5200_QUITSTDS;
              else { unMuteSoon = 5;}
            }

            // if touch screen pressed
            if (keys_pressed & KEY_TOUCH) 
            {
                touchPosition touch;
                touchRead(&touch);
                iTx = touch.px;
                iTy = touch.py;
                if (iTy < 20)
                {
                    if ((iTx>240) && (iTx<256) && (iTy>0) && (iTy<20))  { // Full Speed Toggle ... upper right corner...
                       if (keys_touch == 0)
                       {
                           full_speed = 1-full_speed; 
                           if (full_speed) dsPrintValue(30,0,0,"FS"); else dsPrintValue(30,0,0,"  ");
                           keys_touch = 1;
                       }
                    }
                    else if ((iTx>0) && (iTx<20) && (iTy>0) && (iTy<20))  { // FPS Counter ... upper left corner...
                       if (keys_touch == 0)
                       {
                            showFps = 1-showFps; 
                            dsPrintValue(0,0,0, "   ");
                            keys_touch = 1;
                       }
                    }
                }
                else if (iTy < 50)
                {
                    if ((iTx>70) && (iTx<185) && (iTy>7) && (iTy<50))  // 72,8 -> 182,42 cartridge slot
                    {
                      SetMute(1);
                      // Find files in current directory and show it 
                      a52FindFiles();
                      romSel=dsWaitForRom();
                      if (romSel) 
                      { 
                          etatEmu=A5200_PLAYINIT; 
                          dsLoadGame(a5200romlist[ucFicAct].filename); 
                          if (full_speed) dsPrintValue(30,0,0,"FS"); else dsPrintValue(30,0,0,"  ");
                      } else SetMute(0);
                    }
                }
                else if (iTy < 130)
                {
                    if ((iTx>211) && (iTx<250) && (iTy>112) && (iTy<130))  { //config
                      SetMute(1);
                      GameOptions();
                      restore_bottom_screen();
                      unMuteSoon = 5;
                    }
                    else if ((iTx>160) && (iTx<200) && (iTy>112) && (iTy<130))  { //highscore
                      SetMute(1);
                      highscore_display();
                      restore_bottom_screen();
                      unMuteSoon = 5;
                    }
                    else if ((iTx>115) && (iTx<150) && (iTy>112) && (iTy<130))  { //pause
                      if (!keys_touch) soundPlaySample(clickNoQuit_wav, SoundFormat_16Bit, clickNoQuit_wav_size, 44100, 127, 64, false, 0);
                      key_code = AKEY_5200_PAUSE + key_code;
                      keys_touch = 1;
                    }
                    else if ((iTx>64) && (iTx<105) && (iTy>112) && (iTy<130))  { //reset
                      if (!keys_touch) soundPlaySample(clickNoQuit_wav, SoundFormat_16Bit, clickNoQuit_wav_size, 44100, 127, 64, false, 0);
                      key_code = AKEY_5200_RESET + key_code;
                      keys_touch = 1;
                    }
                    else if ((iTx>8) && (iTx<54) && (iTy>112) && (iTy<130))  { //start
                      if (!keys_touch) soundPlaySample(clickNoQuit_wav, SoundFormat_16Bit, clickNoQuit_wav_size, 44100, 127, 64, false, 0);
                      key_code = AKEY_5200_START + key_code;
                      keys_touch = 1;
                    }
                }
                else
                {
                    if (bStarRaiders) // Special Overlay for Star Raiders
                    {
                        if ((iTy>144) && (iTy<191))  // This is our 5200 Keypad 0-9,#,*
                        { 
                          if (!keys_dampen && (keys_touch==0)) // First time pressed?
                          {
                              keys_touch = 1;
                              soundPlaySample(clickNoQuit_wav, SoundFormat_16Bit, clickNoQuit_wav_size, 44100, 127, 64, false, 0);
                              if (iTx > 0) iTx--;
                              if (iTy < 169) key_code = padKeySR[0 + (iTx / 42)];
                              else           key_code = padKeySR[6 + (iTx / 42)];
                              last_key_code = key_code;
                              keys_dampen = 25; // Almost a half second for consistent debounce
                          }
                          if (keys_dampen)
                          {
                              key_code = last_key_code;
                              if (--keys_dampen < 5) last_key_code=0x00;
                          }
                          else
                          {
                              last_key_code = 0x00;
                              keys_touch = 0;
                          }
                        }
                    }
                    else
                    {
                        if ((iTy>150) && (iTy<185))  // This is our 5200 Keypad 0-9,#,*
                        { 
                          if (!keys_dampen && (keys_touch==0)) // First time pressed?
                          {
                              keys_touch = 1;
                              soundPlaySample(clickNoQuit_wav, SoundFormat_16Bit, clickNoQuit_wav_size, 44100, 127, 64, false, 0);
                              if (iTx > 0) iTx--;
                              key_code = padKey[iTx / 21] | key_code;
                              last_key_code = key_code;
                              keys_dampen = 20; // One-third of a second for consistent debounce
                          }
                          
                          if (keys_dampen)
                          {
                              key_code = last_key_code;
                              if (--keys_dampen < 5) last_key_code=0x00;
                          }
                          else
                          {
                              last_key_code = 0x00;
                              keys_touch = 0;
                          }                          
                        }
                    }
                }
            }
            else
            {
                if (keys_dampen)
                {
                    key_code = last_key_code;
                    if (--keys_dampen < 5) last_key_code=0x00;
                }
                else
                {
                    last_key_code = 0x00;
                    keys_touch = 0;
                }
            }

            if ((myConfig.control == CTRL_JOY) || (myConfig.control == CTRL_SR))
            {
              if (keys_pressed & KEY_X)
              {
                if (myConfig.x_function == X_JUMP) stick0 = STICK_FORWARD;
              }
              if (keys_pressed & KEY_Y)
              {
                if (myConfig.y_function == X_JUMP) stick0 = STICK_FORWARD;
              }
              if (keys_pressed & KEY_UP) stick0 = STICK_FORWARD;
              if (keys_pressed & KEY_LEFT) stick0 = STICK_LEFT;
              if (keys_pressed & KEY_RIGHT) stick0 = STICK_RIGHT;
              if (keys_pressed & KEY_DOWN) stick0 = STICK_BACK;
              if ((keys_pressed & KEY_UP) && (keys_pressed & KEY_LEFT)) stick0 = STICK_UL; 
              if ((keys_pressed & KEY_UP) && (keys_pressed & KEY_RIGHT)) stick0 = STICK_UR;
              if ((keys_pressed & KEY_DOWN) && (keys_pressed & KEY_LEFT)) stick0 = STICK_LL;
              if ((keys_pressed & KEY_DOWN) && (keys_pressed & KEY_RIGHT)) stick0 = STICK_LR;
            }
            else if (myConfig.control == CTRL_SWAP)
            {
              trig1 = (keys_pressed & KEY_A) ? 0 : 1;
              if (keys_pressed & KEY_UP) stick1 = STICK_FORWARD;
              if (keys_pressed & KEY_LEFT) stick1 = STICK_LEFT;
              if (keys_pressed & KEY_RIGHT) stick1 = STICK_RIGHT;
              if (keys_pressed & KEY_DOWN) stick1 = STICK_BACK;
              if ((keys_pressed & KEY_UP) && (keys_pressed & KEY_LEFT)) stick1 = STICK_UL; 
              if ((keys_pressed & KEY_UP) && (keys_pressed & KEY_RIGHT)) stick1 = STICK_UR;
              if ((keys_pressed & KEY_DOWN) && (keys_pressed & KEY_LEFT)) stick1 = STICK_LL;
              if ((keys_pressed & KEY_DOWN) && (keys_pressed & KEY_RIGHT)) stick1 = STICK_LR;          
            }
            else if (myConfig.control == CTRL_ROBO)
            {
              if (keys_pressed & KEY_UP) stick0 = STICK_FORWARD;
              if (keys_pressed & KEY_LEFT) stick0 = STICK_LEFT;
              if (keys_pressed & KEY_RIGHT) stick0 = STICK_RIGHT;
              if (keys_pressed & KEY_DOWN) stick0 = STICK_BACK;
              if ((keys_pressed & KEY_UP) && (keys_pressed & KEY_LEFT)) stick0 = STICK_UL; 
              if ((keys_pressed & KEY_UP) && (keys_pressed & KEY_RIGHT)) stick0 = STICK_UR;
              if ((keys_pressed & KEY_DOWN) && (keys_pressed & KEY_LEFT)) stick0 = STICK_LL;
              if ((keys_pressed & KEY_DOWN) && (keys_pressed & KEY_RIGHT)) stick0 = STICK_LR;
              if (keys_pressed & KEY_X) stick1 = STICK_FORWARD;
              if (keys_pressed & KEY_Y) stick1 = STICK_LEFT;
              if (keys_pressed & KEY_A) stick1 = STICK_RIGHT;
              if (keys_pressed & KEY_B) stick1 = STICK_BACK;
              if ((keys_pressed & KEY_X) && (keys_pressed & KEY_Y)) stick1 = STICK_UL; 
              if ((keys_pressed & KEY_X) && (keys_pressed & KEY_A)) stick1 = STICK_UR;
              if ((keys_pressed & KEY_B) && (keys_pressed & KEY_Y)) stick1 = STICK_LL;
              if ((keys_pressed & KEY_B) && (keys_pressed & KEY_A)) stick1 = STICK_LR;          
            }
            else if (myConfig.control == CTRL_FROG)
            {
              trig0=0;
              if (keys_pressed & KEY_UP) {stick0 = STICK_FORWARD; trig0=1;}
              if (keys_pressed & KEY_LEFT) {stick0 = STICK_LEFT;  trig0=1;}
              if (keys_pressed & KEY_RIGHT) {stick0 = STICK_RIGHT;trig0=1;}
              if (keys_pressed & KEY_DOWN) {stick0 = STICK_BACK;  trig0=1;}
            }
            else if (myConfig.control == CTRL_QBERT)
            {
              if (keys_pressed & KEY_UP) {stick0 = STICK_UR; }
              if (keys_pressed & KEY_LEFT) {stick0 = STICK_UL;}
              if (keys_pressed & KEY_RIGHT) {stick0 = STICK_LR;}
              if (keys_pressed & KEY_DOWN) {stick0 = STICK_LL; }
              trig0=0;
            }

            if (keys_pressed & KEY_START) key_code = AKEY_5200_START + key_code;
            if (keys_pressed & KEY_SELECT) key_code = AKEY_5200_PAUSE + key_code;

            if ((gTotalAtariFrames & 3) == 0)  // Every fourth frame...
            {
                if ((keys_pressed & KEY_R) && (keys_pressed & KEY_UP))   myConfig.offset_y++;
                if ((keys_pressed & KEY_R) && (keys_pressed & KEY_DOWN)) myConfig.offset_y--;
                if ((keys_pressed & KEY_R) && (keys_pressed & KEY_LEFT))  myConfig.offset_x++;
                if ((keys_pressed & KEY_R) && (keys_pressed & KEY_RIGHT)) myConfig.offset_x--;

                if ((keys_pressed & KEY_L) && (keys_pressed & KEY_UP))   if (myConfig.scale_y < 256) myConfig.scale_y++;
                if ((keys_pressed & KEY_L) && (keys_pressed & KEY_DOWN)) if (myConfig.scale_y >= 192) myConfig.scale_y--;
                if ((keys_pressed & KEY_L) && (keys_pressed & KEY_RIGHT))  if (myConfig.scale_x < 320) myConfig.scale_x++;
                if ((keys_pressed & KEY_L) && (keys_pressed & KEY_LEFT)) if (myConfig.scale_x >= 192) myConfig.scale_x--;

                if ((keys_pressed & KEY_R) && (keys_pressed & KEY_L))
                {
                    if (++lcd_swap_counter == 8)
                    {
                        if (keys_pressed & KEY_A)   {lcdSwap();}
                    }
                } else lcd_swap_counter = 0;
            }            

            // Screen shift/slide
            if (myConfig.control != CTRL_ROBO)          
            {
                if (keys_pressed & KEY_X)
                {
                    if (myConfig.x_function == X_PANUP)
                    {
                        screen_slide_y = -12;  dampen_slide_y = 6;
                    }
                    else if (myConfig.x_function == X_PANDN)
                    {
                        screen_slide_y = 12;  dampen_slide_y = 6;
                    }
                    if (myConfig.x_function == X_PANU2)
                    {
                        screen_slide_y = -16;  dampen_slide_y = 6;
                    }
                    else if (myConfig.x_function == X_PAND2)
                    {
                        screen_slide_y = 16;  dampen_slide_y = 6;
                    }
                }

                if (keys_pressed & KEY_Y)
                {
                    if (myConfig.y_function == X_PANUP)
                    {
                        screen_slide_y = -12;  dampen_slide_y = 6;
                    }
                    else if (myConfig.y_function == X_PANDN)
                    {
                        screen_slide_y = 12;  dampen_slide_y = 6;
                    }
                    if (myConfig.y_function == X_PANU2)
                    {
                        screen_slide_y = -16;  dampen_slide_y = 6;
                    }
                    else if (myConfig.y_function == X_PAND2)
                    {
                        screen_slide_y = 16;  dampen_slide_y = 6;
                    }
                }            
            }

            break;
        }
    }
}

// ----------------------------------------------------------------------
// Read file twice and ensure we get the same CRC... if not, do it again
// until we get a clean read. Return the filesize to the caller...
// ----------------------------------------------------------------------
uint32_t ReadFileCarefully(char *filename, uint8_t *buf, uint32_t buf_size, uint32_t buf_offset)
{
    uint32_t crc1 = 0;
    uint32_t crc2 = 1;
    uint32_t fileSize = 0;

    // --------------------------------------------------------------------------------------------
    // I've seen some rare issues with reading files from the SD card on a DSi so we're doing
    // this slow and careful - we will read twice and ensure that we get the same CRC both times.
    // --------------------------------------------------------------------------------------------
    do
    {
        // Read #1
        crc1 = 0xFFFFFFFF;
        FILE* file = fopen(filename, "rb");
        if (file)
        {
            if (buf_offset) fseek(file, buf_offset, SEEK_SET);
            fileSize = fread(buf, 1, buf_size, file);
            crc1 = getCRC32(buf, buf_size);
            fclose(file);
        }

        // Read #2
        crc2 = 0xFFFFFFFF;
        FILE* file2 = fopen(filename, "rb");
        if (file2)
        {
            if (buf_offset) fseek(file2, buf_offset, SEEK_SET);
            fread(buf, 1, buf_size, file2);
            crc2 = getCRC32(buf, buf_size);
            fclose(file2);
        }
   } while (crc1 != crc2); // If the file couldn't be read, file_size will be 0 and the CRCs will both be 0xFFFFFFFF

   return fileSize;
}

struct config_t AllConfigs[MAX_CONFIGS];

// ---------------------------------------------------------------------------
// Write out the a5200.dat configuration file to capture the settings for
// each game.  This one file contains global settings ~1000 game settings.
// ---------------------------------------------------------------------------
void SaveConfig(bool bShow)
{
    FILE *fp;
    int slot = 0;

    if (bShow) dsPrintValue(6,23,0, (char*)"SAVING CONFIGURATION");

    // Save the global configuration version number...
    uint16_t config_version = CONFIG_VERSION;

    // Find the slot we should save into...
    for (slot=0; slot<MAX_CONFIGS; slot++)
    {
        if (AllConfigs[slot].crc32 == myConfig.crc32)  // Got a match?!
        {
            break;
        }
        if (AllConfigs[slot].crc32 == 0x00000000)  // Didn't find it... use a blank slot...
        {
            break;
        }
    }

    // --------------------------------------------------------------------------
    // Copy our current game configuration to the main configuration database...
    // --------------------------------------------------------------------------
    if (myConfig.crc32 != 0x00000000)
    {
        memcpy(&AllConfigs[slot], &myConfig, sizeof(struct config_t));
    }

    // --------------------------------------------------
    // Now save the config file out o the SD card...
    // --------------------------------------------------
    DIR* dir = opendir("/data");
    if (dir)
    {
        closedir(dir);  // directory exists.
    }
    else
    {
        mkdir("/data", 0777);   // Doesn't exist - make it...
    }
    fp = fopen("/data/a5200.dat", "wb+");
    if (fp != NULL)
    {
        fwrite(&config_version, sizeof(config_version), 1, fp); // Write the global config version
        fwrite(&AllConfigs, sizeof(AllConfigs), 1, fp);         // Write the array of all configurations
        fclose(fp);
    } else dsPrintValue(4,23,0, (char*)"ERROR SAVING CONFIG FILE");

    if (bShow)
    {
        WAITVBL;WAITVBL;WAITVBL;WAITVBL;WAITVBL;
        dsPrintValue(4,23,0, (char*)"                        ");
    }
}

void SetDefaultGameConfig(void)
{
    myConfig.type           = CART_NONE;
    myConfig.control        = CTRL_JOY;
    myConfig.use_analog     = DIGITAL;
    myConfig.analog_speed   = ANA_NORMAL;
    myConfig.frame_skip     = (isDSiMode() ? NO_FS : YES_FSL);
    myConfig.artifacting    = 0;    
    myConfig.border_boost   = 0;
    myConfig.x_function     = X_FIRE;
    myConfig.y_function     = X_FIRE;
    myConfig.offset_x       = 32;
    myConfig.offset_y       = 24;
    myConfig.scale_x        = 256;
    myConfig.scale_y        = 256;
    myConfig.digital_min    = MIN_5;
    myConfig.digital_max    = MAX_220;
    myConfig.autofire       = 0;
}

// ----------------------------------------------------------
// Load configuration into memory where we can use it.
// The configuration is stored in a5200.dat
// ----------------------------------------------------------
void LoadConfig(void)
{
    uint16_t config_version = 0;

    if (ReadFileCarefully("/data/a5200.dat", (uint8_t*)&config_version, sizeof(config_version), 0))  // Read Global Config version
    {
        ReadFileCarefully("/data/a5200.dat", (uint8_t*)&AllConfigs, sizeof(AllConfigs), sizeof(config_version)); // Read the full game array of configs

        if (config_version != CONFIG_VERSION)
        {
            memset(&AllConfigs, 0x00, sizeof(AllConfigs));
            SaveConfig(FALSE);
        }
    }
    else    // Not found... init the entire database...
    {
        memset(&AllConfigs, 0x00, sizeof(AllConfigs));
        SaveConfig(FALSE);
    }
}

// -------------------------------------------------------------------------
// Try to match our loaded game to a configuration my matching CRCs
// -------------------------------------------------------------------------
uint8_t FindConfig(uint32_t crc32)
{
    // -----------------------------------------------------------------
    // Start with defaults.. if we find a match in our config database
    // below, we will fill in the config with data read from the file.
    // -----------------------------------------------------------------
    SetDefaultGameConfig();

    for (uint16_t slot=0; slot<MAX_CONFIGS; slot++)
    {
        if (AllConfigs[slot].crc32 == crc32)  // Got a match?!
        {
            memcpy(&myConfig, &AllConfigs[slot], sizeof(struct config_t));
            return 1; // Found!
        }
    }
        
    return 0; // Not found...
}

// ------------------------------------------------------------------------------
// Options are handled here... we have a number of things the user can tweak
// and these options are applied immediately. The user can also save off
// their option choices for the currently running game into the a5200.dat
// configuration database. When games are loaded back up, a5200.dat is read
// to see if we have a match and the user settings can be restored for the game.
// ------------------------------------------------------------------------------
struct options_t
{
    const char  *label;
    const char  *option[15];
    uint8_t          *option_val;
    uint8_t           option_max;
};

int option_table = 0;
char strBuf[40];

const struct options_t Option_Table[1][20] =
{
    // Game Specific Configuration
    {
        {"CART TYPE",      {"GUESS", "5200 4K", "5200 8K", "5200 16K EE", "5200 16K NS", "5200 32K", "5200 40K", "SUPER 64K", "SUPER 128K", "SUPER 256K", "SUPER 512K"},    &myConfig.type,         11},
        {"CONTROLLER",     {"NONE", "JOYSTICK P1", "JOYSTICK P2", "FROGGER", "Q-BERT", "ROBOTRON", "STAR RAIDERS"},                                                         &myConfig.control,      6},
        {"JOY TYPE",       {"DIGITAL", "ANALOG"},                                                                                                                           &myConfig.use_analog,   2},
        {"ANALOG SPEED",   {"SLOWEST", "SLOWER", "NORMAL", "FAST", "FASTER", "FASTEST"},                                                                                    &myConfig.analog_speed, 6},
        {"DIGITAL MIN",    {"0", "5", "10", "15", "20", "25", "30", "35", "40", "45", "50"},                                                                                &myConfig.digital_min,  11},
        {"DIGITAL MAX",    {"160", "165", "170", "175", "180", "185", "190", "195", "200", "205", "210", "215", "220", "225", "230"},                                       &myConfig.digital_max,  15},
        {"FRAMESKIP",      {"NONE", "LIGHT", "HEAVY"},                                                                                                                      &myConfig.frame_skip,   3},
        {"ARTIFACTING",    {"NONE", "BROWN/BLUE", "BLUE/BROWN", "RED/GREEN", "GREEN/RED"},                                                                                  &myConfig.artifacting,  5},
        {"X BUTTON",       {"FIRE", "JUMP", "PAN UP 12", "PAN DOWN 12", "PAN UP 16", "PAN DOWN 16"},                                                                        &myConfig.x_function,   6},
        {"Y BUTTON",       {"FIRE", "JUMP", "PAN UP 12", "PAN DOWN 12", "PAN UP 16", "PAN DOWN 16"},                                                                        &myConfig.y_function,   6},
        {"AUTOFIRE",       {"OFF", "ON"},                                                                                                                                   &myConfig.autofire,   2},
        {NULL,             {"",      ""},                                                                                                                                   NULL,                   1},
    },
};


// ------------------------------------------------------------------
// Display the current list of options for the user.
// ------------------------------------------------------------------
uint8_t display_options_list(bool bFullDisplay)
{
    s16 len=0;

    dsPrintValue(1,21, 0, (char *)"                              ");
    if (bFullDisplay)
    {
        while (true)
        {
            sprintf(strBuf, " %-12s : %-14s", Option_Table[option_table][len].label, Option_Table[option_table][len].option[*(Option_Table[option_table][len].option_val)]);
            dsPrintValue(1,6+len, (len==0 ? 1:0), strBuf); len++;
            if (Option_Table[option_table][len].label == NULL) break;
        }

        // Blank out rest of the screen... option menus are of different lengths...
        for (int i=len; i<15; i++)
        {
            dsPrintValue(1,6+i, 0, (char *)"                               ");
        }
    }

    dsPrintValue(1,22, 0, (char *)" B=EXIT            START=SAVE  ");
    return len;
}


//*****************************************************************************
// Change Game Options for the current game
//*****************************************************************************
void GameOptions(void)
{
    uint8_t optionHighlighted;
    uint8_t idx;
    bool bDone=false;
    int keys_pressed;
    int last_keys_pressed = 999;

    option_table = 0;
    
    decompress(bgFileSelTiles, bgGetGfxPtr(bg0b), LZ77Vram);
    decompress(bgFileSelMap, (void*) bgGetMapPtr(bg0b), LZ77Vram);
    dmaCopy((void *) bgFileSelPal,(uint16_t*) BG_PALETTE_SUB,256*2);
    unsigned short dmaVal = *(bgGetMapPtr(bg1b) +31*32);
    dmaFillWords(dmaVal | (dmaVal<<16),(void*) bgGetMapPtr(bg1b),32*24*2);
    swiWaitForVBlank();

    idx=display_options_list(true);
    optionHighlighted = 0;
    while (keysCurrent() != 0)
    {
        WAITVBL;
    }
    while (!bDone)
    {
        keys_pressed = keysCurrent();
        if (keys_pressed != last_keys_pressed)
        {
            last_keys_pressed = keys_pressed;
            if (keysCurrent() & KEY_UP) // Previous option
            {
                sprintf(strBuf, " %-12s : %-14s", Option_Table[option_table][optionHighlighted].label, Option_Table[option_table][optionHighlighted].option[*(Option_Table[option_table][optionHighlighted].option_val)]);
                dsPrintValue(1,6+optionHighlighted,0, strBuf);
                if (optionHighlighted > 0) optionHighlighted--; else optionHighlighted=(idx-1);
                sprintf(strBuf, " %-12s : %-14s", Option_Table[option_table][optionHighlighted].label, Option_Table[option_table][optionHighlighted].option[*(Option_Table[option_table][optionHighlighted].option_val)]);
                dsPrintValue(1,6+optionHighlighted,1, strBuf);
            }
            if (keysCurrent() & KEY_DOWN) // Next option
            {
                sprintf(strBuf, " %-12s : %-14s", Option_Table[option_table][optionHighlighted].label, Option_Table[option_table][optionHighlighted].option[*(Option_Table[option_table][optionHighlighted].option_val)]);
                dsPrintValue(1,6+optionHighlighted,0, strBuf);
                if (optionHighlighted < (idx-1)) optionHighlighted++;  else optionHighlighted=0;
                sprintf(strBuf, " %-12s : %-14s", Option_Table[option_table][optionHighlighted].label, Option_Table[option_table][optionHighlighted].option[*(Option_Table[option_table][optionHighlighted].option_val)]);
                dsPrintValue(1,6+optionHighlighted,1, strBuf);
            }

            if (keysCurrent() & KEY_RIGHT)  // Toggle option clockwise
            {
                *(Option_Table[option_table][optionHighlighted].option_val) = (*(Option_Table[option_table][optionHighlighted].option_val) + 1) % Option_Table[option_table][optionHighlighted].option_max;
                sprintf(strBuf, " %-12s : %-14s", Option_Table[option_table][optionHighlighted].label, Option_Table[option_table][optionHighlighted].option[*(Option_Table[option_table][optionHighlighted].option_val)]);
                dsPrintValue(1,6+optionHighlighted,1, strBuf);
            }
            if (keysCurrent() & KEY_LEFT)  // Toggle option counterclockwise
            {
                if ((*(Option_Table[option_table][optionHighlighted].option_val)) == 0)
                    *(Option_Table[option_table][optionHighlighted].option_val) = Option_Table[option_table][optionHighlighted].option_max -1;
                else
                    *(Option_Table[option_table][optionHighlighted].option_val) = (*(Option_Table[option_table][optionHighlighted].option_val) - 1) % Option_Table[option_table][optionHighlighted].option_max;
                sprintf(strBuf, " %-12s : %-14s", Option_Table[option_table][optionHighlighted].label, Option_Table[option_table][optionHighlighted].option[*(Option_Table[option_table][optionHighlighted].option_val)]);
                dsPrintValue(1,6+optionHighlighted,1, strBuf);
            }
            if (keysCurrent() & KEY_START)  // Save Options
            {
                SaveConfig(TRUE);
            }
            if ((keysCurrent() & KEY_B) || (keysCurrent() & KEY_A))  // Exit options
            {
                option_table = 0;   // Reset for next time
                break;
            }
        }
        swiWaitForVBlank();
    }

    // Give a third of a second time delay...
    for (int i=0; i<20; i++)
    {
        swiWaitForVBlank();
    }

    return;
}



void _putchar(char character) {};   // Not used but needed to link printf()
