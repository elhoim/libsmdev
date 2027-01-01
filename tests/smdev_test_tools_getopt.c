/*
 * Tools getopt functions test program
 *
 * Copyright (C) 2010-2026, Joachim Metz <joachim.metz@gmail.com>
 *
 * Refer to AUTHORS for acknowledgements.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include <common.h>
#include <file_stream.h>
#include <memory.h>
#include <narrow_string.h>
#include <system_string.h>
#include <types.h>
#include <wide_string.h>

#if defined( HAVE_STDLIB_H ) || defined( WINAPI )
#include <stdlib.h>
#endif

#include "smdev_test_macros.h"
#include "smdev_test_unused.h"

#include "../smdevtools/smdevtools_getopt.h"

/* The test options used by the tests
 */
static const smdevtools_option_t smdev_test_tools_getopt_options[] =
{
	{ 'c', "codepage", "The ASCII codepage" },
	{ 'h', NULL, "Print the usage information" },
	{ 0, "source", "The source device" },
	{ 'v', NULL, NULL }
};

/* Long options list to trigger line wrapping in usage output
 */
static const smdevtools_option_t smdev_test_tools_getopt_long_options[] =
{
	{ 'a', "first_option_argument", "First option help" },
	{ 'b', "second_option_argument", "Second option help" },
	{ 'c', "third_option_argument", "Third option help" },
	{ 'd', "fourth_option_argument", "Fourth option help" },
	{ 'h', NULL, "Print the usage information" },
	{ 'v', NULL, "Verbose output" },
	{ 'V', NULL, "Print version" },
	{ 0, "source_device_path_argument", "The source device path" }
};

/* Tests the smdevtools_getopt_get_options_string function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_tools_getopt_get_options_string(
     void )
{
	system_character_t options_string[ 16 ];

	size_t options_string_length = 0;
	int compare_result           = 0;
	int result                   = 0;

	/* Test regular cases
	 */
	result = smdevtools_getopt_get_options_string(
	          smdev_test_tools_getopt_options,
	          4,
	          options_string,
	          16 );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	options_string_length = system_string_length(
	                         options_string );

	SMDEV_TEST_ASSERT_EQUAL_SIZE(
	 "options_string_length",
	 options_string_length,
	 (size_t) 3 );

	compare_result = system_string_compare(
	                  options_string,
	                  _SYSTEM_STRING( "c:h" ),
	                  3 );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "compare_result",
	 compare_result,
	 0 );

	/* Test without options
	 */
	result = smdevtools_getopt_get_options_string(
	          smdev_test_tools_getopt_options,
	          0,
	          options_string,
	          16 );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_EQUAL_UINT8(
	 "options_string[ 0 ]",
	 (uint8_t) options_string[ 0 ],
	 0 );

	/* Test error cases
	 */
	result = smdevtools_getopt_get_options_string(
	          NULL,
	          4,
	          options_string,
	          16 );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	result = smdevtools_getopt_get_options_string(
	          smdev_test_tools_getopt_options,
	          4,
	          NULL,
	          16 );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	result = smdevtools_getopt_get_options_string(
	          smdev_test_tools_getopt_options,
	          4,
	          options_string,
	          0 );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	result = smdevtools_getopt_get_options_string(
	          smdev_test_tools_getopt_options,
	          4,
	          options_string,
	          1 );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	result = smdevtools_getopt_get_options_string(
	          smdev_test_tools_getopt_options,
	          4,
	          options_string,
	          3 );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	return( 1 );

on_error:
	return( 0 );
}

/* Tests the smdevtools_getopt_wrapped_fprint function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_tools_getopt_wrapped_fprint(
     void )
{
	char buffer[ 256 ];

	FILE *file_stream   = NULL;
	size_t iterator     = 0;
	size_t read_count   = 0;
	int compare_result  = 0;
	int number_of_lines = 0;
	int result          = 0;

	/* Test error cases
	 * The function should return without printing anything
	 */
	smdevtools_getopt_wrapped_fprint(
	 NULL,
	 20,
	 0,
	 "",
	 "The quick brown fox",
	 19 );

	smdevtools_getopt_wrapped_fprint(
	 stdout,
	 0,
	 0,
	 "",
	 "The quick brown fox",
	 19 );

	smdevtools_getopt_wrapped_fprint(
	 stdout,
	 20,
	 -1,
	 "",
	 "The quick brown fox",
	 19 );

	smdevtools_getopt_wrapped_fprint(
	 stdout,
	 20,
	 20,
	 "",
	 "The quick brown fox",
	 19 );

	smdevtools_getopt_wrapped_fprint(
	 stdout,
	 20,
	 0,
	 "",
	 NULL,
	 0 );

	smdevtools_getopt_wrapped_fprint(
	 stdout,
	 20,
	 0,
	 NULL,
	 "The quick brown fox",
	 19 );

	/* Test wrapping a text without indentation
	 */
	file_stream = file_stream_open(
	               _SYSTEM_STRING( "smdev_test_tools_getopt.log" ),
	               FILE_STREAM_OPEN_WRITE );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "file_stream",
	 file_stream );

	smdevtools_getopt_wrapped_fprint(
	 file_stream,
	 20,
	 0,
	 "",
	 "The quick brown fox jumps over the lazy dog",
	 43 );

	result = file_stream_close(
	          file_stream );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	file_stream = NULL;

	file_stream = file_stream_open(
	               _SYSTEM_STRING( "smdev_test_tools_getopt.log" ),
	               FILE_STREAM_OPEN_READ );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "file_stream",
	 file_stream );

	read_count = file_stream_read(
	              file_stream,
	              buffer,
	              sizeof( buffer ) );

	SMDEV_TEST_ASSERT_GREATER_THAN_INT(
	 "read_count",
	 (int) read_count,
	 0 );

	compare_result = narrow_string_compare(
	                  buffer,
	                  "The quick brown fox",
	                  19 );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "compare_result",
	 compare_result,
	 0 );

	SMDEV_TEST_ASSERT_EQUAL_UINT8(
	 "buffer[ 20 ]",
	 (uint8_t) buffer[ 20 ],
	 (uint8_t) '\n' );

	for( iterator = 0;
	     iterator < read_count;
	     iterator++ )
	{
		if( buffer[ iterator ] == '\n' )
		{
			number_of_lines++;
		}
	}
	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "number_of_lines",
	 number_of_lines,
	 3 );

	result = file_stream_close(
	          file_stream );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	file_stream = NULL;

	/* Test wrapping a text with indentation
	 */
	file_stream = file_stream_open(
	               _SYSTEM_STRING( "smdev_test_tools_getopt.log" ),
	               FILE_STREAM_OPEN_WRITE );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "file_stream",
	 file_stream );

	smdevtools_getopt_wrapped_fprint(
	 file_stream,
	 20,
	 4,
	 "\t",
	 "The quick brown fox jumps over the lazy dog",
	 43 );

	result = file_stream_close(
	          file_stream );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	file_stream = NULL;

	file_stream = file_stream_open(
	               _SYSTEM_STRING( "smdev_test_tools_getopt.log" ),
	               FILE_STREAM_OPEN_READ );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "file_stream",
	 file_stream );

	read_count = file_stream_read(
	              file_stream,
	              buffer,
	              sizeof( buffer ) );

	SMDEV_TEST_ASSERT_GREATER_THAN_INT(
	 "read_count",
	 (int) read_count,
	 0 );

	SMDEV_TEST_ASSERT_EQUAL_UINT8(
	 "buffer[ 17 ]",
	 (uint8_t) buffer[ 17 ],
	 (uint8_t) '\t' );

	SMDEV_TEST_ASSERT_EQUAL_UINT8(
	 "buffer[ 18 ]",
	 (uint8_t) buffer[ 18 ],
	 (uint8_t) ' ' );

	SMDEV_TEST_ASSERT_EQUAL_UINT8(
	 "buffer[ 21 ]",
	 (uint8_t) buffer[ 21 ],
	 (uint8_t) ' ' );

	SMDEV_TEST_ASSERT_EQUAL_UINT8(
	 "buffer[ 22 ]",
	 (uint8_t) buffer[ 22 ],
	 (uint8_t) 'f' );

	result = file_stream_close(
	          file_stream );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	file_stream = NULL;

	return( 1 );

on_error:
	if( file_stream != NULL )
	{
		file_stream_close(
		 file_stream );
	}
	return( 0 );
}

/* Tests the smdevtools_getopt_usage_fprint function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_tools_getopt_usage_fprint(
     void )
{
	char buffer[ 1024 ];

	FILE *file_stream   = NULL;
	char *search_result = NULL;
	size_t read_count   = 0;
	int result          = 0;

	/* Test error cases
	 * The function should return without printing anything
	 */
	smdevtools_getopt_usage_fprint(
	 NULL,
	 "smdevtest",
	 "Test description",
	 smdev_test_tools_getopt_options,
	 4 );

	smdevtools_getopt_usage_fprint(
	 stdout,
	 NULL,
	 "Test description",
	 smdev_test_tools_getopt_options,
	 4 );

	smdevtools_getopt_usage_fprint(
	 stdout,
	 "smdevtest",
	 "Test description",
	 NULL,
	 4 );

	/* Test printing the usage information
	 */
	file_stream = file_stream_open(
	               _SYSTEM_STRING( "smdev_test_tools_getopt.log" ),
	               FILE_STREAM_OPEN_WRITE );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "file_stream",
	 file_stream );

	smdevtools_getopt_usage_fprint(
	 file_stream,
	 "smdevtest",
	 "Test description",
	 smdev_test_tools_getopt_options,
	 4 );

	result = file_stream_close(
	          file_stream );

	file_stream = NULL;

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	file_stream = file_stream_open(
	               _SYSTEM_STRING( "smdev_test_tools_getopt.log" ),
	               FILE_STREAM_OPEN_READ );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "file_stream",
	 file_stream );

	read_count = file_stream_read(
	              file_stream,
	              buffer,
	              sizeof( buffer ) );

	SMDEV_TEST_ASSERT_GREATER_THAN_INT(
	 "read_count",
	 (int) read_count,
	 0 );

	search_result = narrow_string_search_string(
	                 buffer,
	                 "Usage:",
	                 6 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "usage",
	 search_result );

	search_result = narrow_string_search_string(
	                 buffer,
	                 "codepage",
	                 8 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "codepage",
	 search_result );

	search_result = narrow_string_search_string(
	                 buffer,
	                 "source",
	                 6 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "source",
	 search_result );

	result = file_stream_close(
	          file_stream );

	file_stream = NULL;

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* Test printing long usage information that wraps across lines
	 */
	file_stream = file_stream_open(
	               _SYSTEM_STRING( "smdev_test_tools_getopt.log" ),
	               FILE_STREAM_OPEN_WRITE );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "file_stream",
	 file_stream );

	smdevtools_getopt_usage_fprint(
	 file_stream,
	 "smdevtest",
	 NULL,
	 smdev_test_tools_getopt_long_options,
	 8 );

	result = file_stream_close(
	          file_stream );

	file_stream = NULL;

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	return( 1 );

on_error:
	if( file_stream != NULL )
	{
		file_stream_close(
		 file_stream );
	}
	return( 0 );
}

/* Tests the smdevtools_getopt_usage_fprint function with a long fixed position argument
 * Returns 1 if successful or 0 if not
 */
int smdev_test_tools_getopt_usage_fprint_long_argument(
     void )
{
	char buffer[ 1024 ];

	smdevtools_option_t options[ 2 ] = {
		{ 'h', NULL, "shows this help" },
		{ 0, "a_very_long_name_of_a_fixed_position_argument_that_does_not_fit_on_the_same_line_as_the_usage", "the source" } };

	FILE *file_stream   = NULL;
	char *search_result = NULL;
	size_t read_count   = 0;
	int result          = 0;

	/* Test that a fixed position argument that does not fit is printed on a new line
	 */
	file_stream = file_stream_open(
	               _SYSTEM_STRING( "smdev_test_tools_getopt.log" ),
	               FILE_STREAM_OPEN_WRITE );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "file_stream",
	 file_stream );

	smdevtools_getopt_usage_fprint(
	 file_stream,
	 "smdevtest",
	 NULL,
	 options,
	 2 );

	result = file_stream_close(
	          file_stream );

	file_stream = NULL;

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	file_stream = file_stream_open(
	               _SYSTEM_STRING( "smdev_test_tools_getopt.log" ),
	               FILE_STREAM_OPEN_READ );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "file_stream",
	 file_stream );

	read_count = file_stream_read(
	              file_stream,
	              buffer,
	              sizeof( buffer ) - 1 );

	SMDEV_TEST_ASSERT_GREATER_THAN_INT(
	 "read_count",
	 (int) read_count,
	 0 );

	buffer[ read_count ] = 0;

	search_result = narrow_string_search_string(
	                 buffer,
	                 "[ -h ]\n                 a_very_long_name",
	                 read_count );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "search_result",
	 search_result );

	result = file_stream_close(
	          file_stream );

	file_stream = NULL;

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	return( 1 );

on_error:
	if( file_stream != NULL )
	{
		file_stream_close(
		 file_stream );
	}
	return( 0 );
}

/* The main program
 */
#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
int wmain(
     int argc SMDEV_TEST_ATTRIBUTE_UNUSED,
     wchar_t * const argv[] SMDEV_TEST_ATTRIBUTE_UNUSED )
#else
int main(
     int argc SMDEV_TEST_ATTRIBUTE_UNUSED,
     char * const argv[] SMDEV_TEST_ATTRIBUTE_UNUSED )
#endif
{
	SMDEV_TEST_UNREFERENCED_PARAMETER( argc )
	SMDEV_TEST_UNREFERENCED_PARAMETER( argv )

	SMDEV_TEST_RUN(
	 "smdevtools_getopt_get_options_string",
	 smdev_test_tools_getopt_get_options_string );

	SMDEV_TEST_RUN(
	 "smdevtools_getopt_wrapped_fprint",
	 smdev_test_tools_getopt_wrapped_fprint );

	SMDEV_TEST_RUN(
	 "smdevtools_getopt_usage_fprint",
	 smdev_test_tools_getopt_usage_fprint );

	SMDEV_TEST_RUN(
	 "smdevtools_getopt_usage_fprint with long argument",
	 smdev_test_tools_getopt_usage_fprint_long_argument );

	return( EXIT_SUCCESS );

on_error:
	return( EXIT_FAILURE );
}
