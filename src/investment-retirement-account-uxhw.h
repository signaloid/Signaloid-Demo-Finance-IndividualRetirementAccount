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
#include "kernel.h"

/**
 *	@brief	Calculate the future value of a retirement account funded with
 *		yearly taxable payments, compounded annually, using UxHw
 *		distributional arithmetic. Each element of the per-year input arrays
 *		is a `double` that also carries a complete probability distribution,
 *		so a single evaluation of the compounding recurrence yields the
 *		distribution of the future value.
 *
 *	@param	parameters	: The kernel inputs. Applies `numberOfYearsToRetirement` years
 *			  of compounding to the per-year total contribution to the
 *			  account, compounded annual interest rate and assumed tax rate
 *			  on the interest (both percentages) in `inputVariables`.
 *	@return	double		: Returns the distribution of the future value of the account.
 */
double
futureValueTaxedUxHw(const KernelParameters * parameters);

/**
 *	@brief	Calculate the future value of a tax-free retirement account,
 *		compounded annually, using UxHw distributional arithmetic. Each
 *		year's contribution is reduced by that year's withdrawal rate
 *		before it enters the account, and the interest it earns is not
 *		taxed. As above, a single evaluation of the compounding recurrence
 *		over distributional inputs yields the distribution of the future
 *		value.
 *
 *	@param	parameters	: The kernel inputs. Applies `numberOfYearsToRetirement` years
 *			  of compounding to the per-year total contribution to the
 *			  account, compounded annual interest rate and withdrawal rate
 *			  (both percentages) in `inputVariables`.
 *	@return	double		: Returns the distribution of the future value of the account.
 */
double
futureValueTaxFreeWithWithdrawalTaxUxHw(const KernelParameters * parameters);

/**
 *	@brief	Calculate both future values in one pass, sharing the per-year
 *		`compoundedAnnualInterestRate[ii] / 100` between the two
 *		recurrences. Gives the same values as calling
 *		`futureValueTaxedUxHw()` and `futureValueTaxFreeWithWithdrawalTaxUxHw()`.
 */
void
futureValuesBothUxHw(
	const KernelParameters *    parameters,
	double *                    futureValueTaxed,
	double *                    futureValueTaxFree);
