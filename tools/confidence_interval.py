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

import argparse
import matplotlib.pyplot as plt
import numpy as np

from scipy.stats import t, norm

def parse_args():
    parser = argparse.ArgumentParser(description='Compute the adjusted confidence interval for the Welch\'s t-test.')

    parser.add_argument(
        '--alpha',
        type=float,
        default=None,
        help='rejection probability of null hypothesis (0 <= α <= 1)'
    )
    parser.add_argument(
        '--num-samples',
        type=int,
        default=None,
        help='number of samples (strictly positive integer)'
    )
    parser.add_argument(
        '--num-traces',
        type=int,
        default=None,
        help='number of traces (strictly positive integer)'
    )

    args = parser.parse_args()

    # Validate strictly positive integers
    if args.num_samples is not None and args.num_samples <= 0:
        parser.error('--num-samples must be a strictly positive integer')
    if args.num_traces is not None and args.num_traces <= 0:
        parser.error('--num-traces must be a strictly positive integer')
    if args.alpha is not None and (args.alpha < 0 or args.alpha > 1):
        parser.error('--alpha must be in the interval [0, 1]')

    return args

def get_corrected_alpha(alpha, tests):
  """ Compute the corrected significance level for multiple hypotheses
      testing.

      - alpha: the desired significance level for the Welche's t-test
      - tests: the number of hypotheses performed on the same dataset
  """
  # Corrected significance level α for multiple independent hypothesis tests
  return (1 - (1 - alpha)**(1 / tests))

def get_confidence_interval(dof, tests, alpha):
  """ Compute the (symmetric) confidence interval for multiple hypotheses
      testing.

      - dof: degree of freedoms
      - tests: the number of hypotheses performed on the same dataset
      - alpha: the desired significance level for the Welche's t-test
  """

  alpha_t = get_corrected_alpha(alpha, tests)

  # Positive threshold for the confidence interval of the Welche's T-test
  return (t.ppf(1 - alpha_t / 2, dof, loc = 0, scale = 1))

# References:
#
# 1. A. Adam Ding, Liwei Zhang, François Durvaux, François-Xavier Standaert,and Yunsi Fei.  Towards sound and optimal leakage detection procedure.In Thomas Eisenbarth and Yannick Teglia, editors,Smart Card Researchand Advanced Applications - 16th International Conference, CARDIS 2017,Lugano, Switzerland, November 13-15, 2017, Revised Selected Papers, volume10728 ofLecture Notes in Computer Science, pages 105–122. Springer, 2017.
# 2. https://en.wikipedia.org/wiki/Multiple_comparisons_problem
# 3. Leakage Assessment Methodology A Clear Roadmap for Side-Channel Evaluations. Tobias Schneider, Amir Moradi.
# 4. https://docs.scipy.org/doc/scipy/reference/generated/scipy.stats.t.html#scipy.stats.t

if __name__ == '__main__':
  args = parse_args()
  print(f"alpha: {args.alpha}")
  print(f"#traces: {args.num_traces}")
  print(f"#samples: {args.num_samples}")

  # Number of traces (fixed + random set)
  degree_of_freedom = args.num_traces

  # Length of the trace
  length = args.num_samples

  # Significance level α for a single hypothesis test:
  # Reject the null hypothesis H0 when it is true (Type-I error) with probability 0.0001
  # Provide confidence intervals of (1 - alpha)% = 0.9999
  alpha = args.alpha

  th_t =  get_confidence_interval(dof, tests, alpha)

  print(f"th_t = ± {th_t}")
