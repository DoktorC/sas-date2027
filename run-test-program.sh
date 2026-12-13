# !/usr/bin/env bash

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

# Run one after the other the test programs on all the available software
# implementations.
# NB: you have to compile them first!

firmwares_dir=/tmp/sas-firmwares

# Gadgets
./tools/test-program.py --firmware ${firmwares_dir}/unmasked-dotprod-CW308_STM32F3.hex   --program --test 100
./tools/test-program.py --firmware ${firmwares_dir}/gadget-baseline-CW308_STM32F3.hex    --program --test 100
./tools/test-program.py --firmware ${firmwares_dir}/gadget-hardened-v1-CW308_STM32F3.hex --program --test 100
./tools/test-program.py --firmware ${firmwares_dir}/gadget-hardened-v2-CW308_STM32F3.hex --program --test 100

# Convlayer
./tools/test-program.py --firmware ${firmwares_dir}/fcnn-small-v3-CW308_STM32F3.hex                     --verbose True --program --test 3
./tools/test-program.py --firmware ${firmwares_dir}/mcnn-small-v3-fn-call-baseline-CW308_STM32F3.hex    --verbose True --program --test 3
./tools/test-program.py --firmware ${firmwares_dir}/mcnn-small-v3-inlined-baseline-CW308_STM32F3.hex    --verbose True --program --test 3
./tools/test-program.py --firmware ${firmwares_dir}/mcnn-small-v3-fn-call-hardened-v2-CW308_STM32F3.hex --verbose True --program --test 3
./tools/test-program.py --firmware ${firmwares_dir}/mcnn-small-v3-inlined-hardened-v2-CW308_STM32F3.hex --verbose True --program --test 3

# CNN
./tools/test-program.py --firmware ${firmwares_dir}/fcnn-small-v2-CW308_STM32F3.hex                     --verbose True --program --test 3
./tools/test-program.py --firmware ${firmwares_dir}/mcnn-small-v2-fn-call-baseline-CW308_STM32F3.hex    --verbose True --program --test 3
./tools/test-program.py --firmware ${firmwares_dir}/mcnn-small-v2-inlined-baseline-CW308_STM32F3.hex    --verbose True --program --test 3
./tools/test-program.py --firmware ${firmwares_dir}/mcnn-small-v2-fn-call-hardened-v2-CW308_STM32F3.hex --verbose True --program --test 3
./tools/test-program.py --firmware ${firmwares_dir}/mcnn-small-v2-inlined-hardened-v2-CW308_STM32F3.hex --verbose True --program --test 3
