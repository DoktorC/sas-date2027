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
 * Macro definining the architecture of the 2-layer CNN.
 */

/* Input:   IN_DIM      x IN_DIM       x IN_CHANNELS  -- (4 x 4 x 1)
 * Conv2d:  CL1_KER_DIM x CL1_KER_DIM  x CL1_CHANNELS -- (4 x 4 x 1) -> (3 x 3 x 1) x 2 -> (2 x 2 x 2)
 * Conv2d:  CL2_KER_DIM x CL2_KER_DIM  x CL2_CHANNELS -- (2 x 2 x 2) -> (2 x 2 x 2) x 1 -> (1 x 1 x 1)
 */
#define IN_CHANNELS 1
#define IN_DIM 4

#define CL1_CHANNELS 2
#define CL1_DIM 2
#define CL1_KER_DIM 3
#define CL1_STR 1
#define CL1_PAD 0

#define CL2_CHANNELS 1
#define CL2_DIM 1
#define CL2_KER_DIM 2
#define CL2_STR 1
#define CL2_PAD 0
