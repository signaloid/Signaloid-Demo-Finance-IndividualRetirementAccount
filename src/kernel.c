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

#include <stdio.h>
#include <stddef.h>
#include <stdbool.h>
#include <uxhw.h>
#include "kernel.h"
#include "investment-retirement-account-uxhw.h"
#include "investment-retirement-account-monte-carlo.h"

/**
 *	@brief	Return the default distributional value for the compounded annual interest rate.
 *
 *	@return	: The distributional value for the compounded annual interest rate.
 */
static double
getDefaultCompoundedAnnualInterestRate()
{
	return UxHwDoubleUniformDist(
		kDefaultInputDistributionConstantAnnualInterestRateMin,
		kDefaultInputDistributionConstantAnnualInterestRateMax
	);
}

/**
 *	@brief	Return the default distributional value for the total annual contribution to account.
 *
 *	@return	: The distributional value for the total annual contribution to account.
 */
static double
getDefaultTotalAnnualContributionToAccount()
{
	return UxHwDoubleUniformDist(
		kDefaultInputDistributionConstantAnnualContributionMin,
		kDefaultInputDistributionConstantAnnualContributionMax
	);
}

/**
 *	@brief	Return the default distributional value for the assumed tax rate on interest.
 *
 *	@return	: The distributional value for the assumed tax rate on interest.
 */
static double
getDefaultAssumedTaxRateOnInterest()
{
	return UxHwDoubleUniformDist(
		kDefaultInputDistributionConstantTaxRateInterestMin,
		kDefaultInputDistributionConstantTaxRateInterestMax
	);
}

/**
 *	@brief	Return the default distributional value for withdrawal rate.
 *
 *	@return	: The distributional value for the withdrawal rate.
 */
static double
getDefaultWithdrawalRate()
{
	return UxHwDoubleUniformDist(
		kDefaultInputDistributionConstantWithdrawalRateMin,
		kDefaultInputDistributionConstantWithdrawalRateMax
	);
}

/**
 *	@brief	Set distributions for input variables via UxHw calls.
 *
 *	@param	parameters	: The kernel inputs. Fills `parameters->inputVariables`.
 */
static void
setInputVariables(const KernelParameters * parameters)
{
	double *const * inputVariables = parameters->inputVariables;

	for (size_t ii = 0; ii < parameters->numberOfYearsToRetirement; ii++)
	{
		/*
		 *	Check if each input variable was given on the command line.
		 *	If no, set the default values using UxHw calls.
		 *	If yes, set the values by scanning the input string.
		 *
		 *	Note: To get independent copies for a distribution specified as a Ux string,
		 *	we used to use `UxHwDoubleCopyDistShape()`. This method worked as intended
		 *	for non-reference Laplace cores, however it did not work correctly for C0-Reference
		 *	(or for the native Monte Carlo (via `compat` submodule). So, instead, we now propagate
		 *	the input strings (instead of the corresponding distribution) and use `scanf()` at
		 *	each iteration of this loop. This way C0-Reference also works correctly.
		 */
		if (parameters->isInputVariableSet[kInputDistributionIndexTotalAnnualContributionToAccount])
		{
			sscanf(
				parameters->inputVariablesUxStrings[kInputDistributionIndexTotalAnnualContributionToAccount], "%lf",
				&inputVariables[kInputDistributionIndexTotalAnnualContributionToAccount][ii]
			);
		}
		else
		{
			inputVariables[kInputDistributionIndexTotalAnnualContributionToAccount][ii] = getDefaultTotalAnnualContributionToAccount();
		}

		if (parameters->isInputVariableSet[kInputDistributionIndexCompoundedAnnualInterestRate])
		{
			sscanf(
				parameters->inputVariablesUxStrings[kInputDistributionIndexCompoundedAnnualInterestRate], "%lf",
				&inputVariables[kInputDistributionIndexCompoundedAnnualInterestRate][ii]
			);
		}
		else
		{
			inputVariables[kInputDistributionIndexCompoundedAnnualInterestRate][ii] = getDefaultCompoundedAnnualInterestRate();
		}

		if (parameters->isInputVariableSet[kInputDistributionIndexAssumedTaxRateOnInterest])
		{
			sscanf(
				parameters->inputVariablesUxStrings[kInputDistributionIndexAssumedTaxRateOnInterest], "%lf",
				&inputVariables[kInputDistributionIndexAssumedTaxRateOnInterest][ii]
			);
		}
		else
		{
			inputVariables[kInputDistributionIndexAssumedTaxRateOnInterest][ii] = getDefaultAssumedTaxRateOnInterest();
		}

		if (parameters->isInputVariableSet[kInputDistributionIndexWithdrawalRate])
		{
			sscanf(
				parameters->inputVariablesUxStrings[kInputDistributionIndexWithdrawalRate], "%lf",
				&inputVariables[kInputDistributionIndexWithdrawalRate][ii]
			);
		}
		else
		{
			inputVariables[kInputDistributionIndexWithdrawalRate][ii] = getDefaultWithdrawalRate();
		}
	}

	return;
}

double
calculateOutputUxHw(
	const KernelParameters *    parameters,
	size_t                      outputSelect,
	double *                    outputVariables)
{
	double  result              = 0.0;
	bool    calculateAllOutputs = (outputSelect == kOutputDistributionIndexMax);

	/*
	 *	Set the per-year input distributions via UxHw calls, unless they have
	 *	already been read from a CSV file.
	 */
	if (!parameters->isInputFromFileEnabled)
	{
		setInputVariables(parameters);
	}

	if (calculateAllOutputs)
	{
		futureValuesBothUxHw(
			parameters,
			&outputVariables[kOutputDistributionIndexFutureValueTaxed],
			&outputVariables[kOutputDistributionIndexFutureValueTaxedWithdrawal]
		);

		return outputVariables[kOutputDistributionIndexFutureValueTaxedWithdrawal];
	}

	if (outputSelect == kOutputDistributionIndexFutureValueTaxed)
	{
		result = outputVariables[kOutputDistributionIndexFutureValueTaxed] = futureValueTaxedUxHw(parameters);
	}

	if (calculateAllOutputs || (outputSelect == kOutputDistributionIndexFutureValueTaxedWithdrawal))
	{
		result = outputVariables[kOutputDistributionIndexFutureValueTaxedWithdrawal] = futureValueTaxFreeWithWithdrawalTaxUxHw(parameters);
	}

	return result;
}

double
calculateOutputMonteCarlo(
	const KernelParameters *    parameters,
	size_t                      outputSelect,
	size_t                      numberOfMonteCarloIterations,
	double *                    outputVariables,
	double *                    monteCarloOutputSamples)
{
	double result = 0.0;

	/*
	 *	Monte Carlo mode requires a single output to be selected, so
	 *	`outputSelect` is always one of the two output indices here. Fall
	 *	back to the first output rather than indexing `outputVariables` out
	 *	of bounds should that ever stop holding.
	 */
	size_t selectedOutput = (outputSelect < kOutputDistributionIndexMax)
	                ? outputSelect
	                : kOutputDistributionIndexFutureValueTaxed;

	for (size_t ii = 0; ii < numberOfMonteCarloIterations; ii++)
	{
		/*
		 *	Draw a fresh set of per-year input samples for this iteration,
		 *	unless the inputs have already been read from a CSV file, in
		 *	which case every iteration reuses the same inputs.
		 */
		if (!parameters->isInputFromFileEnabled)
		{
			setInputVariables(parameters);
		}

		if (selectedOutput == kOutputDistributionIndexFutureValueTaxed)
		{
			result = futureValueTaxedMonteCarlo(parameters);
		}
		else
		{
			result = futureValueTaxFreeWithWithdrawalTaxMonteCarlo(parameters);
		}

		monteCarloOutputSamples[ii] = result;
	}

	outputVariables[selectedOutput] = result;

	return result;
}
