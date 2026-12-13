/* Copyright (C) <2026>
 * Lorenzo Casalino <lorenzo.casalino@inria.fr>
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
 *
 * C implementation of a first-order-masked 2-layer CNN.
 */

#include "core/nn.h"
#include "cnn-small-v2-defs.h"
#include "cnn1_weight_fp_v2.h"
#include "cnn2_weight_fp_v2.h"

/* Buffers storing the masked weights and biases of convolution and dense layers */
share cnn1_weight_m[CL1_CHANNELS * IN_CHANNELS * CL1_KER_DIM * CL1_KER_DIM];
share cnn1_bias_m[CL1_CHANNELS];
share cnn2_weight_m[CL2_CHANNELS * CL1_CHANNELS * CL2_KER_DIM * CL2_KER_DIM];
share cnn2_bias_m[CL2_CHANNELS];

/* Buffers storing the output of each layer */
share img_m[IN_CHANNELS * IN_DIM * IN_DIM];
share conv1_m[CL1_CHANNELS * CL1_DIM * CL1_DIM];
share conv2_m[CL2_CHANNELS * CL2_DIM * CL2_DIM];

void mask_inputs(fixed_point_t *img_fp)
{
	mask_a((fixed_point_t *)img_fp, IN_DIM * IN_DIM * IN_CHANNELS, img_m);
}

void mask_weights()
{
	mask_a((fixed_point_t *)cnn1_weight_fp,
	       CL1_CHANNELS * IN_CHANNELS * CL1_KER_DIM * CL1_KER_DIM,
	       cnn1_weight_m);
	mask_a((fixed_point_t *)cnn1_bias_fp, CL1_CHANNELS, cnn1_bias_m);

	mask_a((fixed_point_t *)cnn2_weight_fp,
	       CL2_CHANNELS * CL1_CHANNELS * CL2_KER_DIM * CL2_KER_DIM,
	       cnn2_weight_m);
	mask_a((fixed_point_t *)cnn2_bias_fp, CL2_CHANNELS, cnn2_bias_m);
}

void run_inference(masked_elem_t *output, fixed_point_t *img_fp)
{
  /* Input:   IN_DIM      x IN_DIM       x IN_CHANNELS  -- (4 x 4 x 1)
   * Conv2d:  CL1_KER_DIM x CL1_KER_DIM  x CL1_CHANNELS -- (4 x 4 x 1) -> (3 x 3 x 1) x 2 -> (2 x 2 x 2)
   * Conv2d:  CL2_KER_DIM x CL2_KER_DIM  x CL2_CHANNELS -- (2 x 2 x 2) -> (2 x 2 x 2) x 1 -> (1 x 1 x 1)
   */

	TEMPLATE(convlayer, share)(img_m, IN_CHANNELS, IN_DIM,
				   cnn1_weight_m, CL1_KER_DIM, CL1_STR, CL1_PAD,
				   conv1_m, CL1_CHANNELS, cnn1_bias_m);

	TEMPLATE(convlayer, share)(conv1_m, CL1_CHANNELS, CL1_DIM,
	 				   cnn2_weight_m, CL2_KER_DIM, CL2_STR, CL2_PAD,
	 				   conv2_m, CL2_CHANNELS, cnn2_bias_m);

	output->s0 = conv2_m[0].s[0];
	output->s1 = conv2_m[0].s[1];	
}

/* 
int main(void) {
  fixed_point_t img_fp[IN_CHANNELS * IN_DIM * IN_DIM] = {
    0x1, 0x2, 0x3, 0x4,
    0x23, 0x765, 0x54, 0x234,
    0x0, 0x0, 0x0, 0x0,
    0x254, 0x75, 0x4, 0x32,
  };
  masked_elem_t output = { 0x00 };

  mask_inputs(img_fp);
  mask_weights();

  run_inference(&output, img_fp);

  printf("conv2D #1:\n");
  TEMPLATE(print_cnn_layer, share)(conv1_m, CL1_CHANNELS, CL1_DIM, CL1_KER_DIM);
  printf("conv2D #2:\n");
  TEMPLATE(print_cnn_layer, share)(conv2_m, CL2_CHANNELS, CL2_DIM, CL2_KER_DIM);
 
  printf("%x\n", output.s0 + output.s1);
  return 0;
} */
