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

# Modified version of the original Makefile provided with 'masked-nn-lib'.
# This version compiles the two-layer and one-layer CNNs for ARM Cortex-M4-based
# microcontrollers as a static library (.a).
#
# NB: this is not used by the build system described in the root's README.md,
#     and it was solely intended for testing the implementations.

## Makefile inspired from:
## https://stackoverflow.com/questions/34568850/make-how-to-build-dependencies-and-how-to-define-multiple-targets

TARGET := mcnn-small-v2
LIBFILES := core/nn_templates.c core/nn.c core/KeccakRNG.c

SRC := $(TARGET:=.c)
OBJ := $(SRC:%.c=%.o)
LIB := $(OBJ:%.o=%.a)

CC     := arm-none-eabi-gcc
AR     := arm-none-eabi-ar
LD     := arm-non-eabi-gcc

# * fn-call: the dotprod gadget is implemented as a function
# * inlined: the dotprod gadget is inlined in the code
ACCEPTED_CNNS ?= "fn-call, inlined, inlined-secure"
CNN_VERSION ?= fn-call

# Sanity checks on variables
ifeq (, $(findstring ${CNN_VERSION}, ${ACCEPTED_CNNS}))
$(error "Unknown CNN version ${CNN_VERSION}")
endif

DEFS = -DINLINED_BASELINE_MASKED_DOTPROD
ifeq (${TARGET}, mcnn-small-v2)
  TARGET := ${TARGET}-${CNN_VERSION}
  ifeq (${CNN_VERSION}, fn-call)
  DEFS = -DFN_CALL_MASKED_DOTPROD

  # DOTPROD_N defines the compile-time storage capacity of memory buffer
  # containing the masked inputs and masked weights.
  # The effective number of coefficients processed can be selected at
  # runtime through the parameter 'n'.
  # See 'core/masked_dotprod_o1_z32.h'
  # define DOTPROD_N (CL1_KER_DIM * CL1_KER_DIM)
  DEFS += -DDOTPROD_N=9
  else ifeq (${CNN_VERSION}, inlined-secure)
  DEFS = -DINLINED_SECURE_MASKED_DOTPROD
  else
  DEFS = -DINLINED_BASELINE_MASKED_DOTPROD
  endif
endif

#######################################
# CFLAGS
#######################################
# optimization
OPT = -Os
# cpu
CPU = -mcpu=cortex-m4
# fpu
FPU = -mfpu=fpv4-sp-d16
# float-abi
FLOAT-ABI = -mfloat-abi=soft
# mcu
MCU = $(CPU) -mthumb $(FPU) $(FLOAT-ABI)
CFLAGS := $(OPT) $(MCU) -Wall -Werror -fmessage-length=0 -ffunction-sections -fdata-sections $(DEFS)

.PHONY: all

all : $(LIB) #${TARGET}
models: #$(LIB)

%.a: %.o $(LIBFILES:%.c=%.o)
	$(AR) -rc lib${TARGET}.a $^

.PRECIOUS: %.o

%.o: %.c
	$(CC) $(CFLAGS) -c $^ -o $@

#${TARGET}: ${TARGET}-v2.c $(LIBFILES)
#	gcc ${CFLAGS} $^ -o $@.elf

.PHONY: clean
clean: 
	rm -r *.o *.a ./core/*.o
