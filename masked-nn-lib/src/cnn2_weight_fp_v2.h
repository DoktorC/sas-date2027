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
 * Weights for the second convolution layer of the 2-layer CNN.
 */

const fixed_point_t cnn2_weight_fp[CL2_CHANNELS][CL1_CHANNELS][CL2_KER_DIM][CL2_KER_DIM] = {
  {
    {
      {135, 250},
      {133, 73},
    },
    {
      {18, 205},
      {238, 160},
    },
  },
};

const fixed_point_t cnn2_bias_fp[CL2_CHANNELS] = {221};
