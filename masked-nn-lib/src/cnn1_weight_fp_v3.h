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
 * Weights for the convolution layer of the 1-layer CNN.
 */
const fixed_point_t cnn1_weight_fp[CL1_CHANNELS][IN_CHANNELS][CL1_KER_DIM][CL1_KER_DIM] = {
  {
    {
      {86, 95, 90, 17},
      {100, 12, 107, 3},
      {6, 15, 84, 22},
      {54, 127, 255, 1}
    },
  },
  {
    {
      {68, 72, 247, 12},
      {89, 245, 11, 222},
      {36, 7, 178, 45},
      {1, 99, 18, 5}
    },
  },
};

const fixed_point_t cnn1_bias_fp[CL1_CHANNELS] = {62, 60};
