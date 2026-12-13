#!/usr/bin/env python3
#
# Copyright (C) <2026>
# Lorenzo Casalino <lorenzo.casalino@inria.fr>
# Yves Sidi <yves.sidi@inria.fr>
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

import argparse
import json
import os
import utils
import time

import numpy as np
import chipwhisperer as cw

from alive_progress import alive_bar
from datetime       import datetime
from pathlib        import Path

# ---------------------------------------------------------------------------
# TVLA inputs generation
# ---------------------------------------------------------------------------

def gen_inputs(ntraces, ninputs, seed):
    """
    Generate the fixed inputs/weights and the set of random inputs.
    Inputs and weights are in the range [-128, +128).

    label 0: fixed inputs
    label 1: random inputs
    """
    rng = np.random.default_rng(seed)

    fixed_inputs  = rng.integers(-128, 128, size = (ninputs), dtype = np.int8)
    fixed_weights = rng.integers(-128, 128, size = (ninputs), dtype = np.int8)

    inputs = np.full(shape = (ntraces, ninputs), fill_value = fixed_inputs, dtype = np.int8)
    labels = rng.integers(0, 2, size = (ntraces), dtype = np.uint8)
    random_in_indeces = np.where((labels == 1))[0]
    random_inputs = rng.integers(-128, 128, size = (len(random_in_indeces), ninputs), dtype = np.int8)
    inputs[random_in_indeces, :] = random_inputs

    return labels, inputs, fixed_inputs, fixed_weights

# ---------------------------------------------------------------------------
# ChipWhisperer setup and capture
# ---------------------------------------------------------------------------

def get_capture_window(scope, target, ninputs):
    """
    Measure the exact number of samples to capture only the execution of the
    targeted implementation (gadget/convlayer/CNN)
    """

    zero_input = bytearray([0x00] * ninputs)

    # Prime pipeline: first command only prepares, it does not trigger.
    target.flush()
    target.simpleserial_write('r', zero_input)
    reply = target.simpleserial_read('r', 1)
    if reply[0] != 0x00:
        print(f"Wrong pipeline prime ack {reply[0]}")

    # Second command measures the previously prepared zero input.
    target.flush()
    scope.arm()
    target.simpleserial_write('r', zero_input)

    ret = scope.capture()
    if ret:
        raise RuntimeError("Timeout during capture-window measurement")

    reply = target.simpleserial_read('r', 1)
    if reply[0] != 0x00:
        print(f"Wrong capture-window ack {reply[0]}")

    return scope.adc.trig_count

def connect_scope_target(args):
    """
    Connect to the Chipwhisperer scope and target board.
    The target board is flashed with the user-provided firmware.

    The communication uses the SimpleSerial v2 protocol.
    Scope and target are initialised with default parameters.

    NB: we set the 'gain.db' to 20, as in our experiments with the CW Husky, it
        avoid clipping errors.
    """
    scope = cw.scope()
    target = cw.target(scope, cw.targets.SimpleSerial2)

    scope.default_setup()
    scope.adc.offset = 0
    scope.adc.bits_per_sample = 12
    scope.adc.clear_clip_errors()
    scope.gain.db = 20 # Use this setting to avoid ADC clipping

    if args.program:
        print(f"[INFO] Programming target with {args.firmware}")
        cw.program_target(scope, cw.programmers.STM32FProgrammer, args.firmware)

    target.flush()
    return scope, target

def capture(scope, target, next_inputs):
    """
    Capture one trace.

    The trace corresponds to the input prepared by the previous command.
    The payload sent here prepares next_inputs for the next trace.
    """
    target.flush()

    scope.arm()
    target.simpleserial_write('r', bytearray(next_inputs))

    ret = scope.capture()
    if ret:
        raise RuntimeError("Timeout during capture")

    reply = target.simpleserial_read('r', 1)
    if reply[0] != 0x00:
      print(f"Wrong ack {reply[0]}")

    trace = np.asarray(scope.get_last_trace(as_int = False), dtype=np.float32)

    return trace

# ---------------------------------------------------------------------------
# Misc.
# ---------------------------------------------------------------------------

def get_prng_status(scope, target):
    """ Query the target for the status of the internal PRNG. """
    target.simpleserial_write('s', bytearray([]))
    reply = target.simpleserial_read('r', 1)
    if reply[0] != 0x01 and reply[0] != 0x00:
      print(f'Unexpected reply: {reply}')
    return bool(reply[0])

# ---------------------------------------------------------------------------
# Main collection
# ---------------------------------------------------------------------------

def main():
    parser = argparse.ArgumentParser(description = "Run the capture of power side-channel traces according to the non-specific, fixed-vs-random TVLA methodology.")

    parser.add_argument("--firmware", type=str)
    parser.add_argument("--program", action="store_true")

    parser.add_argument("--ntraces", type=int, default=10000)
    parser.add_argument("--plan-seed", type=int, default=11127)
    parser.add_argument("--mask-seed", type=int, default=22227)

    parser.add_argument("--outdir", type=str, default=f"/tmp/sas-experiments/traces")

    args = parser.parse_args()

    scope, target = connect_scope_target(args)

    prng_status = get_prng_status(scope, target)
    print(f"[INFO] PRNG on: {prng_status}")

    program_name, cnn_version, gadget_version, is_cnn, ninputs = utils.get_program_info(target)

    scope.adc.samples = get_capture_window(scope, target, ninputs)
    print(f"[INFO] Capture window: {scope.adc.samples} samples")

    outdir = Path(args.outdir) / f"{program_name}-{cnn_version}-{gadget_version}/ninputs-{ninputs}/traces-{args.ntraces}/prng_{'on' if prng_status else 'off'}"
    outdir.mkdir(parents=True, exist_ok=True)

    print("===================================")
    print(f"[{'CNN' if is_cnn else 'GADGET'}] {program_name}-{cnn_version}-{gadget_version}")
    print("===================================")
    print("ninputs    =", ninputs)
    print("num_traces =", args.ntraces)
    print("samples    =", scope.adc.samples)
    print("prng_on    =", prng_status)
    print("outdir     =", outdir)
    print("===================================")

    labels, inputs, fixed_inputs, weights = gen_inputs(
        ntraces = args.ntraces,
        ninputs = ninputs,
        seed = args.plan_seed,
    )

    np.save(f"{outdir}/classes.npy", labels)

    target.simpleserial_write('i', bytearray(fixed_inputs))
    print(f"[INFO] Sending fixed inputs")
    target.simpleserial_wait_ack()

    if not is_cnn:
      target.simpleserial_write('j', bytearray(weights))
      print(f"[INFO] Sending weights")
      target.simpleserial_wait_ack()

    # Reset RNG
    rng = np.random.default_rng(args.mask_seed)

    traces = np.lib.format.open_memmap(
        outdir / "traces.npy",
        mode="w+",
        dtype=np.float32,
        shape=(args.ntraces, scope.adc.samples),
    )

    t0 = time.time()


    # The collection of the traces happens by:
    # 1. Load the inputs to be consumed in the target's RAM
    # 2. Run the software implementation and send the next inputs to be used.
    print("[INFO] Priming pipeline with first input")
    target.flush()
    target.simpleserial_write('r', bytearray(inputs[0]))
    reply = target.simpleserial_read('r', 1)
    if reply[0] != 0x00:
      print(f"Wrong pipeline prime ack {reply[0]}")

    print("[INFO] Starting TVLA capture...")

    dummy_input = np.zeros(ninputs, dtype=np.int8)

    with alive_bar(args.ntraces) as bar:
      for i, _ in enumerate(labels):
        if i + 1 < args.ntraces:
          next_payload = inputs[i + 1]
        else:
          next_payload = dummy_input

        # Trace i corresponds to inputs[i], already prepared by previous command.
        # The command payload prepares inputs[i+1] for the next trace.
        traces[i] = capture(scope, target, next_payload)
        bar()

    summary = {
        "program_name"     : program_name,
        "cnn_version"      : cnn_version,
        "gadget_version"   : gadget_version,
        "is_cnn"           : is_cnn,
        "ninputs"          : ninputs,
        "ntraces"          : args.ntraces,
        "samples"          : scope.adc.samples,
        "gain_db"          : scope.gain.db,
        "capture_time_sec" : time.time() - t0,
        "sampling_rate"    : getattr(scope.clock, "adc_rate", getattr(scope.clock, "adc_freq", None)),
        "target_clock_Hz"  : scope.clock.clkgen_freq,
        "date"             : datetime.today().strftime("%d-%m-%Y.%H:%M:%S")
    }

    with open(outdir / "summary.json", "w") as f:
        json.dump(summary, f, indent=2)

    print("===================================")
    print("DONE")
    print("===================================")

    scope.dis()
    target.dis()


if __name__ == "__main__":
    main()
