# Copyright (C) <2026>
# Lorenzo Casalino <lorenzo.casalino@inria.fr>
# Rubén Salvador <ruben.salvador@inria.fr>
#
# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU Affero General Public License as
# published by the Free Software Foundation, either version 3 of the
# License, or (at your option) any later version.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU Affero General Public License for more details.
#
# You should have received a copy of the GNU Affero General Public License
# along with this program.  If not, see <https://www.gnu.org/licenses/>.
#
# Command and control interface. It implements the API to test and evaluate the
# software implementations from the python tools in 'tools'.

# Generate the C header files (e.g., cnn1-weight-fp-v2.h) containing the weights
# of the targeted CNN and convlayer.
# The weights are randomly generated in the interval [0, +256).

import numpy as np

def print_c_array(K: int, Cin: int, Cout: int, KStr: str, CinStr: str, CoutStr: str, Var_name: str, IsDense: bool):
    """
    Generates a KxKxCin x Cout array with random uint8 values
    and prints it in C-compatible syntax.
    """
    if IsDense:
      size = (Cout, K * K * Cin)
      strC = f"OUT_DIM][(CL2_DIM - 1)*(CL2_DIM - 1)*CL2_CHANNELS"
    else:
      size = (Cout, Cin, K, K)
      strC = f"{CoutStr}][{CinStr}][{KStr}][{KStr}"
    arr = np.random.randint(0, 256, size=size, dtype=np.uint8)

    # Convert to nested lists for easier formatting
    nested = arr.tolist()

    # Generate C-compatible string
    def format_c_array(a, indent=0):
        if isinstance(a[0], list):
            items = []
            for sub in a:
                items.append(format_c_array(sub, indent + 1))
            inner = ",\n".join(f"{'  ' * (indent + 1)}{item}" for item in items)
            return "{\n" + inner + "\n" + "  " * indent + "}"
        else:
            return "{" + ", ".join(map(str, a)) + "}"

    c_array_str = format_c_array(nested)
    with open(f'{Var_name}.h', 'w') as f:
      f.write(f"const fixed_point_t {Var_name}[{strC}] = {c_array_str};")

# Example usage
if __name__ == "__main__":
    K = 3
    Cin = 8
    Cout = 1
    KStr    = "CL2_KER_DIM"
    CinStr  = "CL1_CHANNELS"
    CoutStr = "CL2_CHANNELS"
    Var_name = "cnn2_weight_fp"
    print_c_array(K, Cin, Cout, KStr, CinStr, CoutStr, Var_name, False)
