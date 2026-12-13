/* Copyright (C) <2026>
 * Lorenzo Casalino <lorenzo.casalino@inria.fr>
 * Yves Sidi <yves.sidi@inria.fr>
 * Rubén Salvador <ruben.salvador@inria.fr>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Affero General Public License as
 * published by the Free Software Foundation, either version 3 of the
 * License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Affero General Public License for more details.
 *
 * You should have received a copy of the GNU Affero General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 *
 * Command and control interface. It implements the API to test and evaluate the
 * software implementations from the python tools in 'tools'.
 */

#include <stdbool.h>
#include <stdint.h>

#define XSTR(S) STR(S)
#define STR(S) #S

#include "hal.h"
#include "simpleserial.h"
#include "stm32f3xx.h"

#include "masked_dotprod.h"

#if defined(TEST_CNN) && defined(CNN_DEFS)
#include "types.h"
#include XSTR(CNN_DEFS)
#endif

#ifndef PROGRAM
#error "Undefined PROGRAM macro. Check `makefile.make` for more information."
#endif

#ifndef CNN_VERSION
#error "Undefined CNN_VERSION macro. Check `makefile.make` for more information."
#endif

#ifndef GADGET_VERSION
#error "Undefined GADGET_VERSION macro. Check `makefile.make` for more information."
#endif

#ifdef TEST_GADGET
# ifdef MASKED_GADGET
# define run_dotprod masked_dotprod
# else  /* IS_MASKED */
# define run_dotprod _dotprod_f
# endif
#endif

/*
 * The definition of the 'xoroshiro128plusplus' PRNG, developed by
 * David Blackman and Sebastiano Vigna
 * URL: https://prng.di.unimi.it/xoshiro128plusplus.c
 *
 * Two independent PRNG states are used:
 *
 *   - s_mask: randomness for shares and output random_word;
 *   - s_data: randomness for random TVLA inputs.
 *
 * This avoids deriving the random input value and its mask from consecutive
 * outputs of the same PRNG state.
 */
static uint32_t s_mask[4] = {0x23465fea, 0x4e55bb12, 0x1294ceff, 0x45324654};
static uint32_t s_data[4] = {0xa1739f12, 0x91e10da5, 0x53c7b341, 0x7f4a7c15};

static inline uint32_t rotl(const uint32_t x, int k) {
  return (x << k) | (x >> (32 - k));
}

static uint32_t prng_next(uint32_t state[4]) {
  const uint32_t result = rotl(state[0] + state[3], 7) + state[0];

  const uint32_t t = state[1] << 9;

  state[2] ^= state[0];
  state[3] ^= state[1];
  state[1] ^= state[2];
  state[0] ^= state[3];

  state[2] ^= t;

  state[3] = rotl(state[3], 11);

  return result;
}

uint32_t next(void) {
#ifdef PRNG_ON
  return prng_next(s_mask);
#else
  return 0x00;
#endif
}

uint32_t next2(void) {
  return prng_next(s_data);
}

#if defined(TEST_CNN) && defined(MASKED_CNN) || defined(TEST_GADGET)
static masked_input_t input;
#else
static fixed_point_t input[IN_DIM * IN_DIM * IN_CHANNELS] = { 0x00 };
#endif

static masked_elem_t output;
#ifdef TEST_GADGET
static uint32_t fixed_inputs[DOTPROD_N] = { 0x00 };
static uint32_t fixed_weights[DOTPROD_N] = { 0x00 };
#else /* TEST_CNN */
static uint32_t fixed_inputs[IN_DIM * IN_DIM] = { 0x00 };
#endif

#ifdef TEST_GADGET
uint8_t get_weights(uint8_t cmd, uint8_t scmd, uint8_t len, uint8_t *data)
{
  for (uint32_t i = 0; i < len; ++i) {
    fixed_weights[i] = (uint32_t)(int32_t)(int8_t)data[i];
  }
  return 0x00;
}
#endif

uint8_t get_fixed_inputs(uint8_t cmd, uint8_t scmd, uint8_t len, uint8_t *data)
{
  for (uint32_t i = 0; i < len; ++i) {
    fixed_inputs[i] = (uint32_t)(int32_t)(int8_t)data[i];
  }
  return 0x00;
}


static void masked_dotprod_prepare_from_data(uint8_t *data)
{
#if defined(TEST_GADGET)
  for (uint32_t i = 0; i < DOTPROD_N; ++i) {
    const uint32_t input_value =
        (uint32_t)(int32_t)(int8_t)data[i];

    input.inputs[i].s1 = next();
    input.inputs[i].s0 = input_value - input.inputs[i].s1;

    input.weights[i].s1 = next();
    input.weights[i].s0 = fixed_weights[i] - input.weights[i].s1;
  }

  input.random_word = next();
#elif defined(TEST_CNN)

# ifdef MASKED_CNN
  mask_inputs(data);
  mask_weights();
# else /* !MASKED_CNN */
  memcpy(input, data, IN_DIM * IN_DIM);
# endif
#else
#error "Undefined program to test"
#endif
}

/*
 * Pipelined single-command protocol.
 *
 * First r(input_0):
 *   prepares input_0 only, no measured trigger.
 *
 * Then each measured command r(input_{i+1}):
 *   measures already-prepared input_i,
 *   then prepares input_{i+1} for the next trace.
 *
 * This keeps one command per captured trace while separating preparation of
 * the measured input from its trigger window.
 */
static bool s_pipeline_valid = false;

/*
 * Effective number of coefficients processed by the gadget.
 *
 * DOTPROD_N remains the compile-time storage capacity.
 * s_effective_n is the runtime dot-product length used for functional tests.
 */
static unsigned int s_effective_n = DOTPROD_N;


/*
 * Functional-test command:
 * set the effective runtime dot-product length.
 *
 * Payload: n as a 16-bit little-endian integer.
 */
uint8_t set_effective_n(
    uint8_t cmd,
    uint8_t scmd,
    uint8_t len,
    uint8_t *data
)
{
    (void)cmd;
    (void)scmd;

    uint8_t ack = 0x00;

    if (len != 2) {
        ack = 0x01;
        simpleserial_put('n', 1, &ack);
        return 0x01;
    }

    unsigned int n =
        (unsigned int)data[0] |
        ((unsigned int)data[1] << 8);

    if (n == 0 || n > DOTPROD_N) {
        ack = 0x01;
        simpleserial_put('n', 1, &ack);
        return 0x01;
    }

    s_effective_n = n;

    /*
     * Restart the pipeline so that the next 'r' command only prepares
     * its input. The following 'r' command performs the measurement.
     */
    s_pipeline_valid = false;

    simpleserial_put('r', 1, &ack);

    return 0x00;
}


/*
 * Functional-test command:
 * return the two 32-bit output shares as 8 little-endian bytes.
 */
uint8_t get_dotprod_result(
    uint8_t cmd,
    uint8_t scmd,
    uint8_t len,
    uint8_t *data
)
{
    (void)cmd;
    (void)scmd;
    (void)len;
    (void)data;

    uint32_t s0 = output.s0;
    uint32_t s1 = output.s1;

    uint8_t response[8];

    response[0] = (uint8_t)(s0);
    response[1] = (uint8_t)(s0 >> 8);
    response[2] = (uint8_t)(s0 >> 16);
    response[3] = (uint8_t)(s0 >> 24);

    response[4] = (uint8_t)(s1);
    response[5] = (uint8_t)(s1 >> 8);
    response[6] = (uint8_t)(s1 >> 16);
    response[7] = (uint8_t)(s1 >> 24);

    simpleserial_put('r', 8, response);

    return 0x00;
}


uint8_t masked_dotprod_run(uint8_t cmd, uint8_t scmd, uint8_t len, uint8_t *data)
{
    (void)cmd;
    (void)scmd;

    uint8_t ack = 0x00;

#if defined(TEST_GADGET)
    if (len != DOTPROD_N) {
#elif defined(TEST_CNN)
    if (len != (IN_DIM * IN_DIM)) {
#else
#error "Undefined program to test"
#endif
        ack = 0x01;
        simpleserial_put('r', 1, &ack);
        return 0x01;
    }

    if (s_pipeline_valid) {
        trigger_high();
#if defined(TEST_GADGET)
        run_dotprod(&output, &input, s_effective_n);
#elif defined(TEST_CNN)
        run_inference(&output, &input);
#else
#error "Undefined program to test"
#endif
        trigger_low();
    }

    masked_dotprod_prepare_from_data(data);
    s_pipeline_valid = true;

    simpleserial_put('r', 1, &ack);

    return 0x00;
}



uint8_t get_prng_status(uint8_t cmd, uint8_t scmd, uint8_t len, uint8_t *data)
{
#ifdef PRNG_ON
  uint8_t status = 1;
#else
  uint8_t status = 0;
#endif
  simpleserial_put('r', 1, &status);
  return 0x00;
}

uint8_t get_timing(uint8_t cmd, uint8_t scmd, uint8_t len, uint8_t *data)
{
  DWT->CYCCNT = 0;
#if defined(TEST_GADGET)
  run_dotprod(&output, &input, s_effective_n);
#elif defined(TEST_CNN)
  run_inference(&output, &input);
#else
#error "Undefined program to test"
#endif
  uint32_t t = DWT->CYCCNT; 

  simpleserial_put('r', 4, (uint8_t *)&t);
  return 0x00;
}

#ifdef MEASURE_CONV_TIMINGS

# ifndef MAX_CONV_CALLS
# error "MAX_CONV_CALLS undefined"
# endif

extern volatile uint32_t conv_idx;
extern volatile uint32_t conv_start_times[];
extern volatile uint32_t conv_end_times[];

uint8_t get_conv_timings(uint8_t cmd, uint8_t scmd, uint8_t len, uint8_t *data)
{
  volatile uint32_t start = DWT->CYCCNT;
  volatile uint32_t end = DWT->CYCCNT;
  uint32_t overhead = end - start;
  DWT->CYCCNT = 0;
  conv_idx = 0;
#ifdef TEST_CNN
  run_inference(&output, &input);
#else
#error "get_conv_timings() only for CNNs"
#endif

  /* Communicate how many entries will be sent */
  simpleserial_put('r', 4, (uint8_t *)&conv_idx);

  for (uint32_t i = 0; i < conv_idx; ++i) {
    conv_start_times[i] = conv_start_times[i] - overhead;
    conv_end_times[i] = conv_end_times[i] - overhead;
    simpleserial_put('r', 4, (uint8_t *)&conv_start_times[i]);
    simpleserial_put('r', 4, (uint8_t *)&conv_end_times[i]);
  }
  return 0x00;
}
#endif

uint8_t get_program_info(uint8_t cmd, uint8_t scmd, uint8_t len, uint8_t *data)
{

#ifndef PROGRAM_STR_INFO_LEN
#define PROGRAM_STR_INFO_LEN 32
#endif

  const char program_name[PROGRAM_STR_INFO_LEN]   = XSTR(PROGRAM);
  const char cnn_version[PROGRAM_STR_INFO_LEN]    = XSTR(CNN_VERSION);
  const char gadget_version[PROGRAM_STR_INFO_LEN] = XSTR(GADGET_VERSION);
#ifdef TEST_CNN
  const uint32_t ninputs = IN_DIM * IN_DIM;
  const bool is_cnn = true;
#else /* TEST_GADGET */
  const uint32_t ninputs = DOTPROD_N;
  const bool is_cnn = false;
#endif

  simpleserial_put('r', PROGRAM_STR_INFO_LEN, (uint8_t*)program_name);
  simpleserial_put('r', PROGRAM_STR_INFO_LEN, (uint8_t*)cnn_version);
  simpleserial_put('r', PROGRAM_STR_INFO_LEN, (uint8_t*)gadget_version);
  simpleserial_put('r', sizeof(is_cnn),       (uint8_t*)&is_cnn);
  simpleserial_put('r', sizeof(ninputs),      (uint8_t*)&ninputs);

  return 0x00;
}

int main(void)
{
    platform_init();
    init_uart();
    trigger_setup();

    simpleserial_init();

#ifdef MEASURE_CONV_TIMINGS
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    simpleserial_addcmd('c', 0, get_conv_timings);
#endif
#ifdef TEST_GADGET
    simpleserial_addcmd('i', DOTPROD_N, get_fixed_inputs);
    simpleserial_addcmd('j', DOTPROD_N, get_weights);
    simpleserial_addcmd('r', DOTPROD_N, masked_dotprod_run);
#else /* TEST_CNN */
    simpleserial_addcmd('i', IN_DIM * IN_DIM, get_fixed_inputs);
    simpleserial_addcmd('r', IN_DIM * IN_DIM, masked_dotprod_run);
#endif
    simpleserial_addcmd('s', 0, get_prng_status);

#if ENABLE_TESTING_TIMING==1
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    /* Temporary functional-test helpers. */
    simpleserial_addcmd('n', 2, set_effective_n);
    simpleserial_addcmd('o', 0, get_dotprod_result);
    simpleserial_addcmd('t', 0, get_timing);
#endif

    simpleserial_addcmd('a', 0, get_program_info);

    while (1) {
        simpleserial_get();
    }

    return 0;
}
