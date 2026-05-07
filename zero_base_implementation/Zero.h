/*
    Header file for Zero384
*/

#ifndef _Zero.h_

#define _Zero.h_

#include <stdint.h>
#include <stdlib.h>

#define MAXROUNDS   12
#define W          128

// Zero structure. 12 words of 32 bits = 3 rows of 128 bits
typedef struct {
    uint32_t A[12];
} Zero_plain_state;


// Zero384 parameters
#define _state_size    384
#define _e1            69
#define _e2            38
#define _w1            1
#define _w2            50
#define _s             4
#define _t0            3
#define _t1            20
#define _t2            0

// Round constants c_i in hexadecimal (padded for 128-bit row)
#define _rc12    0x0C
#define _rc11    0x18
#define _rc10    0x15
#define _rc9     0x0F
#define _rc8     0x1E
#define _rc7     0x19
#define _rc6     0x17
#define _rc5     0x0B
#define _rc4     0x16
#define _rc3     0x09
#define _rc2     0x12
#define _rc1     0x01

// Non-bit interleaved RC's for w=128
#define _rcnb12  0x00000050
#define _rcnb11  0x00000140
#define _rcnb10  0x00000111
#define _rcnb9   0x00000055
#define _rcnb8   0x00000154
#define _rcnb7   0x00000141
#define _rcnb6   0x00000115
#define _rcnb5   0x00000045
#define _rcnb4   0x00000114
#define _rcnb3   0x00000041
#define _rcnb2   0x00000104
#define _rcnb1   0x00000001

#define ROTL32(a, offset)       ((((uint32_t)a) << ((offset)%32)) | (((uint32_t)a) >> ((32-(offset))%32)))

#endif