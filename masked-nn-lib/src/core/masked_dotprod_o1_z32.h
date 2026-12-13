#ifndef MASKED_DOTPROD_O1_Z32_H
#define MASKED_DOTPROD_O1_Z32_H

#include <stdint.h>

/*
 * First-order arithmetic masked dot product over Z/2^32Z.
 *
 * DOTPROD_N defines the compile-time storage capacity of memory buffer
 * containing the masked inputs and masked weights.
 * The effective number of coefficients processed can be selected at
 * runtime through the parameter 'n'.
 *
 * It should be defined in 'mcnn-small.c'
 */

#if !defined(DOTPROD_N)
#error "DOTPROD_N is not defined."
#endif

/* ------------------------------------------------------------------------- */
/* Types                                                                     */
/* ------------------------------------------------------------------------- */

typedef struct {
    uint32_t s0;
    uint32_t s1;
} masked_elem_t;

typedef struct {
    masked_elem_t inputs[DOTPROD_N];
    masked_elem_t weights[DOTPROD_N];
    uint32_t random_word;
} masked_input_t;

/* ------------------------------------------------------------------------- */
/* Public API                                                                */
/* ------------------------------------------------------------------------- */

/*
 * Compute a first-order masked dot product over n coefficients.
 *
 * For each coefficient:
 *
 *   input->inputs[k].s0 + input->inputs[k].s1 = A[k] mod 2^32
 *   input->weights[k].s0 + input->weights[k].s1 = B[k] mod 2^32
 *
 * The output satisfies:
 *
 *   output->s0 + output->s1 = sum_{k=0}^{n-1} A[k] * B[k] mod 2^32.
 */
void masked_dotprod(
    masked_elem_t *output,
    const masked_input_t *input,
    unsigned int n
);

#endif /* MASKED_DOTPROD_O1_Z32_H */
