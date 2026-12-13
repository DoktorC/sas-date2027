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

# The dotprod gadget (gadget) or the small CNN, unmasked (fcnn-small) and masked (mcnn-small-v1)
ACCEPTED_PROGRAMS = "unmasked-dotprod, gadget, fcnn-small-v2, fcnn-small-v3, mcnn-small-v2, mcnn-small-v3"
PROGRAM ?= gadget

# * baseline: first-order masked implementation with insecure dotprod gadget
# * hardened-v1: first-order masked implemntation with secured dotprod gadget (v1)
# * hardened-v2: first-order masked implemntation with secured dotprod gadget (v2)
ACCEPTED_GADGETS = "baseline, hardened-v1, hardened-v2"
GADGET_VERSION ?=

# * fn-call: the dotprod gadget is implemented as a function
# * inlined: the dotprod gadget is inlined in the code
# * inlined-hardened: the dotprod gadget is inlined in the code
ACCEPTED_CNNS ?= "fn-call, inlined"
CNN_VERSION ?=

# Sanity checks on variables
ifeq (, $(findstring ${PROGRAM}, ${ACCEPTED_PROGRAMS}))
$(error "Unknown program ${PROGRAM}")
endif

ifeq (, $(findstring ${GADGET_VERSION}, ${ACCEPTED_GADGETS}))
$(error "Unknown gadget version ${GADGET_VERSION}")
endif

ifeq (, $(findstring ${CNN_VERSION}, ${ACCEPTED_CNNS}))
$(error "Unknown CNN version ${CNN_VERSION}")
endif

TARGET = ${PROGRAM}
MASKED_CNN = True
MASKED_GADGET ?= True
# NB: to enable the compilation of v2 or v3, manually set it in the following
#     ifeq block.
ifeq (${PROGRAM}, fcnn-small-v2)
  override GADGET_VERSION =
  override CNN_VERSION =
  override MASKED_CNN = False
  SRC += ${PROGRAM}.c
  CFLAGS += -DCNN_DEFS=cnn-small-v2-defs.h
else ifeq (${PROGRAM}, unmasked-dotprod)
  override MASKED_GADGET = False
  override GADGET_VERSION =
  override CNN_VERSION =
  override MASKED_CNN = False
else ifeq (${PROGRAM}, mcnn-small-v2)
  ifeq (${CNN_VERSION}, fn-call)
    CFLAGS += -DFN_CALL_MASKED_DOTPROD
  else
    CFLAGS += -DINLINED_MASKED_DOTPROD
  endif
  TARGET := ${TARGET}-${CNN_VERSION}-${GADGET_VERSION}
  SRC += ${PROGRAM}.c
  CFLAGS += -DCNN_DEFS=cnn-small-v2-defs.h
else
  TARGET := ${TARGET}-${GADGET_VERSION}
  CFLAGS += -DFN_CALL_MASKED_DOTPROD
endif

# These macros are used to define at compile-time the program's name.
# Check `src/command_control.c` for more information.
CFLAGS += -DPROGRAM=${PROGRAM}
CFLAGS += -DCNN_VERSION=${CNN_VERSION}
CFLAGS += -DGADGET_VERSION=${GADGET_VERSION}

# Firmware to enable interaction between microcontroller and host.
SRC += command_control.c nn.c

ifeq ($(GADGET_VERSION), baseline)
CFLAGS += -DBASELINE_MASKED_DOTPROD
else ifeq ($(GADGET_VERSION), hardened-v1)
CFLAGS += -DHARDENED_MASKED_DOTPROD_V1
else ifeq ($(GADGET_VERSION), hardened-v2)
CFLAGS += -DHARDENED_MASKED_DOTPROD_V2
endif

EXTRAINCDIRS += gadgets masked-nn-lib/src masked-nn-lib/src/core

# This parameter defines the largest number of inputs that the dotproduct
# gadget can handle.
# For the evaluation of the:
# * dotprod gadget: maximum 149, upperbound defined by how many bytes the
#                   CW can send via SimpleSerial-V2;
# * [f|m]cnn-smal: 9, exact value defined by the largest kernel 2D dimension,
#                  which is 3x3 for cnn-small.
DOTPROD_N = 27
ifneq (, $(findstring ${PROGRAM}, "cnn-small"))
override DOTPROD_N = 16
endif

CFLAGS += -DDOTPROD_N=${DOTPROD_N}
CFLAGS += -DUART_BAUD_RATE=230400

# Optional output command used for functional and timings validation.
ENABLE_TESTING_TIMING ?= 0
ifeq ($(ENABLE_TESTING_TIMING),1)
  CFLAGS += -DENABLE_TESTING_TIMING
endif

MEASURE_CONV_TIMINGS ?= 0
ifeq ($(MEASURE_CONV_TIMINGS),1)
  CFLAGS += -DMEASURE_CONV_TIMINGS
  CFLAGS += -DMAX_CONV_CALLS=200
endif

ifeq (${MASKED_CNN}, True)
  CFLAGS += -DMASKED_CNN
endif

ifeq (${MASKED_GADGET}, True)
  CFLAGS += -DMASKED_GADGET
endif

ifneq (, $(findstring ${PROGRAM}, "gadget, unmasked-dotprod"))
CFLAGS += -DTEST_GADGET
else
CFLAGS += -DTEST_CNN
endif

EXTRA_OPTS = NO_EXTRA_OPTS
CFLAGS += -D$(EXTRA_OPTS)

PRNG ?= 1
ifeq ($(PRNG),1)
CFLAGS += -DPRNG_ON
endif

SS_VER = SS_VER_2_1
PLATFORM = CW308_STM32F3
CRYPTO_TARGET = NONE

VPATH += src
VPATH += masked-nn-lib/src
VPATH += masked-nn-lib/src/core

#Add simpleserial project to build
include simpleserial/Makefile.simpleserial

FIRMWAREPATH = ./
include $(FIRMWAREPATH)/Makefile.inc

.PHONY: cleanall

cleanall:
	rm -f *.elf *.bin *.o *.hex *.map *.lss *.sym *.eep
