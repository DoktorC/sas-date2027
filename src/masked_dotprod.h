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
 */

#ifndef MASKED_DOTPROD_O1_Z32_MLA_H
#define MASKED_DOTPROD_O1_Z32_MLA_H

#include <stdint.h>

/*
 * First-order arithmetic masked dot product over Z/2^32Z.
 *
 * DOTPROD_N defines the compile-time storage capacity of the gadget.
 */
#ifndef DOTPROD_N
#error "Undefined DOTPROD_N macro. See `makefile.make` for more information."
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
 * DOTPROD_N defines the storage capacity and n gives the effective
 * runtime length, with 1 <= n <= DOTPROD_N.
 *
 * For each coefficient:
 *
 *   input->inputs[k].s0 + input->inputs[k].s1 = A[k] mod 2^32
 *   input->weights[k].s0 + input->weights[k].s1 = B[k] mod 2^32
 *
 * The output satisfies:
 *
 *   output->s0 + output->s1
 *     = sum_{k=0}^{n-1} A[k] * B[k] mod 2^32.
 */
void masked_dotprod2d(
    masked_elem_t *output,
    const masked_input_t *input,
    unsigned int n
);

#endif /* MASKED_DOTPROD_O1_Z32_MLA_H */
