# !/usr/bin/env python3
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

import chipwhisperer as cw
import numpy as np

# PROGRAM_INFO_LEN must match the C macro in `src/command_control.c`
PROGRAM_INFO_LEN = 32

def get_program_info(target) -> (str, str, str, bool, int):
    """
    Prompt the software implementation for main information that characterises
    it:
    * Name of the program,
    * Version of the CNN (it might be empty)
    * Version of the gadget (it might be empty)
    * Testing a CNN?
    * Number of inputs consumed
    """
    target.flush()
    target.simpleserial_write("a", bytearray())

    def sanitise_str(s: list) -> list:
      """ Remove C-string delimiter """
      return bytes(filter(lambda x: x != 0x00, s))

    program_name   = target.simpleserial_read("r", PROGRAM_INFO_LEN, ack = False)
    if program_name is None or len(program_name) != PROGRAM_INFO_LEN:
        raise RuntimeError(f"Bad program_name: {program_name}")

    program_name = sanitise_str(program_name)

    cnn_version    = target.simpleserial_read("r", PROGRAM_INFO_LEN, ack = False)
    if cnn_version is None or len(cnn_version) != PROGRAM_INFO_LEN:
        raise RuntimeError(f"Bad cnn_version: {cnn_version}")

    cnn_version = sanitise_str(cnn_version)

    gadget_version = target.simpleserial_read("r", PROGRAM_INFO_LEN, ack = False)
    if gadget_version is None or len(gadget_version) != PROGRAM_INFO_LEN:
        raise RuntimeError(f"Bad gadget_version: {gadget_version}")

    gadget_version = sanitise_str(gadget_version)

    testing_cnn = target.simpleserial_read("r", 1, ack = False)
    if testing_cnn is None or len(testing_cnn) != 1:
        raise RuntimeError(f"Bad testing_cnn: {testing_cnn}")

    ninputs = target.simpleserial_read("r", 4)
    if ninputs is None or len(ninputs) != 4:
        raise RuntimeError(f"Bad ninputs: {ninputs}")

    return (program_name.decode('utf-8')
           , cnn_version.decode('utf-8')
           , gadget_version.decode('utf-8')
           , int.from_bytes(testing_cnn, 'little')
           , int.from_bytes(ninputs, 'little'))
