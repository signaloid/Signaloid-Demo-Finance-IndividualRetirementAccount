/*
 *	Copyright (c) 2023-2026, Signaloid.
 *
 *	Permission is hereby granted, free of charge, to any person obtaining a copy
 *	of this software and associated documentation files (the "Software"), to deal
 *	in the Software without restriction, including without limitation the rights
 *	to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 *	copies of the Software, and to permit persons to whom the Software is
 *	furnished to do so, subject to the following conditions:
 *
 *	The above copyright notice and this permission notice shall be included in all
 *	copies or substantial portions of the Software.
 *
 *	THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 *	IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 *	FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 *	AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 *	LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 *	OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 *	SOFTWARE.
 */

#pragma once

#include <stdlib.h>
#include <stdbool.h>
#include "common.h"

#define kDefaultInputDistributionConstantAnnualInterestRateMin  (0.5)
#define kDefaultInputDistributionConstantAnnualInterestRateMax  (1.0)
#define kDefaultInputDistributionConstantAnnualContributionMin  (5000.0)
#define kDefaultInputDistributionConstantAnnualContributionMax  (10000.0)
#define kDefaultInputDistributionConstantTaxRateInterestMin     (20.0)
#define kDefaultInputDistributionConstantTaxRateInterestMax     (40.0)
#define kDefaultInputDistributionConstantWithdrawalRateMin      (20.0)
#define kDefaultInputDistributionConstantWithdrawalRateMax      (40.0)

typedef enum
{
	kInputDistributionIndexTotalAnnualContributionToAccount = 0,
	kInputDistributionIndexCompoundedAnnualInterestRate     = 1,
	kInputDistributionIndexWithdrawalRate                   = 2,
	kInputDistributionIndexAssumedTaxRateOnInterest         = 3,
	kInputDistributionIndexMax                              = 4
} InputDistributionIndex;

typedef enum
{
	kOutputDistributionIndexFutureValueTaxed            = 0,
	kOutputDistributionIndexFutureValueTaxedWithdrawal  = 1,
	kOutputDistributionIndexMax                         = 2
} OutputDistributionIndex;

/**
 *	@brief	Inputs consumed by the kernels. The command-line parser and
 *		`main()` (per-year input arrays, and the input CSV read before
 *		timing starts) populate it, so the kernels do not depend on the
 *		command-line argument struct.
 */
typedef struct
{
	/*
	 *	Number of years of compounding, and length of each per-year input array.
	 */
	size_t numberOfYearsToRetirement;

	/*
	 *	Per input variable, the Ux string given on the command line, scanned
	 *	into every year when `isInputVariableSet` is true.
	 */
	char inputVariablesUxStrings[kInputDistributionIndexMax][kCommonConstantMaxCharsPerLine];

	/*
	 *	Per input variable, whether it was given on the command line. If
	 *	false, the kernels draw its default distribution.
	 */
	bool isInputVariableSet[kInputDistributionIndexMax];

	/*
	 *	If true, `inputVariables` already hold the inputs (read from a CSV
	 *	file) and the kernels do not draw them.
	 */
	bool isInputFromFileEnabled;

	/*
	 *	Per input variable, an array of `numberOfYearsToRetirement` per-year
	 *	values. Holds the inputs read from the CSV file if
	 *	`isInputFromFileEnabled`, else the kernels fill it with fresh draws.
	 */
	double * inputVariables[kInputDistributionIndexMax];
} KernelParameters;

/**
 *	@brief	UxHw-mode calculation kernel. Draws the per-year input
 *		distributions (unless they were read from a CSV file) and evaluates
 *		the selected output(s) once, using distributional arithmetic, via
 *		the kernels in `investment-retirement-account-uxhw.h`. Writes the
 *		per-output results into `outputVariables`.
 *
 *	@param	parameters		: The kernel inputs. The kernel fills `parameters->inputVariables` unless they were read from a CSV file.
 *	@param	outputSelect		: Which output to compute, or `kOutputDistributionIndexMax` for all.
 *	@param	outputVariables		: Array of size `kOutputDistributionIndexMax` to fill.
 *	@return	double			: Returns the value of the selected output (or of the last output when all outputs are selected).
 */
double
calculateOutputUxHw(
	const KernelParameters *    parameters,
	size_t                      outputSelect,
	double *                    outputVariables);

/**
 *	@brief	Monte Carlo calculation kernel. Runs `numberOfMonteCarloIterations`
 *		independent iterations, redrawing a fresh set of per-year input
 *		samples for each one (unless they were read from a CSV file) and
 *		evaluating the selected output via the sample-domain kernels in
 *		`investment-retirement-account-monte-carlo.h`, which use no UxHw
 *		distributional API. Fills `monteCarloOutputSamples` with one sample
 *		per iteration and writes the last sample into
 *		`outputVariables[outputSelect]`.
 *
 *		A single output must be selected in Monte Carlo mode.
 *
 *	@param	parameters			: The kernel inputs. The kernel fills `parameters->inputVariables` unless they were read from a CSV file.
 *	@param	outputSelect			: Which output to compute. Must be a single output.
 *	@param	numberOfMonteCarloIterations	: Number of Monte Carlo iterations.
 *	@param	outputVariables			: Array of size `kOutputDistributionIndexMax` to fill.
 *	@param	monteCarloOutputSamples		: Array of `numberOfMonteCarloIterations` doubles, filled with samples.
 *	@return	double				: Returns the last sample of the selected output.
 */
double
calculateOutputMonteCarlo(
	const KernelParameters *    parameters,
	size_t                      outputSelect,
	size_t                      numberOfMonteCarloIterations,
	double *                    outputVariables,
	double *                    monteCarloOutputSamples);
