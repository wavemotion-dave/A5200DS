#ifndef _A5200_INPUT_H_
#define _A5200_INPUT_H_

// Analog Speed Values...
#define ANA_SLOWEST 0
#define ANA_SLOWER  1
#define ANA_NORMAL  2
#define ANA_FAST    3
#define ANA_FASTER  4
#define ANA_FASTEST 5

/* key_code values */
#define AKEY_NONE -1

#define AKEY_SHFT           0x40
#define AKEY_CTRL           0x80
#define AKEY_SHFTCTRL       0xc0

/* 5200 key codes */
#define AKEY_5200_START     0x39
#define AKEY_5200_PAUSE     0x31
#define AKEY_5200_RESET     0x29
#define AKEY_5200_0         0x25
#define AKEY_5200_1         0x3f
#define AKEY_5200_2         0x3d
#define AKEY_5200_3         0x3b
#define AKEY_5200_4         0x37
#define AKEY_5200_5         0x35
#define AKEY_5200_6         0x33
#define AKEY_5200_7         0x2f
#define AKEY_5200_8         0x2d
#define AKEY_5200_9         0x2b
#define AKEY_5200_HASH      0x23
#define AKEY_5200_ASTERISK  0x27

/* key_consol masks */
/* Note: key_consol should be CONSOL_NONE if no consol key is pressed.
   When a consol key is pressed, corresponding bit should be cleared.
 */
 
#define CONSOL_NONE		0x07
#define CONSOL_START	0x01
#define CONSOL_SELECT	0x02
#define CONSOL_OPTION	0x04

extern int key_code;	/* regular Atari key code */
extern int key_shift;	/* Shift key pressed */
extern int key_consol;	/* Start, Select and Option keys */

/* Joysticks ----------------------------------------------------------- */

/* joystick position */

#define	STICK_LL		0x09
#define	STICK_BACK		0x0d
#define	STICK_LR		0x05
#define	STICK_LEFT		0x0b
#define	STICK_CENTRE	0x0f
#define	STICK_RIGHT		0x07
#define	STICK_UL		0x0a
#define	STICK_FORWARD	0x0e
#define	STICK_UR		0x06

/* Functions ----------------------------------------------------------- */

void INPUT_Initialise(void);
void INPUT_Frame(void);
void INPUT_Scanline(void);

#endif /* __A5200_INPUT_H_ */
