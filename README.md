# SAS -- Swift and Secure First-Order Masked Dot Product for Deep Neural Networks

This repository contains the companion code to reproduce experiments and results of the research paper *SAS -- Swift and Secure First-Order Masked Dot Product for Deep Neural Networks* accepted at *DATE 2027*.

## Repository Structure

The repository organises as follows:

```
  *
  `-- hal
  `-- simpleserial
  `-- masked-nn-lib
  `-- tools
  `-- src
      `-- asm
  `-- patch
  `-- artefacts
      `-- firmwares
          `-- gadget
          `-- convlayer
          `-- cnn
      `-- timings
          `-- gadget
          `-- convlayer
          `-- cnn
```

  * `hal`: it contains a stripped version of the `HAL` bundled with the Chipwhisperer software;
  * `simpleserial`: it contains the C firmware implementing the `SimpleSerial` protocol;
  * `masked-nn-lib`: a modified version of the `masked-nn-lib` library adapted for the execution on the targeted microcontroller; it contains the implementation of the tested DNNs;
  * `tools`: it contains the python scripts used to support the security and performance assessment of the targeted CNN and dot product gadget implementations;
  * `src`: it contains the firmware to run on the targeted microcontroller, and the assembler implementations of the dot product gadgets;
  * `patch`: it contains a diff patch to apply to the `lip6dromel` module for the characterisation of the `mla` instruction;
  * `artefacts/firmwares`: it contains the firmwares (bin, hex, and elf) of the tested implementations, together with the bin' sha256 checksum;
  * `artefacts/timings`: it contains the measured execution times of the tested implementations.

## Required Software and Libraries

For the compilation of the assembler-based gadgets and of the tested DNNs:

  * `arm-none-eabi-gcc`: compilation toolchain (`15:10.3-2021.07-4`).

For the python-based tools:

  | Module        | python  | alive-progress | chipwhisperer | numpy  |   pip  | setuptools |
  | ------------- |:-------:|:--------------:|:-------------:|:------:|:------:|:----------:|
  |   Version     | 3.10.12 | 3.2.0          | 6.0.0         | 1.26.2 | 26.1.2 | 80.8.0     |


A `requirements.txt` lists the needed python modules.
For their installation, we suggest the use a virtual environment:

```
  pyenv install 3.10.12
  pyenv virtualenv 3.10.12 sas
  pyenv local sas

  pip3 install -r requirements.txt
```

To ease the reproducible compilation of the firwares that we used in our analyses, you can build a Docker image with the `Dockerfile`:

```
make -f docker.make build # build the image
make -f docker.make run   # run the compilation by executing 'build.sh' within the container
```

By default, the firmwares will be saved in `/tmp/sas-firmwares`.
You can replace this path by changing `HOST_FW_DIR` in `docker.make`.

You can compare the sha256 of the bin files with the ones stored in `artefacts/firmwares`.

For the `lip6dromel` tool:

```
  git clone https://gitlab.lip6.fr/heydeman/lip6dromel.git
  cd lip6dromel
  git checkout ec80d0d76ed1388151984e07f7d6917c6f2794c9
```

Then follow the installation instructions within the repository.
You can apply the patch containing the `mla` test vectors with:

```
  cd lip6dromel                           # cd to cloned repo
  git switch -c sas-patch                 # create new local branch
  git am patch/sas-lip6dromel-patch.patch # apply patch as a new commit
```

## Host -- Target Communication

The SimpleSerial protocol (version `2.1`) supports the communication (baud rate `230400`) between the host computer and the targeted microcontroller.

## Build System

A build system based on a single Makefile (`makefile.make`) handles the compilation of the binaries.

The build system supports several compile-time directives to produce different variants of the binary to be analysed.
The directives are grouped as:

 * Program information:
   - `PROGRAM`: it defines the name of the program [string]. Accepted values: `unmasked-dotprod`, `gadget`, `fcnn-small-v2`, `fcnn-small-v3`, `mcnn-small-v2`, `mcnn-small-v3`.
   - `CNN_VERSION`: it defines the version of the compiled CNN [string]. Accepted values: `fn-call`, `inlined`.
   - `GADGET_VERSION`: it defines the version of the compiled dot product gadget [string]. Accepted values: `baseline`, `hardened-v1`, `hardened-v2`.
   - `PROGRAM_STR_INFO_LEN`: it defines the maximum lenght for the string encoding information about the compiled program [string]. Default: `32` characters.
 * Implementation directives:
   - `TEST_GADGET`: it defines the compilation of only the dot product gadget [boolean]
   - `TEST_CNN`: it defines the compilation of the CNN [boolean]
   - `PRNG`: it defines whether the PRNG is enabled or not [int]. Default: `1` (True).
   - `ENABLE_TESTING_TIMINGS`: it defines the compilation of routines measuring the execution time of the evaluated implementation [int]. Default: `0` (False).
 * CNN-specific directives:
   - `MASKED_CNN`: it defines the compilation of the binary for a masked version of a CNN [boolean]
   - `MEASURE_CONV_TIMINGS`: it defines the compilation of routines to measure the execution time of each convolution layer [int]. Default: `0` (False).
   - `MAX_CONV_CALLS`: it defines the maximum number of measurable convolution layers [boolean]

All these directives may be passed via commandline to `make`.
For certain directives, the build system checks that the supplied values are accepted; otherwise, it aborts the build.

For an example on the use of the build system, take a look at `build.sh`.
The `build.sh` shell script includes several `make` calls for the compilation of different combination of binaries we analysed and tested.

The build system generates the binaries and compilation artefacts in the directory where `make` is invoked.
The Makefile target `clean` removes (fully!) all the compilation artefacts (binaries included!)

## Available Implementations

The build system supports the compilation of three main programs: a dot product gadget, a one-layer CNN (or simply, `convlayer`) and two-layer CNN.
For each program, it is possible to compile different variants:

 * Dot Product variants:
   - Unmasked
   - Masked (called `gadget` in the build system)
 * Convolutional layer variants (called `[f|m]cnn-small-v3` in the build system):
   - Unmasked. It uses the unmasked dot product for the convolutional layers.
   - Masked (`fn-call`). It uses one of the masked dot product gadgets for the convolutional layers as a function call.
   - Masked (`inline`). It uses one of the masked dot product gadgets for the convolutional layers as an inlined function.
 * CNN variants (called `[f|m]cnn-small-v2` in the build system):
   - Unmasked. It uses the unmasked dot product for the convolutional layers.
   - Masked (`fn-call`). It uses one of the masked dot product gadgets for the convolutional layers as a function call.
   - Masked (`inline`). It uses one of the masked dot product gadgets for the convolutional layers as an inlined function.

There are three different dot product gadgets:

  * `baseline`: the gadget implementation not hardened against microarchitecture-induced information leakage.
  * `hardened-v1`: the gadget implementation partially hardened against microarchitecture-induced information leakage.
  * `hardened-v2`: the gadget implementation fully hardened against microarchitecture-induced information leakage.

The gadgets implementations are available in `masked-nn-lib/src/core/nn.[h, c]`.
The convlayer base implementation (`[f|m]cnn-small-v3`) is available in `masked-nn-lib/src/core/nn_template.c`.
The CNN base implementation (`[f|m]cnn-small-v2`) is available in `masked-nn-lib/src`.

The build system takes care of using the correct gadget for convlayer and CNN implementation.

**Nota Bene**: to build the unmasked dot product, the convolutional layer or the CNN implementations, follow the **NB** in the `build.sh`.
**Nota Bene**: to build the convlayer or the two-layer CNN, follow the instructions in the `build.sh`.

## Life Cycle of the Experimental Campaign

You can assess the side-channel security and the performance of each supported implementation.
Both assessments share the following two steps:

  1. Compilation of the implementation's firmware (see *Build System* section)
  2. Flash the firmware on the ChipWhisperer target

### Side-channel Security Assessment

For the side-channel security assessment, we rely on the non-specific fixed-vs-random TVLA, with a rejection threashold adjusted to the lenght of the side-channel traces.

For each supported implementation, the security assessment proceeds as follows:

  3. Upload the fixed inputs to the Chipwhisperer target
  4. Upload the fixed weights to the Chipwhisperer target
  5. Run the acquisition of the side-channel traces
  6. Run the non-specific fixed-vs-random leakage assessment on the collected traces

The `command_control.c` interface exposes the following commands to accomplish:
  * `i`: receive the fixed inputs (step 3)
  * `j`: receive the fixed weights (step 4)
  * `r`: run the implementation (step 5)

The `tools/run-tvla.sh` python module automate the steps 1. to 5.
In particular, this module:
 * generates the fixed and random inputs, randomly interleaves them
 * automatically measure the required number of samples per trace
 * capture the side-channel trace and saves them as `traces.npy` files
 * automatically extract and saves experimental metadata into a `/tmp/sas-experiments/traces/summary.json` file

Tthis module stores into a json file the following experimental metadata:

  * `program_name`: the name of the assessed program (see `Available Implementations`),
  * `cnn_version`: the version of the assessed CNN (see `Available Implementations`),
  * `gadget_version`: the version of the assessed gadget (see `Available Implementations`),
  * `is_cnn`: if the program is a CNN or a gadget,
  * `ninputs`: the maximum number of inputs the dot product gadget can handle,
  * `ntraces`: the number of collected side-channel traces,
  * `samples`: the number of samples per trace,
  * `gain_db`: the gain of the Chipwhisperer scope,
  * `capture_time_sec`: the time elapsed for the acquisition campaign,
  * `sampling_rate`: the sampling rate  of the Chipwhisperer scope,
  * `target_clock_Hz`: the frequency (in Hz) of the Chipwhisperer target,
  * `date`: the date in which the acquisition campaign ran (format: day-month-year.Hour:Minutes:Seconds).

Experimental metadata and traces are saved in a path with the following pattern: `experiments/{program_name}-{cnn_version}-{gadget_version}/ninputs-{ninputs}/traces-{args.ntraces}/prng_`{on|off}`, which is relative to `/tmp/sas-experiments/traces/` by default.
This path is automatically created if it does not exists, and you can change it with the `--outdir` option.

For more information: `python tools/run-tvla.py --help`.

The `tools/confidence-interval.py` python module computes the adjusted confidence interval for the Welch's two-tailed t-test.

### Performance Assessment

To assess the execution time of the supported implementations, the `command_control.c` interface exposes the following commands:

  * `t`: measure the end-to-end execution time of the targeted implementation,
  * `c`: measure the execution time of each invoked convolutional layer.

To replicate the paper's assessment, you can rely on the `tools/test-program.py` python module.
This module flashes the firmware on the Chipwhisperer target, and it performs a functional verification of the implementation before running the measurement of the execution time.

The module saves the measurements in a json file named as `/tmp/sas-experiments/timings/{timings|conv-timings}-{program_name}-{cnn_version}-{gadget_version}-{max_ninputs}.json`.
You can change the output directory with `python test-program.py --outdir your_dir`.

For more information on this module: `python test-program.py --help`.

**Nota Bene**: to measure the execution time of the convolutional layers through the provided python module, you have to uncomment the call to the function `run_conv_timing_test`.

## Licence and Referred Third-Party Projects

The use of this repository, in part or in its entirety, is granted under the conditions of the `GNU Affero GPL v3` (see `LICENCE` file).

This repository includes extensions for the [`lip6dromel`](https://gitlab.lip6.fr/heydeman/lip6dromel/) project, a [LIP6](https://www.lip6.fr/) project licenced under the `Apache Licence version 2.0`.

This repository includes derived work from the [`masked-nn-lib`](https://gitlab.com/athanasiou.k/masked-nn-lib/) project, which is licenced under the `MIT licence`.

This repository uses the [`xoroshiro128++`](https://prng.di.unimi.it/xoshiro128plusplus.c) PRNG, a project of David Blackman and Sebastiano Vigna.
