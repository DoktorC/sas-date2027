# !/usr/bin/env bash
#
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

# Compile the gadgets
# NB: to compile it, drop the 'static' keyword for the '_dotprod_f' function in 'masked-nn-lib/src/core/nn.h'.
# NB: This is intended to be run inside the provided Docker container.
#     If you wish to run on your host system, comment the "mv" line at the end,
#     or change the destination directory to an existing one!
make -f makefile.make PROGRAM=unmasked-dotprod ENABLE_TESTING_TIMING=1 CNN_VERSION=fn-call GADGET_VERSION=baseline         &> build.log

make -f makefile.make PROGRAM=gadget        ENABLE_TESTING_TIMING=1 CNN_VERSION=fn-call GADGET_VERSION=baseline           &> build.log
make -f makefile.make PROGRAM=gadget        ENABLE_TESTING_TIMING=1 CNN_VERSION=fn-call GADGET_VERSION=hardened-v1        &> build.log
make -f makefile.make PROGRAM=gadget        ENABLE_TESTING_TIMING=1 CNN_VERSION=fn-call GADGET_VERSION=hardened-v2        &> build.log

# Compile the two-layer CNN
# NB: to enable their compilation, manually set 'v2' in the 'ifeq' block in the 'makefile.make'
make -f makefile.make PROGRAM=fcnn-small-v2 ENABLE_TESTING_TIMING=1 CNN_VERSION=inlined GADGET_VERSION=baseline           &> build.log
make -f makefile.make PROGRAM=mcnn-small-v2 ENABLE_TESTING_TIMING=1 CNN_VERSION=inlined GADGET_VERSION=baseline    PRNG=1 &> build.log
make -f makefile.make PROGRAM=mcnn-small-v2 ENABLE_TESTING_TIMING=1 CNN_VERSION=fn-call GADGET_VERSION=baseline    PRNG=1 &> build.log
make -f makefile.make PROGRAM=mcnn-small-v2 ENABLE_TESTING_TIMING=1 CNN_VERSION=fn-call GADGET_VERSION=hardened-v2 PRNG=1 &> build.log
make -f makefile.make PROGRAM=mcnn-small-v2 ENABLE_TESTING_TIMING=1 CNN_VERSION=inlined GADGET_VERSION=hardened-v2 PRNG=1 &> build.log

# Compile a single convolutional layer
# NB: to reproduce the results from the research paper, comment in the 'masked-nn-lib/src/core/nn_templates.c' file:
#     * the 'trunc' and 'add_bias' layers in the templated function 'convlayer'
#     * the 'ADD' operation in the templated function 'conv2d'
# NB: to enable their compilation, manually set 'v3' in the 'ifeq' block in the 'makefile.make'
make -f makefile.make PROGRAM=fcnn-small-v3 ENABLE_TESTING_TIMING=1 CNN_VERSION=inlined GADGET_VERSION=baseline           &> build.log
make -f makefile.make PROGRAM=mcnn-small-v3 ENABLE_TESTING_TIMING=1 CNN_VERSION=inlined GADGET_VERSION=baseline    PRNG=1 &> build.log
make -f makefile.make PROGRAM=mcnn-small-v3 ENABLE_TESTING_TIMING=1 CNN_VERSION=fn-call GADGET_VERSION=baseline    PRNG=1 &> build.log
make -f makefile.make PROGRAM=mcnn-small-v3 ENABLE_TESTING_TIMING=1 CNN_VERSION=fn-call GADGET_VERSION=hardened-v2 PRNG=1 &> build.log
make -f makefile.make PROGRAM=mcnn-small-v3 ENABLE_TESTING_TIMING=1 CNN_VERSION=inlined GADGET_VERSION=hardened-v2 PRNG=1 &> build.log

# Move to compilation artefacts to "/firmwares" directory existing in the Docker image
mv *.elf *.bin *.hex *.sym *.eep *.map *.lss /firmwares
rm -fr objdir-CW308_STM32F3
