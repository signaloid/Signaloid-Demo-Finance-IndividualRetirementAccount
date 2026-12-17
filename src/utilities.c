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

#include <ctype.h>
#include <errno.h>
#include <getopt.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <limits.h>
#include <uxhw.h>
#include "utilities.h"

CommonConstantReturnType
setDefaultCommandLineArguments(CommandLineArguments * arguments)
{
	if (arguments == NULL)
	{
		fprintf(stderr, "Error: Arguments pointer is NULL.\n");

		return kCommonConstantReturnTypeError;
	}

/*
 *	Older GCC versions have a bug which gives a spurious warning for the C universal zero
 *	initializer `{0}`. Any workaround makes the code less portable or prevents the common code
 *	from adding new fields to the `CommonCommandLineArguments` struct. Therefore, we surpress
 *	this warning.
 *
 *	See https://gcc.gnu.org/bugzilla/show_bug.cgi?id=53119.
 */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmissing-braces"

	/*
	 *	This zero-fills every Ux string and clears every `isInputVariableSet`
	 *	flag, so an unset input variable falls back to its default
	 *	distribution in the kernels.
	 */
	*arguments = (CommandLineArguments)
	{
		.common             = (CommonCommandLineArguments) { 0 },
		.kernelParameters   = (KernelParameters) {
			.numberOfYearsToRetirement  = kDemoFinanceIraDefaultNumberOfYearsToRetirement,
			.inputVariablesUxStrings    = { "" },
			.isInputVariableSet         = { false },
			.isInputFromFileEnabled     = false,
			.inputVariables             = { NULL },
		},
	};

#pragma GCC diagnostic pop

	return kCommonConstantReturnTypeSuccess;
}

#ifdef NO_OS_AVAILABLE
CommonConstantReturnType
setNoOSCommandLineArguments(CommandLineArguments * arguments)
{
	/*
	 *	Start from the defaults so that every demo-specific field is
	 *	initialized, then override the ones the no-OS build fixes.
	 */
	if (setDefaultCommandLineArguments(arguments) != kCommonConstantReturnTypeSuccess)
	{
		return kCommonConstantReturnTypeError;
	}

	arguments->common.isWriteToFileEnabled          = false;
	arguments->common.isTimingEnabled               = false;
	arguments->common.numberOfMonteCarloIterations  = 1;
	arguments->common.outputSelect                  = kOutputDistributionIndexMax;
	arguments->common.isOutputSelected              = true;
	arguments->common.isVerbose                 = false;
	arguments->common.isInputFromFileEnabled    = false;
	arguments->common.isOutputJSONMode          = false;
	arguments->common.isHelpEnabled             = false;
	arguments->common.isMonteCarloMode          = false;
	arguments->common.isSingleShotExecution     = true;

	arguments->kernelParameters.numberOfYearsToRetirement = kDemoFinanceIraNoOSNumberOfYearsToRetirement;

 #ifdef NUMBER_OF_YEARS_TO_RETIREMENT
	arguments->kernelParameters.numberOfYearsToRetirement = (size_t) NUMBER_OF_YEARS_TO_RETIREMENT;
 #endif
 #ifdef COMPOUNDED_ANNUAL_INTEREST_RATE
	snprintf(
		arguments->kernelParameters.inputVariablesUxStrings[kInputDistributionIndexCompoundedAnnualInterestRate], kCommonConstantMaxCharsPerLine, "%s",
		(char *) COMPOUNDED_ANNUAL_INTEREST_RATE
	);
	arguments->kernelParameters.isInputVariableSet[kInputDistributionIndexCompoundedAnnualInterestRate] = true;
 #endif
 #ifdef TOTAL_ANNUAL_CONTRIBUTION_TO_ACCOUNT
	snprintf(
		arguments->kernelParameters.inputVariablesUxStrings[kInputDistributionIndexTotalAnnualContributionToAccount], kCommonConstantMaxCharsPerLine, "%s",
		(char *) TOTAL_ANNUAL_CONTRIBUTION_TO_ACCOUNT
	);
	arguments->kernelParameters.isInputVariableSet[kInputDistributionIndexTotalAnnualContributionToAccount] = true;
 #endif
 #ifdef ASSUMED_TAX_RATE_ON_INTEREST_ARG
	snprintf(
		arguments->kernelParameters.inputVariablesUxStrings[kInputDistributionIndexAssumedTaxRateOnInterest], kCommonConstantMaxCharsPerLine, "%s",
		(char *) ASSUMED_TAX_RATE_ON_INTEREST_ARG
	);
	arguments->kernelParameters.isInputVariableSet[kInputDistributionIndexAssumedTaxRateOnInterest] = true;
 #endif
 #ifdef WITHDRAWAL_RATE
	snprintf(
		arguments->kernelParameters.inputVariablesUxStrings[kInputDistributionIndexWithdrawalRate], kCommonConstantMaxCharsPerLine, "%s",
		(char *) WITHDRAWAL_RATE
	);
	arguments->kernelParameters.isInputVariableSet[kInputDistributionIndexWithdrawalRate] = true;
 #endif

	return kCommonConstantReturnTypeSuccess;
}
#endif

void
printUsage(void)
{
	fprintf(
		stderr,
		"Example: Personal Finance: Tax-Free Retirement Account (Roth IRA) or Keogh Plan - "
		"Signaloid version\n"
	);
	fprintf(stderr, "\n");

	fprintf(stderr, "Usage: Valid command-line arguments are:\n");
	fprintf(
		stderr,
		"\t[-i, --input <Path to input CSV file : str>] (Read inputs from file.)\n"
		"\t[-o, --output <Path to output CSV file : str>] (Specify the output file.)\n"
		"\t[-S, --select-output <output : int>] (Compute 0-indexed output. By default, all outputs are computed.)\n"
		"\t[-M, --multiple-executions <Number of executions : int> (Default: 1)] (Repeated execute kernel for benchmarking.)\n"
		"\t[-T, --time] (Timing mode: Times and prints the timing of the kernel execution.)\n"
		"\t[-j, --json] (Print output in JSON format.)\n"
		"\t[-h, --help] (Display this help message.)\n"
		"\t[-n, --number-of-years <The number of years to retirement : int in [0, inf)> (Default: %d)]\n"
		"\t[-c, --compounded-annual-interest-rate <The compounded annual interest rate expressed as a percentage: double> (Default: Uniform(%.1"SignaloidParticleModifier
		"f, %.1"SignaloidParticleModifier"f))]\n"
		"\t[-t, --total-annual-contribution-to-account <The total annual contribution to the account : double> (Default: Uniform(%.1"SignaloidParticleModifier
		"f, %.1"SignaloidParticleModifier"f))]\n"
		"\t[-r, --assumed-tax-rate-on-interest <The assumed tax rate on interest expressed as a percentage : double> (Default: Uniform(%.1"SignaloidParticleModifier
		"f, %.1"SignaloidParticleModifier"f))]\n"
		"\t[-w, --withdrawal-rate <The withdrawal rate expressed as a percentage : double> (Default: Uniform(%.1"SignaloidParticleModifier
		"f, %.1"SignaloidParticleModifier"f))]\n",
		kDemoFinanceIraDefaultNumberOfYearsToRetirement,
		kDefaultInputDistributionConstantAnnualInterestRateMin,
		kDefaultInputDistributionConstantAnnualInterestRateMax,
		kDefaultInputDistributionConstantAnnualContributionMin,
		kDefaultInputDistributionConstantAnnualContributionMax,
		kDefaultInputDistributionConstantTaxRateInterestMin,
		kDefaultInputDistributionConstantTaxRateInterestMax,
		kDefaultInputDistributionConstantWithdrawalRateMin,
		kDefaultInputDistributionConstantWithdrawalRateMax
	);

	fprintf(stderr, "\n");

	return;
}

CommonConstantReturnType
getCommandLineArguments(int argc, char *  argv[], CommandLineArguments *  arguments)
{
#ifdef NO_OS_AVAILABLE
	/*
	 *	The no-OS build has no command line to parse, so ignore `argc` and
	 *	`argv` and use the hard-coded configuration instead.
	 */
	(void) argc;
	(void) argv;

	puts("Using hard coded command line arguments");

	return setNoOSCommandLineArguments(arguments);

#else
	const char *    numberOfYearsToRetirementArg        = NULL;
	const char *    compoundedAnnualInterestRateArg     = NULL;
	const char *    totalAnnualContributionToAccountArg = NULL;
	const char *    assumedTaxRateOnInterestArg         = NULL;
	const char *    withdrawalRateArg           = NULL;
	bool            distributionalArgumentGiven = false;
	bool            inputVariableArgumentGiven  = false;
	const char      kConstantStringUx[]         = "Ux";

	if (arguments == NULL)
	{
		fprintf(stderr, "Error: The provided pointer to arguments is NULL.\n");

		return kCommonConstantReturnTypeError;
	}

	if (setDefaultCommandLineArguments(arguments) != kCommonConstantReturnTypeSuccess)
	{
		return kCommonConstantReturnTypeError;
	}

	DemoOption options[] = {
		{
			.opt    = "n", .optAlternative = "number-of-years",
			.hasArg = true, .foundArg = &numberOfYearsToRetirementArg, .foundOpt = NULL
		},
		{
			.opt    = "c", .optAlternative = "compounded-annual-interest-rate",
			.hasArg = true, .foundArg = &compoundedAnnualInterestRateArg, .foundOpt = NULL
		},
		{
			.opt    = "t", .optAlternative = "total-annual-contribution-to-account",
			.hasArg = true, .foundArg = &totalAnnualContributionToAccountArg, .foundOpt = NULL
		},
		{
			.opt    = "r", .optAlternative = "assumed-tax-rate-on-interest",
			.hasArg = true, .foundArg = &assumedTaxRateOnInterestArg, .foundOpt = NULL
		},
		{
			.opt    = "w", .optAlternative = "withdrawal-rate",
			.hasArg = true, .foundArg = &withdrawalRateArg, .foundOpt = NULL
		},
		{ 0 },
	};

	if (parseArgs(argc, argv, &arguments->common, options) != kCommonConstantReturnTypeSuccess)
	{
		fprintf(stderr, "Parsing command-line arguments failed\n");
		printUsage();

		return kCommonConstantReturnTypeError;
	}

	if (arguments->common.isHelpEnabled)
	{
		printUsage();

		exit(EXIT_SUCCESS);
	}

	if (((strcmp(arguments->common.outputFilePath, "") != 0) || arguments->common.isWriteToFileEnabled) && (!arguments->common.isOutputJSONMode))
	{
		printf("The output will be stored in the file: %s\n", arguments->common.outputFilePath);
	}

	if (!arguments->common.isOutputSelected)
	{
		arguments->common.outputSelect = kOutputDistributionIndexMax;
	}
	else if (arguments->common.outputSelect > kOutputDistributionIndexMax)
	{
		fprintf(stderr, "Error: Output select option must be in the range [0, %d].\n", kOutputDistributionIndexMax);

		return kCommonConstantReturnTypeError;
	}

	if (arguments->common.isVerbose)
	{
		fprintf(stderr, "Error: Verbose mode is not supported by this application.\n");

		return kCommonConstantReturnTypeError;
	}

	/*
	 *	When all outputs are selected, we cannot be in Monte Carlo mode.
	 */
	if (arguments->common.outputSelect == kOutputDistributionIndexMax)
	{
		if (arguments->common.isMonteCarloMode)
		{
			fprintf(stderr, "Error: Please select a single output when in Monte Carlo mode.\n");

			return kCommonConstantReturnTypeError;
		}
	}

	if (numberOfYearsToRetirementArg != NULL)
	{
		int value;
		int ret = parseIntChecked(numberOfYearsToRetirementArg, &value);

		if (ret != kCommonConstantReturnTypeSuccess)
		{
			fprintf(stderr, "Error: The number of years to retirement must be an integer.\n");
			printUsage();

			return kCommonConstantReturnTypeError;
		}

		if (value < 0)
		{
			fprintf(stderr, "Error: The number of years to retirement must be non-negative.\n");
			printUsage();

			return kCommonConstantReturnTypeError;
		}

		arguments->kernelParameters.numberOfYearsToRetirement = (size_t) value;
	}

	if (compoundedAnnualInterestRateArg != NULL)
	{
		int ret = snprintf(
			arguments->kernelParameters.inputVariablesUxStrings[kInputDistributionIndexCompoundedAnnualInterestRate], kCommonConstantMaxCharsPerLine, "%s",
			compoundedAnnualInterestRateArg
		);

		if (arguments->common.isMonteCarloMode)
		{
			if (strstr(compoundedAnnualInterestRateArg, kConstantStringUx) != NULL)
			{
				fprintf(stderr, "Error: Native Monte Carlo is not compatible with Ux strings from command line.\n");

				return kCommonConstantReturnTypeError;
			}
		}

		if ((ret < 0) || (ret >= kCommonConstantMaxCharsPerLine))
		{
			fprintf(stderr, "Error: Could not read the value of the compounded annual interest rate from command-line arguments.\n");
			printUsage();

			return kCommonConstantReturnTypeError;
		}

		arguments->kernelParameters.isInputVariableSet[kInputDistributionIndexCompoundedAnnualInterestRate] = true;
	}

	if (totalAnnualContributionToAccountArg != NULL)
	{
		int ret = snprintf(
			arguments->kernelParameters.inputVariablesUxStrings[kInputDistributionIndexTotalAnnualContributionToAccount], kCommonConstantMaxCharsPerLine, "%s",
			totalAnnualContributionToAccountArg
		);

		if (arguments->common.isMonteCarloMode)
		{
			if (strstr(totalAnnualContributionToAccountArg, kConstantStringUx) != NULL)
			{
				fprintf(stderr, "Error: Native Monte Carlo is not compatible with Ux strings from command line.\n");

				return kCommonConstantReturnTypeError;
			}
		}

		if ((ret < 0) || (ret >= kCommonConstantMaxCharsPerLine))
		{
			fprintf(stderr, "Error: Could not read the value of the total annual contribution to account from command-line arguments.\n");
			printUsage();

			return kCommonConstantReturnTypeError;
		}

		arguments->kernelParameters.isInputVariableSet[kInputDistributionIndexTotalAnnualContributionToAccount] = true;
	}

	if (assumedTaxRateOnInterestArg != NULL)
	{
		int ret = snprintf(
			arguments->kernelParameters.inputVariablesUxStrings[kInputDistributionIndexAssumedTaxRateOnInterest], kCommonConstantMaxCharsPerLine, "%s",
			assumedTaxRateOnInterestArg
		);

		if (arguments->common.isMonteCarloMode)
		{
			if (strstr(assumedTaxRateOnInterestArg, kConstantStringUx) != NULL)
			{
				fprintf(stderr, "Error: Native Monte Carlo is not compatible with Ux strings from command line.\n");

				return kCommonConstantReturnTypeError;
			}
		}

		if ((ret < 0) || (ret >= kCommonConstantMaxCharsPerLine))
		{
			fprintf(stderr, "Error: Could not read the value of the assumed tax rate on interest from command-line arguments.\n");
			printUsage();

			return kCommonConstantReturnTypeError;
		}

		arguments->kernelParameters.isInputVariableSet[kInputDistributionIndexAssumedTaxRateOnInterest] = true;
	}

	if (withdrawalRateArg != NULL)
	{
		int ret = snprintf(
			arguments->kernelParameters.inputVariablesUxStrings[kInputDistributionIndexWithdrawalRate], kCommonConstantMaxCharsPerLine, "%s",
			withdrawalRateArg
		);

		if (arguments->common.isMonteCarloMode)
		{
			if (strstr(withdrawalRateArg, kConstantStringUx) != NULL)
			{
				fprintf(stderr, "Error: Native Monte Carlo is not compatible with Ux strings from command line.\n");

				return kCommonConstantReturnTypeError;
			}
		}

		if ((ret < 0) || (ret >= kCommonConstantMaxCharsPerLine))
		{
			fprintf(stderr, "Error: Could not read the value of the withdrawal rate from command-line arguments.\n");
			printUsage();

			return kCommonConstantReturnTypeError;
		}

		arguments->kernelParameters.isInputVariableSet[kInputDistributionIndexWithdrawalRate] = true;
	}

	/*
	 *	Record whether any input variable was given on the command line, and
	 *	whether any of those was a distributional (`Ux`) value, so that the
	 *	checks below can act on them.
	 */
	const char *const inputVariableArgs[] = {
		compoundedAnnualInterestRateArg,
		totalAnnualContributionToAccountArg,
		assumedTaxRateOnInterestArg,
		withdrawalRateArg,
	};

	for (size_t ii = 0; ii < sizeof(inputVariableArgs) / sizeof(inputVariableArgs[0]); ii++)
	{
		if (inputVariableArgs[ii] == NULL)
		{
			continue;
		}

		inputVariableArgumentGiven = true;

		if (strstr(inputVariableArgs[ii], kConstantStringUx) != NULL)
		{
			distributionalArgumentGiven = true;
		}
	}

	/*
	 *	Monte Carlo mode does not work with command-line parameters.
	 */
	if (distributionalArgumentGiven && (arguments->common.isMonteCarloMode))
	{
		fprintf(stderr, "Error: Monte Carlo mode cannot work with distributional arguments.\n");

		return kCommonConstantReturnTypeError;
	}

	/*
	 *	We prioritize inputs given from CSV file.
	 */
	if (inputVariableArgumentGiven && (arguments->common.isInputFromFileEnabled))
	{
		fprintf(stderr, "Warning: When reading data from an input file, input variable arguments are ignored.\n");
	}

	arguments->kernelParameters.isInputFromFileEnabled = arguments->common.isInputFromFileEnabled;

	return kCommonConstantReturnTypeSuccess;

#endif
}

CommonConstantReturnType
prepareCSVInputVariables(
	CommandLineArguments *  arguments,
	double *                CSVInputVariables[kInputDistributionIndexMax])
{
	const char * inputCSVHeaders[] = {
		"total_annual_contribution",
		"compounded_annual_interest_percentage",
		"withdrawal_rate_percentage",
		"assumed_tax_rate_on_interest_percentage"
	};

	size_t numberOfYearsToRetirement = arguments->kernelParameters.numberOfYearsToRetirement;

	/*
	 *	We deliberately re-read the CSV file once per year rather than reading
	 *	it once and reusing the result. Each call builds its distributions with
	 *	a fresh `UxHwDoubleDistFromSamples()`, so every year gets an independent
	 *	copy of each input distribution. Hoisting the read out of this loop
	 *	would instead share one variable across all years, which correlation-
	 *	tracking cores would (correctly) treat as perfectly correlated years and
	 *	which would not match the per-year independent draws that
	 *	`setInputVariables()` performs for the default inputs.
	 */
	for (size_t ii = 0; ii < numberOfYearsToRetirement; ii++)
	{
		double                      tempInputVariables[kInputDistributionIndexMax];
		CommonConstantReturnType    ret;

		ret = readInputDoubleDistributionsFromCSV(
			arguments->common.inputFilePath,
			inputCSVHeaders,
			tempInputVariables,
			kInputDistributionIndexMax
		);

		if (ret != kCommonConstantReturnTypeSuccess)
		{
			fprintf(stderr, "Error: Could not read from input CSV file \"%s\".\n", arguments->common.inputFilePath);

			return kCommonConstantReturnTypeError;
		}

		for (size_t jj = 0; jj < kInputDistributionIndexMax; jj++)
		{
			CSVInputVariables[jj][ii] = tempInputVariables[jj];
		}
	}

	return kCommonConstantReturnTypeSuccess;
}
