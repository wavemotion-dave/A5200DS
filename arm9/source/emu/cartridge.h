#ifndef _CARTRIDGE_H_
#define _CARTRIDGE_H_

#include "config.h"
#include "atari.h"

#define MAX_CONFIGS         512
#define CONFIG_VERSION      0x0001

struct config_t
{
    uint32_t  crc32;
    uint8_t   type;
    uint8_t   control;
    uint8_t   use_analog;
    uint8_t   analog_speed;
    uint8_t   digital_min;
    uint8_t   digital_max;
    uint8_t   keys_debounced;
    uint8_t   frame_skip;
    int16_t   scale_x;
    int16_t   scale_y;
    uint8_t   offset_x;
    uint8_t   offset_y;
    uint8_t   artifacting;
    uint8_t   x_function;
    uint8_t   y_function;
    uint8_t   border_boost;
    uint8_t   autofire;
    uint8_t   reserved1;
    uint8_t   reserved2;
    uint8_t   reserved3;
    uint8_t   reserved4;
    uint8_t   reserved5;
};

extern struct config_t myConfig;

#define CART_NONE		    0
#define CART_5200_4		    1
#define CART_5200_8		    2
#define CART_5200_EE_16	    3
#define CART_5200_NS_16	    4
#define CART_5200_32	    5
#define CART_5200_40	    6
#define CART_5200_64	    7
#define CART_5200_64_SWAP   8
#define CART_5200_128       9
#define CART_5200_256       10
#define CART_5200_512       11
#define CART_LAST_SUPPORTED 11

#define CTRL_NONE       0
#define CTRL_JOY        1
#define CTRL_SWAP       2
#define CTRL_FROG       3
#define CTRL_QBERT      4
#define CTRL_ROBO       5
#define CTRL_SR         6

#define DIGITAL         0
#define ANALOG          1

#define NO_FS           0x00       // Display all frames (DSi always uses this as it has faster CPU)
#define YES_FSL         0x03       // A lighter version of frameskip. Displays 3 of 4 frames.
#define YES_FSH         0x01       // A heavier version of frameskip. Displays every other frame.

#define X_FIRE          0
#define X_JUMP          1
#define X_PANUP         2
#define X_PANDN         3
#define X_PANU2         4
#define X_PAND2         5

#define MIN_0           0
#define MIN_5           1
#define MIN_10          2
#define MIN_15          3
#define MIN_20          4
#define MIN_25          5
#define MIN_30          6
#define MIN_35          7
#define MIN_40          8
#define MIN_45          9
#define MIN_50          10

#define MAX_160         0
#define MAX_165         1
#define MAX_170         2
#define MAX_175         3
#define MAX_180         4
#define MAX_185         5
#define MAX_190         6
#define MAX_195         7
#define MAX_200         8
#define MAX_205         9
#define MAX_210         10
#define MAX_215         11
#define MAX_220         12
#define MAX_225         13
#define MAX_230         14

#define CART_MAX_SIZE	(512 * 1024)    // 5200 Super Cart is the biggest we support

#define CART_CANT_OPEN		-1	/* Can't open cartridge image file */
#define CART_BAD_FORMAT		-2	/* Unknown cartridge format */
#define CART_BAD_CHECKSUM	-3	/* Warning: bad CART checksum */

int CART_Insert(const char *filename);
void CART_Remove(void);
void CART_Start(void);
int Util_flen(FILE *fp);

#endif /* _CARTRIDGE_H_ */
