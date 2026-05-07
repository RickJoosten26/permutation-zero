/*

Plain Zero implementation without making use of bit-interleaving yet.

*/

#include "Zero.h"
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "common/stm32wrapper.h"

void Zero_plain_initialize(Zero_plain_state *state)
{
    memset(state, 0, sizeof(Zero_plain_state));
}

// Overwritebytes with zero
void Zero_plain_OverwriteWithZeroes(Zero_plain_state *argstate, unsigned int byteCount)
{
    #if (PLATFORM_BYTE_ORDER == IS_LITTLE_ENDIAN)
        memset(argstate, 0, byteCount);
    #else
        #error "Not yet implemented"
    #endif
}

// Overwrite bytes
void Zero_plain_OverwriteBytes(Zero_plain_state *argstate, const unsigned char *argdata, unsigned int offset, unsigned int length)
{
#if (PLATFORM_BYTE_ORDER == IS_LITTLE_ENDIAN)
    if (length == (3*4*4)) {
        uint32_t *state = argstate->A;
        uint32_t *data = (uint32_t *)argdata;
        state[0] = data[0];
        state[1] = data[1];
        state[2] = data[2];
        state[3] = data[3];
        state[4] = data[4];
        state[5] = data[5];
        state[6] = data[6];
        state[7] = data[7];
        state[8] = data[8];
        state[9] = data[9];
        state[10] = data[10];
        state[11] = data[11];
    }
    else{
        memcpy((unsigned char*)argstate+offset, argdata, length);
    }
#else
    #error "Not yet implemented"
#endif
}


#define    DeclareVars  uint32_t    a00, a01, a02, a03; \
                        uint32_t    a10, a11, a12, a13; \
                        uint32_t    a20, a21, a22, a23; \
                        uint32_t    v1, v2

#define    State2Vars   a00 = state->A[0+0], a01 = state->A[0+1], a02 = state->A[0+2], a03 = state->A[0+3]; \
                        a10 = state->A[4+0], a11 = state->A[4+1], a12 = state->A[4+2], a13 = state->A[4+3]; \
                        a20 = state->A[8+0], a21 = state->A[8+1], a22 = state->A[8+2], a23 = state->A[8+3]

#define    Vars2State   state->A[0+0] = a00, state->A[0+1] = a01, state->A[0+2] = a02, state->A[0+3] = a03; \
                        state->A[4+0] = a10, state->A[4+1] = a11, state->A[4+2] = a12, state->A[4+3] = a13; \
                        state->A[8+0] = a20, state->A[8+1] = a21, state->A[8+2] = a22, state->A[8+3] = a23


/*
    Rho-east
    A1 ← A1<<<e1
    A2 ← A2<<<e2

  For bit interleaved rotation: e1 = 69 and e2 = 38

    Thus for A1 <<< e1:
    offset = 69 % 4 = 1
    internal_rotation = 69 / 4 = 17
    zeta0 = 0 + offset % 4 = 1 = offset
    zeta1 = 1 + offset % 4 = 2 > offset
    zeta2 = 2 + offset % 4 = 3 > offset
    zeta3 = 3 + offset % 4 = 0 < offset, so internal_rotation + 1
    Therefore, all words move one word to the right and rotate 17 internal bits. Only the new word 0 rotates 18 internal bits.

    For A2 <<< e2:
    offset = 38 % 4 = 2
    internal_rotation = 9
    zeta0 = 0 + 2 % 4 = 2 = offset
    zeta1 = 1 + 2 % 4 = 3 > offset
    zeta2 = 2 + 2 % 4 = 0 < offset
    zeta3 = 3 + 2 % 4 = 1 < offset
    Therefore, all words move 2 words to the right. New words 2 and 3 rotate 9 internal bits and new words 0 and 1 rotate 10 internal bits.
*/

#define Rho_east()          \
                    v1 = a13;    \
                    a13 = ROTL32(a12, 17); \
                    a12 = ROTL32(a11, 17); \
                    a11 = ROTL32(a10, 17); \
                    a10 = ROTL32(v1, 18);  \
                    v1 = a22;              \
                    v2 = a23;              \
                    a22 = ROTL32(a20, 9);  \
                    a23 = ROTL32(a21, 9);  \
                    a20 = ROTL32(v1, 10);  \
                    a21 = ROTL32(v2, 10)


/*
    Theta
    p ← A0 + A1 + A2
    e ← (p<<<1) + (p<<<(s + 1))
    A0 ← A0 + e<<<(s · t0)
    A1 ← A1 + e<<<(s · t1)
    A2 ← A2 + e<<<(s · t2)

    Since we use bit-interleaving, we need to calculate the word shift and internal rotations.
    For e ← (p<<<1) + (p<<<(s + 1)) we get
    Tau = 1; offset=1; internal_shift=0
    Then only zeta3 will have one internal shift and all words move one word to the right.
    
    Tau=5;offset=1;internal_shift=1
    Then all words will move one word to the right and rotate 1 bit internally, except for zeta3, which moves 2.

    Thus in both shifts, we shift the previous word. E.g. for e0 we use p3 for both shifts. 
    For e1, e2, e3 we only need 1 shift and we use p0, p1 and p2 respectively

    For 
    A0 ← A0 + e<<<(s · t0)
    A1 ← A1 + e<<<(s · t1)
    A2 ← A2 + e<<<(s · t2)
    We get:
    Each row tau is a multiple of 4 (as s=4), word_shift = 0
    Thanks to this, there will also not be any extra internal rotation as zeta + 0 < 0 is impossible. So we only need to calculate the internal rotations:
    s*t0 / 4 = 4*3 /4 = 3
    s*t1 / 4 = 4*20 /4 = 20
    s*t2 / 4 = 4*0 /4 = 0
*/
#define Theta() \
    v1 = a03 ^ a13 ^ a23;  /* p3 */ \
    v2 = a00 ^ a10 ^ a20;  /* p0 */ \
    \
    v1 = ROTL32(v1, 1) ^ ROTL32(v1, 2); /* e0 = (p3 <<< 1) + (p3 <<< 2) */ \
    a00 ^= ROTL32(v1, 3); /* a00 = a00 + e0 <<< (s * t0) */ \
    a10 ^= ROTL32(v1, 20); /* a10 = a10 + e0 <<< (s * t1) */ \
    a20 ^= v1; /* a20 = a20 + e0 <<< (s * t0) */ \
    \
    v1 = a01 ^ a11 ^ a21; /* p1 */ \
    v2 = v2 ^ ROTL32(v2, 1); /* e1 = (p0 + (p0 <<< 1)) */ \
    a01 ^= ROTL32(v2, 3); /* a01 = a01 + e1 <<< (s * t0) */ \
    a11 ^= ROTL32(v2, 20); /* .. */ \
    a21 ^= v2; \
    \
    v2 = a02 ^ a12 ^ a22; /* p2 */ \
    v1 = v1 ^ ROTL32(v1, 1); /* e2 = (p1 + (p1 <<< 1)) */ \
    a02 ^= ROTL32(v1, 3); \
    a12 ^= ROTL32(v1, 20); \
    a22 ^= v1; \
    \
    v2 = v2 ^ ROTL32(v2, 1); /* e3 = (p2 + (p2 <<< 1)) */ \
    a03 ^= ROTL32(v2, 3); \
    a13 ^= ROTL32(v2, 20); \
    a23 ^= v2   


/*
    Rho_west
    A1 ← A1 <<< w1
    A2 ← A2 <<< w2

    For bit interleaved rotation: w1 = 1 and w2 = 50
    Thus for A1 <<< w1:
    offset = 1 % 4 = 1
    internal_rotation = 1/4 = 0
    zeta0 = 1 = offset
    zeta1 = 2 > offset
    zeta2 = 3 > offset
    zeta3 = 0 < offset, thus internal_rotation + 1
    Therefore, all words move 1 word to the right and the new word0 rotates 1 internal bit

    For A2 <<< w2
    offset = 50 % 4 = 2
    internal_rotation = 50 / 4 = 12
    zeta0 = 2 = offset
    zeta1 = 3 > offset
    zeta2 = 0 < offset
    zeta3 = 1 < offset
    Therefore, all words move 2 words to the right and new words 2 and 3 rotate 12 internal bits, while new words 0 and 1 rotate 13 internal bits
*/

#define Rho_west()                          \
                    v1 = a13;               \
                    a13 = a12;              \
                    a12 = a11;              \
                    a11 = a10;              \
                    a10 = ROTL32(v1, 1);    \
                    v1 = a22;                \
                    v2 = a23;                \
                    a22 = ROTL32(a20, 12);   \
                    a23 = ROTL32(a21, 12);   \
                    a20 = ROTL32(v1, 13);    \
                    a21 = ROTL32(v2, 13)    \

/*
    Iota[R_C]
    A0 ← A0 + C

    From paper: "If w ∈ {128, 256}, it is padded with
        zeroes to a string S of 64 bits. Then Ci 107 in bit-interleaved representation has string S as
        its Ci[0] and the other words of Ci are 0."

        Meaning, it is spread into the even bits 0 2 4 6 and 8
        Since we have interleaving factor 4, these bits are mapped to words:
        0 mod 4 = 0
        2 mod 4 = 2
        4 mod 4 = 0
        6 mod 4 = 2
        8 mod 4 = 0

        And internal bits:
        0 / 4 = 0
        2 / 4 = 0 
        4 / 4 = 1
        6 / 4 = 1
        8 / 4 = 2

        Corresponding to:
*/
#define Iota(__rc)  a00 ^= ( (__rc & 0x01) | ((__rc & 0x04) >> 1) | ((__rc & 0x10) >> 2) ); \
                    a02 ^= ( ((__rc & 0x02) >> 1) | ((__rc & 0x08) >> 2) )


/*
    Chi
    B0 ← ~A1 · A2
    B1 ← ~A2 · A0
    B2 ← ~A0 · A1
    Ay ← Ay + By for y ∈ {0, 1, 2}

    In reference code:
        A[0] ^= ~A[1] & A[2];
        A[1] ^= ~A[2] & A[0];
        A[2] ^= ~A[0] & A[1];
*/
#define Chi()                               \
                    a00 ^= ~a10 & a20;      \
                    a10 ^= ~a20 & a00;      \
                    a20 ^= ~a00 & a10;      \
                                            \
                    a01 ^= ~a11 & a21;      \
                    a11 ^= ~a21 & a01;      \
                    a21 ^= ~a01 & a11;      \
                                            \
                    a02 ^= ~a12 & a22;      \
                    a12 ^= ~a22 & a02;      \
                    a22 ^= ~a02 & a12;      \
                                            \
                    a03 ^= ~a13 & a23;      \
                    a13 ^= ~a23 & a03;      \
                    a23 ^= ~a03 & a13


// Round
#define Round(__rc)             \
        Rho_east();             \
        Theta();                \
        Rho_west();             \
        Iota(__rc);             \
        Chi()


// Permute
void Zero_plain_Permute_1round(Zero_plain_state *state)
{
    DeclareVars;
    State2Vars;
    Round(_rc12);
    Vars2State;
}

void Zero_plain_Permute_12rounds(Zero_plain_state *state)
{
    DeclareVars; 
    State2Vars;
    
    Round(_rc12);
    Round(_rc11);
    Round(_rc10);
    Round(_rc9);
    Round(_rc8);
    Round(_rc7);
    Round(_rc6);
    Round(_rc5);
    Round(_rc4);
    Round(_rc3);
    Round(_rc2);
    Round(_rc1);

    Vars2State;
}

// Helper for printing the state in the layout of the reference code to ensure correctness.
static inline uint32_t get_row_bit(const Zero_plain_state *state, int y, int x)
{
    int word = y*4 + (x / 32); // which of the 4 words in row y
    int bit  = x % 32; // which bit within that word
    return (state->A[word] >> bit) & 1u; // extract the bit using shift and mask
}

// Print state in reference layout, for comparison with reference implementation (look at state_to_bitstring in zero.hpp)
void print_state_ref_layout(const char* title, const Zero_plain_state *state)
{
    uint8_t out[48] = {0};

    const int w = 128;
    const int s = 2; 
    const int m = 64;

    for (int y = 0; y < 3; y++) {
        for (int x = 0; x < w; x++) {
            int i = w*y + m*(x % s) + (x / s); // index in output byte array

            uint32_t bit = get_row_bit(state, y, x); // get bit at (y,x)
            if (bit) {
                out[i / 8] |= (uint8_t)(1u << (i % 8)); // set bit in output byte array using byte index and bit index within byte
            }
        }
    }

    // Print USART format
    send_USART_str((unsigned char*)title);
    char buf[200];
    char *p = buf;
    for (int i = 0; i < 48; i++) {
        p += sprintf(p, "%02x", out[i]);
        if (i != 47){
            *p = ' ';
            *p++;
        }
    }
    *p = '\0';
    send_USART_str((unsigned char*)buf);
}

void print_text(const char* title, uint32_t* text, int length) {
    char buf[32];
    send_USART_str((unsigned char*)title);
    for(int i=0;i<length;i++){
        snprintf(buf, sizeof(buf), "%08x ", (unsigned int)text[i]);
        send_USART_str((unsigned char*)buf);
    }
    send_USART_str((unsigned char*)"\n");
}

/*
   For j ∈ {0, ..., 31} and i ∈ {0, 1, 2, 3}
    w_i[j] = r[4j + i]
    with r[z] denotes bit position z in r

    For example: when z = 5, we have j = 1 and i = 1, so bit 5 of the input row goes to bit 1 of output word 1
*/
static inline void bit_interleave_row(const uint32_t *input_row, uint32_t *output_words){
    output_words[0] = output_words[1] = output_words[2] = output_words[3] = 0;

    for(int z = 0; z < 128; z++){
        uint32_t bit_val = (input_row[z / 32] >> (z % 32)) & 1u; // extract bit z from input row (r[4j + i])
        int output_word = z % 4; // output word to set bit in (w_i)
        int output_bit = z / 4; // bit to set in output word (w_i[j])
        output_words[output_word] |= (bit_val << output_bit); // set the bit in the correct output word
    }
}

static inline void bit_interleave_state(const Zero_plain_state *input_state, uint32_t output_words[12]){
    for(int row = 0; row < 3; row++){
        const uint32_t *input_row = &input_state->A[row*4]; // pointer to the start of row y in input state
        uint32_t *output_row_words = &output_words[row*4]; // pointer to the start of row y in output words
        bit_interleave_row(input_row, output_row_words);
    }
}

static inline void bit_deinterleave_row(const uint32_t *input_words, uint32_t *output_row){
    output_row[0] = output_row[1] = output_row[2] = output_row[3] = 0;

    for(int z = 0; z < 128; z++){
        int input_word = z % 4; //input word to read bit from
        int input_bit = z / 4; // bit to read from input word
        uint32_t bit_val = (input_words[input_word] >> input_bit) & 1u; // extract the bit from the correct input word
        output_row[z / 32] |= (bit_val << (z % 32)); // set the bit in the correct position in the output row
    }
}

static inline void bit_deinterleave_state(const uint32_t input_words[12], Zero_plain_state *output_state){
    for(int row = 0; row < 3; row++){
        const uint32_t *input_row_words = &input_words[row*4]; // pointer to the start of row y in input words
        uint32_t *output_row = &output_state->A[row*4]; // pointer to the start of row y in output state
        bit_deinterleave_row(input_row_words, output_row);
    }
}

void test_state_after_every_function_one_round() {
    send_USART_str((unsigned char*)"\nTesting state after every function in one round\n");

    Zero_plain_state ref_state;
    Zero_plain_state bit_interleaved_state;
    Zero_plain_state *state = &bit_interleaved_state; 

    uint8_t test_input[48] = {
        0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
        0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F, 
        0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F  
    };
    
    Zero_plain_initialize(&ref_state);
    Zero_plain_OverwriteBytes(&ref_state, test_input, 0, 48);
    bit_interleave_state(&ref_state, bit_interleaved_state.A);

    print_state_ref_layout("Initial:     ", &ref_state);
    print_state_ref_layout("Bit interleaved state:   ", &bit_interleaved_state);

    DeclareVars;

    State2Vars;
    Rho_east();
    Vars2State;
    bit_deinterleave_state(bit_interleaved_state.A, &ref_state);
    print_state_ref_layout("After Rho_E: ", &ref_state);

    State2Vars;
    Theta();
    Vars2State;
    bit_deinterleave_state(bit_interleaved_state.A, &ref_state);
    print_state_ref_layout("After Theta: ", &ref_state);

    State2Vars;
    Rho_west();
    Vars2State;
    bit_deinterleave_state(bit_interleaved_state.A, &ref_state);
    print_state_ref_layout("After Rho_W: ", &ref_state);

    State2Vars;
    Iota(_rc12);
    Vars2State;
    bit_deinterleave_state(bit_interleaved_state.A, &ref_state);
    print_state_ref_layout("After Iota:  ", &ref_state);

    State2Vars;
    Chi();
    Vars2State;
    bit_deinterleave_state(bit_interleaved_state.A, &ref_state);
    print_state_ref_layout("After Chi:   ", &ref_state);
}



int main(void){

    clock_setup();
    gpio_setup();
    usart_setup(115200);

    dwt_enable_cycle_counter();

    SCS_DEMCR |= SCS_DEMCR_TRCENA;
    DWT_CYCCNT = 0;
    DWT_CTRL |= DWT_CTRL_CYCCNTENA;

    char buffer[108];
    unsigned int oldcount, cyclecount;

    Zero_plain_state state;

    Zero_plain_initialize(&state);
    Zero_plain_OverwriteWithZeroes(&state, 48);
    // uint8_t test_input[48] = {
    //     0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
    //     0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F, 
    //     0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F  
    // };
    // Zero_plain_OverwriteBytes(&state, test_input, 0, sizeof(test_input));

    uint32_t interleaved_words[12];

    print_state_ref_layout("Original state: " , &state);

    Zero_plain_state bit_interleaved_state;
    bit_interleave_state(&state, bit_interleaved_state.A);
    
    print_state_ref_layout("Interleaved state: ", &bit_interleaved_state);

    oldcount = DWT_CYCCNT;
    Zero_plain_Permute_12rounds(&bit_interleaved_state);
    // Zero_plain_Permute_1round(&bit_interleaved_state);
    cyclecount = DWT_CYCCNT-oldcount;

    print_state_ref_layout("Ciphertext after permuting: " ,&bit_interleaved_state);

    bit_deinterleave_state(bit_interleaved_state.A, &state);
    print_state_ref_layout("Deinterleaved ciphertext: ", &state);

    sprintf(buffer, "Cyclecount: %d", cyclecount);
    send_USART_str(buffer);

    // test_state_after_every_function_one_round();

    while(1);
    
    return 0;
}