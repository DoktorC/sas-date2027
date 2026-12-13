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
 * Macro definining the architecture of the 1-layer CNN.
 */

/* Input:   IN_DIM      x IN_DIM       x IN_CHANNELS  -- (4 x 4 x 1)
 * Conv2d:  CL1_KER_DIM x CL1_KER_DIM  x CL1_CHANNELS -- (4 x 4 x 1) -> (4 x 4 x 1) x 2 -> (1 x 1 x 2)
 */
#define IN_CHANNELS 1
#define IN_DIM 4

#define CL1_CHANNELS 2
#define CL1_DIM 1
#define CL1_KER_DIM 4
#define CL1_STR 1
#define CL1_PAD 0
