/*

Plain Zero implementation with making use of bit-interleaving. Unoptimized.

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
    printf("Little endian detected\n");
    if (length == (3*4*4)) {
        printf("Using direct assignment for full state\n");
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
        printf("Using memcpy for length %u\n", length);
        memcpy((unsigned char*)argstate+offset, argdata, length);
    }
#else
    #error "Not yet implemented"
#endif
}

static const uint32_t RC[MAXROUNDS] = {
    _rc12,
    _rc11,
    _rc10,
    _rc9,
    _rc8,
    _rc7,
    _rc6,
    _rc5,
    _rc4,
    _rc3,
    _rc2,
    _rc1
};


static inline void ROTL32Interleaved(uint32_t *row, int tau)
{
    /* 
        bit_interleaved rotation:
            word U_ζ moved to U_ζ' with ζ' = (ζ + offset) mod 4
    
        internal bit shift:
            (offset / 4) + 1 if ζ' < (offset mod 4)
            (offset / 4) if ζ' >= (offset mod 4)
    */
    
    int offset = tau % 4;
    int internal_rotation = tau / 4;

    uint32_t word0 = row[0];
    uint32_t word1 = row[1];
    uint32_t word2 = row[2];
    uint32_t word3 = row[3];

    int zeta0 = (0 + offset) % 4;
    row[zeta0] = ROTL32(word0, (zeta0 < offset) ? (internal_rotation + 1) : internal_rotation);

    int zeta1 = (1 + offset) % 4; 
    row[zeta1] = ROTL32(word1, (zeta1 < offset) ? (internal_rotation + 1) : internal_rotation);

    int zeta2 = (2 + offset) % 4;
    row[zeta2] = ROTL32(word2, (zeta2 < offset) ? (internal_rotation + 1) : internal_rotation);

    int zeta3 = (3 + offset) % 4;
    row[zeta3] = ROTL32(word3, (zeta3 < offset) ? (internal_rotation + 1) : internal_rotation);
}


/*
    Rho-east
    A1 ← A1<<<e1
    A2 ← A2<<<e2
*/

void Rho_east(Zero_plain_state *state){
    ROTL32Interleaved(&state->A[4], _e1);
    ROTL32Interleaved(&state->A[8], _e2);
}



static inline void copy_row4(uint32_t dst[4], const uint32_t src[4])
{
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
    dst[3] = src[3];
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

uint32_t    a00, a01, a02, a03;
uint32_t    a10, a11, a12, a13;
uint32_t    a20, a21, a22, a23;
uint32_t    v1, v2;

void state2Vars(Zero_plain_state *state){
    a00 = state->A[0+0]; a01 = state->A[0+1]; a02 = state->A[0+2]; a03 = state->A[0+3];
    a10 = state->A[4+0]; a11 = state->A[4+1]; a12 = state->A[4+2]; a13 = state->A[4+3];
    a20 = state->A[8+0]; a21 = state->A[8+1]; a22 = state->A[8+2]; a23 = state->A[8+3];
}

void vars2State(Zero_plain_state *state){
    state->A[0+0] = a00; state->A[0+1] = a01; state->A[0+2] = a02; state->A[0+3] = a03;
    state->A[4+0] = a10; state->A[4+1] = a11; state->A[4+2] = a12; state->A[4+3] = a13;
    state->A[8+0] = a20; state->A[8+1] = a21; state->A[8+2] = a22; state->A[8+3] = a23;
}
/*
    Theta
    p ← A0 + A1 + A2
    e ← (p<<<1) + (p<<<(s + 1))
    A0 ← A0 + e<<<(s · t0)
    A1 ← A1 + e<<<(s · t1)
    A2 ← A2 + e<<<(s · t2)
*/

void Theta(Zero_plain_state *state){

    // p ← A0 + A1 + A2
    uint32_t p[4];

    p[0] = state->A[0] ^ state->A[4] ^ state->A[8];
    p[1] = state->A[1] ^ state->A[5] ^ state->A[9];
    p[2] = state->A[2] ^ state->A[6] ^ state->A[10];
    p[3] = state->A[3] ^ state->A[7] ^ state->A[11];
    
    // e ← (p<<<1) + (p<<<(s + 1))
    uint32_t e[4], temp1[4], temp2[4];

    copy_row4(temp1, p);
    copy_row4(temp2, p);

    ROTL32Interleaved(temp1, 1);
    ROTL32Interleaved(temp2, _s + 1);
    e[0] = temp1[0] ^ temp2[0];
    e[1] = temp1[1] ^ temp2[1];
    e[2] = temp1[2] ^ temp2[2];
    e[3] = temp1[3] ^ temp2[3];

    // A0 ← A0 + e<<<(s · t0)
    uint32_t e_rot[4];
    copy_row4(e_rot, e);
    ROTL32Interleaved(e_rot, _s * _t0);
    state->A[0] ^= e_rot[0];
    state->A[1] ^= e_rot[1];
    state->A[2] ^= e_rot[2];
    state->A[3] ^= e_rot[3];
    
    // A1 ← A1 + e<<<(s · t1)
    copy_row4(e_rot, e);
    ROTL32Interleaved(e_rot, _s * _t1);
    state->A[4] ^= e_rot[0];
    state->A[5] ^= e_rot[1];
    state->A[6] ^= e_rot[2];
    state->A[7] ^= e_rot[3];
    
    // A2 ← A2 + e<<<(s · t2)
    copy_row4(e_rot, e);
    ROTL32Interleaved(e_rot, _s * _t2);
    state->A[8] ^= e_rot[0];
    state->A[9] ^= e_rot[1];
    state->A[10] ^= e_rot[2];
    state->A[11] ^= e_rot[3];
}

/*
    Rho_west
    A1 ← A1 <<< w1
    A2 ← A2 <<< w2
*/
void Rho_west(Zero_plain_state *state){
    ROTL32Interleaved(&state->A[4], _w1);
    ROTL32Interleaved(&state->A[8], _w2);
}

/*
    Iota[R_C]
    A0 ← A0 + C
*/
void Iota(Zero_plain_state *state, uint32_t RC){
    /*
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
    state->A[0] ^= (RC & 0x01) | ((RC & 0x04) >> 1) | ((RC & 0x10) >> 2); // Extracting the correct bit and shifting to end at the right position
                                                                       // (RC & 10) >> 2 extracts bit 4 of RC and shifts it 2 to end up at bit 2 of A[0]
    state->A[2] ^= ((RC & 0x02) >> 1) | ((RC & 0x08) >> 2);
}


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
void Chi(Zero_plain_state *state){

    for (int i = 0; i < 4; i++) {
        uint32_t a0 = state->A[0 + i];
        uint32_t a1 = state->A[4 + i];
        uint32_t a2 = state->A[8 + i];

        a0 ^= (~a1) & a2;
        a1 ^= (~a2) & a0;
        a2 ^= (~a0) & a1;

        state->A[0 + i] = a0;
        state->A[4 + i] = a1;
        state->A[8 + i] = a2;
    }
}


// Round
void Round(Zero_plain_state *state, uint32_t RC){
    Rho_east(state);
    Theta(state);
    Rho_west(state);
    Iota(state, RC);
    Chi(state);
}



// Permute
void Zero_plain_Permute_1round(Zero_plain_state *state)
{
    Round(state, RC[0]);
}

void Zero_plain_Permute_12rounds(Zero_plain_state *state)
{
    // DeclareVars; 
    // State2Vars;
    Round(state, RC[0]);
    Round(state, RC[1]);
    Round(state, RC[2]);
    Round(state, RC[3]);
    Round(state, RC[4]);
    Round(state, RC[5]);
    Round(state, RC[6]);
    Round(state, RC[7]);
    Round(state, RC[8]);
    Round(state, RC[9]);
    Round(state, RC[10]);
    Round(state, RC[11]);
    // Vars2State;
}

void show_round_constants_arm(int n_r)
{
    char buffer[100];
    for (int i = 1 - n_r; i <= 0; i++)
    {
        uint32_t RC_value = RC[i+(n_r -1)];
        sprintf(buffer, "RC[%d] = %08x\n", i, RC_value);
        send_USART_str(buffer);
    }
}

//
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

// See whether this works for bit-interleaved variant, in non-bitinterleaved it needs above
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

void test_bit_interleaving() {
    send_USART_str((unsigned char*)"\nbit-interleaving tests\n");

    uint32_t input_bits[4] = {0x0000000F, 0, 0, 0}; 
    uint32_t output_bits[4];
    bit_interleave_row(input_bits, output_bits);
    
    send_USART_str((unsigned char*)"Test with bits 0,1,2,3 set (Expected: each word has 0x1 at pos 0)\n");
    print_text("Input Bits:  ", input_bits, 4);
    print_text("Output Bits: ", output_bits, 4);

    send_USART_str((unsigned char*)"\nTesting with reconstructing \n");

    uint32_t original[4] = {0xC0FFEE12, 0xCAFEBABE, 0x01234567, 0xFEEDF00D};
    uint32_t interleaved[4];
    uint32_t reconstructed[4];


    bit_interleave_row(original, interleaved);
    
    bit_deinterleave_row(interleaved, reconstructed);

    print_text("Original:      ", original, 4);
    print_text("Interleaved:   ", interleaved, 4);
    print_text("Reconstructed: ", reconstructed, 4);
}

void test_rotation() {
    uint32_t row[4];
    char msg[128];

    send_USART_str((unsigned char*)"\n Rotation Tests \n");

    // TEST 1: (tau = 2)
    memset(row, 0, 16);
    row[0] = 0xAAAAAAAA; 
    ROTL32Interleaved(row, 2); // should move two full words, no internal
    sprintf(msg, "Test Tau=2: Word[2] expected 0xAAAAAAAA, Got: 0x%08X\n", (unsigned int)row[2]);
    send_USART_str((unsigned char*)msg);

    // TEST 2: (tau = 3)
    memset(row, 0, 16);
    row[1] = 0x00000001; 
    ROTL32Interleaved(row, 3); // should move 2 words and rotate 1 internal
    sprintf(msg, "Test Tau=3: Word[0] expected 0x00000002, Got: 0x%08X\n", (unsigned int)row[0]);
    send_USART_str((unsigned char*)msg);

    // TEST 3: (tau = 5)
    memset(row, 0, 16);
    row[3] = 0x00000001;
    ROTL32Interleaved(row, 5); // should move to word 0 and rotate 5/4 = 1 + 1 = 2
    sprintf(msg, "Test Tau=5: Word[0] expected 0x00000004, Got: 0x%08X\n", (unsigned int)row[0]);
    send_USART_str((unsigned char*)msg);

}

void test_state_after_every_function_one_round() {
    send_USART_str((unsigned char*)"\nTesting state after every function in one round\n");

    Zero_plain_state state;
    Zero_plain_initialize(&state);
    Zero_plain_OverwriteWithZeroes(&state, 48);
    uint8_t test_input[48] = {
        0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
        0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F, 
        0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F  
    };
    Zero_plain_OverwriteBytes(&state, test_input, 0, sizeof(test_input));

    print_state_ref_layout("Initial state: ", &state);

    Zero_plain_state bit_interleaved_state;
    bit_interleave_state(&state, bit_interleaved_state.A);
    print_state_ref_layout("Interleaved state: ", &bit_interleaved_state);

    Rho_east(&bit_interleaved_state);
    bit_deinterleave_state(bit_interleaved_state.A, &state);
    print_state_ref_layout("After Rho east de interleaved: ",&state);

    Theta(&bit_interleaved_state);
    bit_deinterleave_state(bit_interleaved_state.A, &state);
    print_state_ref_layout("After Theta de interleaved: ", &state);

    Rho_west(&bit_interleaved_state);
    bit_deinterleave_state(bit_interleaved_state.A, &state);
    print_state_ref_layout("After Rho west de interleaved: ", &state);

    Iota(&bit_interleaved_state, RC[0]);
    bit_deinterleave_state(bit_interleaved_state.A, &state);
    print_state_ref_layout("After Iota de interleaved: ", &state);

    Chi(&bit_interleaved_state);
    bit_deinterleave_state(bit_interleaved_state.A, &state);
    print_state_ref_layout("After Chi de interleaved: ", &state);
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
    uint8_t test_input[48] = {
        0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
        0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F, 
        0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F  
    };
    Zero_plain_OverwriteBytes(&state, test_input, 0, sizeof(test_input));

    uint32_t interleaved_words[12];

    print_state_ref_layout("Original state: " , &state);

    Zero_plain_state bit_interleaved_state;
    bit_interleave_state(&state, bit_interleaved_state.A);
    
    print_state_ref_layout("Interleaved state: ", &bit_interleaved_state);

    // show_round_constants_arm(12);

    oldcount = DWT_CYCCNT;
    Zero_plain_Permute_12rounds(&bit_interleaved_state);
    cyclecount = DWT_CYCCNT-oldcount;

    print_state_ref_layout("Ciphertext after permuting: " ,&bit_interleaved_state);

    bit_deinterleave_state(bit_interleaved_state.A, &state);
    print_state_ref_layout("Deinterleaved ciphertext: ", &state);

    sprintf(buffer, "Cyclecount: %d", cyclecount);
    send_USART_str(buffer);

    // test_state_after_every_function_one_round();

    // test_bit_interleaving();
    // test_rotation();

    while(1);
    
    return 0;
}