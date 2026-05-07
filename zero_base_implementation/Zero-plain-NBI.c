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

// Overwrite state bytes with zeroes
void Zero_plain_OverwriteWithZeroes(Zero_plain_state *argstate, unsigned int byteCount)
{
    #if (PLATFORM_BYTE_ORDER == IS_LITTLE_ENDIAN)
        memset(argstate, 0, byteCount);
    #else
        #error "Not yet implemented"
    #endif
}

// Overwrite state bytes with input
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
    _rcnb12,
    _rcnb11,
    _rcnb10,
    _rcnb9,
    _rcnb8,
    _rcnb7,
    _rcnb6,
    _rcnb5,
    _rcnb4,
    _rcnb3,
    _rcnb2,
    _rcnb1
};

// Rotate a 128-bit row (4 uint32_t words) left by 'offset' bits

static void ROTL128(uint32_t *row, int offset)
{
    offset %= W; // row length
    if (offset == 0) return; // No shift needed

    int word_shift = offset / 32; // number of whole 32-bit words to shift
    int bit_shift  = offset % 32; // remaining bit shift within words
    uint32_t temp[4];

    for (int i = 0; i < 4; i++) {
        int p = (i - word_shift + 4) % 4; // index of source word after word shift

        if (bit_shift == 0) {
            temp[i] = row[p]; // no bit shift needed
        } else {
            int pw = (p + 3) % 4; // index of previous word for bit wrap-around
            temp[i] = (row[p] << bit_shift) | (row[pw] >> (32 - bit_shift)); // combine shifted parts
        }
    }

    row[0] = temp[0];
    row[1] = temp[1];
    row[2] = temp[2];
    row[3] = temp[3];
}

/*
    Rho-east
    A1 ← A1<<<e1
    A2 ← A2<<<e2
*/

void Rho_east(Zero_plain_state *state){
    ROTL128(&state->A[4], _e1);
    ROTL128(&state->A[8], _e2);
}



static inline void copy_row4(uint32_t dst[4], const uint32_t src[4])
{
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
    dst[3] = src[3];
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

    ROTL128(temp1, 1);
    ROTL128(temp2, _s + 1);
    e[0] = temp1[0] ^ temp2[0];
    e[1] = temp1[1] ^ temp2[1];
    e[2] = temp1[2] ^ temp2[2];
    e[3] = temp1[3] ^ temp2[3];

    // A0 ← A0 + e<<<(s · t0)
    uint32_t e_rot[4];
    copy_row4(e_rot, e);
    ROTL128(e_rot, _s * _t0);
    state->A[0] ^= e_rot[0];
    state->A[1] ^= e_rot[1];
    state->A[2] ^= e_rot[2];
    state->A[3] ^= e_rot[3];
    
    // A1 ← A1 + e<<<(s · t1)
    copy_row4(e_rot, e);
    ROTL128(e_rot, _s * _t1);
    state->A[4] ^= e_rot[0];
    state->A[5] ^= e_rot[1];
    state->A[6] ^= e_rot[2];
    state->A[7] ^= e_rot[3];
    
    // A2 ← A2 + e<<<(s · t2)
    copy_row4(e_rot, e);
    ROTL128(e_rot, _s * _t2);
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
    ROTL128(&state->A[4], _w1);
    ROTL128(&state->A[8], _w2);
}

/*
 Non bit-interleaved representation spreads round constant's 5 bits into even bits of a 32-bit word
 Explained: bit 0 of input goes to bit 0 of output, bit 1 of input goes to bit 2 of output, bit 2 of input goes to bit 4 of output, etc.
 Example (from reference paper): RC[-3] = 0x16 (decimal 22, binary 10110) becomes 0x114 (binary 0001 0001 0100)
 */
static inline uint32_t spread5_to_even_bits(uint32_t q)
{
    uint32_t c = 0;
    for (uint32_t i = 0; i < 5; i++) { // for each bit in q
        if (q & (1u << i)){ // if bit i of q is set
            c |= (1u << (2u * i)); // set bit 2*i of c
        }
    }
    return c; 
}

/*
    Iota[R_C]
    A0 ← A0 + C
*/
void Iota(Zero_plain_state *state, uint32_t RC){
    state->A[0] ^= RC;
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
}

void show_round_constants_c(int n_r)
{
    for (int i = 1 - n_r; i <= 0; i++)
    {
        uint32_t RC_value = RC[i+(n_r -1)];
        printf("RC[%d] = %08x\n", i, spread5_to_even_bits(RC_value));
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

void test_state_after_every_function_one_round(){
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

    send_USART_str((unsigned char*)"Initial state: ");
    print_state_ref_layout("Initial state: ", &state);

    Rho_east(&state);
    print_state_ref_layout("After Rho east: ",&state);

    Theta(&state);
    print_state_ref_layout("After Theta: ", &state);

    Rho_west(&state);
    print_state_ref_layout("After Rho west: ", &state);

    Iota(&state, RC[0]);
    print_state_ref_layout("After Iota: ", &state);

    Chi(&state);
    print_state_ref_layout("After Chi: ", &state);

}



int main(void){

    clock_setup();
    gpio_setup();
    usart_setup(115200);

    SCS_DEMCR |= SCS_DEMCR_TRCENA;
    DWT_CYCCNT = 0;
    DWT_CTRL |= DWT_CTRL_CYCCNTENA;

    char buffer[108];
    unsigned int oldcount, cyclecount;

    Zero_plain_state state;

    Zero_plain_initialize(&state);
    Zero_plain_OverwriteWithZeroes(&state, 48);
    print_state_ref_layout("Plaintext: ", &state);


    // uint8_t in[48] = {0,2,0,0,1,2,3,1,2,4,1,2,5,1,2,6,0,0,0,0,1,2,3,1,2,4,1,2,5,1,2,6,0,0,0,0,1,2,3,1,2,4,1,2,5,1,2,6};
    // Zero_plain_OverwriteBytes(&state, in, 0, sizeof(in)); // Load input into state
    // test rotation

    show_round_constants_c(12);

    oldcount = DWT_CYCCNT;
    Zero_plain_Permute_12rounds(&state);
    cyclecount = DWT_CYCCNT-oldcount;

    print_state_ref_layout("Ciphertext: ",  &state);

    sprintf(buffer, "Cyclecount: %d", cyclecount);
    send_USART_str(buffer);

    // Test with an input

    Zero_plain_state input_state;

    Zero_plain_initialize(&state);
    uint8_t test_input[48] = {
        0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
        0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F, 
        0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F  
    };
    Zero_plain_OverwriteBytes(&state, test_input, 0, sizeof(test_input));
    send_USART_str((unsigned char*)"Test with input \n");
    print_state_ref_layout("Plaintext: ", &state);
    oldcount = DWT_CYCCNT;
    Zero_plain_Permute_12rounds(&state);
    cyclecount = DWT_CYCCNT-oldcount;
    print_state_ref_layout("Ciphertext: ", &state);

    sprintf(buffer, "Cyclecount: %d", cyclecount);
    send_USART_str(buffer);

    test_state_after_every_function_one_round();

    while(1);
    
    return 0;
}