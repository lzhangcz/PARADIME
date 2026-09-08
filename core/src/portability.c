/*
 * The portability contract has no run-time component: including the header
 * is what checks it. This translation unit exists so that every toolchain
 * building paradime_core compiles those assertions on every build, rather
 * than only the translation units that happen to need the header.
 *
 * The assertions are file-scope typedef declarations, so this file satisfies
 * the ISO C requirement that a translation unit contain at least one
 * declaration without needing anything further.
 */
#include "paradime/portability.h"
