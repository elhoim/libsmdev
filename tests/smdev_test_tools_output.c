/*
 * Tools output functions test program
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
#include <narrow_string.h>
#include <system_string.h>
#include <types.h>

#include <stdio.h>

#if defined( HAVE_IO_H ) || defined( WINAPI )
#include <io.h>
#endif

#if defined( HAVE_STDARG_H ) || defined( WINAPI )
#include <stdarg.h>
#endif

#if defined( HAVE_STDLIB_H ) || defined( WINAPI )
#include <stdlib.h>
#endif

#if defined( HAVE_GNU_DL_DLSYM ) && defined( HAVE_STDARG_H ) && defined( __GNUC__ ) && !defined( __clang__ ) && !defined( __CYGWIN__ ) && !defined( LIBSMDEV_DLL_IMPORT ) && !defined( __SANITIZE_ADDRESS__ )
#if !defined( __USE_GNU )
#define __USE_GNU
#define SMDEV_TEST_DEFINITION_GNU
#endif

#include <dlfcn.h>

#if defined( SMDEV_TEST_DEFINITION_GNU )
#undef __USE_GNU
#undef SMDEV_TEST_DEFINITION_GNU
#endif

#define HAVE_SMDEV_TEST_FUNCTION_HOOK	1
#endif

#include "smdev_test_libcerror.h"
#include "smdev_test_macros.h"
#include "smdev_test_unused.h"

#include "../smdevtools/smdevtools_output.h"

/* Tests the smdevtools_output_initialize function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_tools_output_initialize(
     void )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	/* Test regular cases
	 */
	result = smdevtools_output_initialize(
	          _IONBF,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = smdevtools_output_initialize(
	          -1,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Tests the smdevtools_output_copyright_fprint function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_tools_output_copyright_fprint(
     void )
{
	char buffer[ 512 ];

	FILE *file_stream = NULL;
	size_t read_count = 0;
	int result        = 0;

	/* Test error cases
	 * The function should return without printing anything
	 */
	smdevtools_output_copyright_fprint(
	 NULL );

	/* Test printing the copyright information
	 */
	file_stream = file_stream_open(
	               _SYSTEM_STRING( "smdev_test_tools_output.log" ),
	               FILE_STREAM_OPEN_WRITE );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "file_stream",
	 file_stream );

	smdevtools_output_copyright_fprint(
	 file_stream );

	result = file_stream_close(
	          file_stream );

	file_stream = NULL;

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	file_stream = file_stream_open(
	               _SYSTEM_STRING( "smdev_test_tools_output.log" ),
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

/* Tests the smdevtools_output_version_fprint and smdevtools_output_version_detailed_fprint functions
 * Returns 1 if successful or 0 if not
 */
int smdev_test_tools_output_version_fprint(
     void )
{
	char buffer[ 512 ];

	FILE *file_stream = NULL;
	size_t read_count = 0;
	int result        = 0;

	/* Test error cases
	 * The functions should return without printing anything
	 */
	smdevtools_output_version_fprint(
	 NULL,
	 "smdevtest" );

	smdevtools_output_version_fprint(
	 stdout,
	 NULL );

	smdevtools_output_version_detailed_fprint(
	 NULL,
	 "smdevtest" );

	smdevtools_output_version_detailed_fprint(
	 stdout,
	 NULL );

	/* Test printing the version information
	 */
	file_stream = file_stream_open(
	               _SYSTEM_STRING( "smdev_test_tools_output.log" ),
	               FILE_STREAM_OPEN_WRITE );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "file_stream",
	 file_stream );

	smdevtools_output_version_fprint(
	 file_stream,
	 "smdevtest" );

	result = file_stream_close(
	          file_stream );

	file_stream = NULL;

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	file_stream = file_stream_open(
	               _SYSTEM_STRING( "smdev_test_tools_output.log" ),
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

	result = narrow_string_compare(
	          buffer,
	          "smdevtest",
	          9 );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "compare",
	 result,
	 0 );

	result = file_stream_close(
	          file_stream );

	file_stream = NULL;

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* Test printing the detailed version information
	 */
	file_stream = file_stream_open(
	               _SYSTEM_STRING( "smdev_test_tools_output.log" ),
	               FILE_STREAM_OPEN_WRITE );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "file_stream",
	 file_stream );

	smdevtools_output_version_detailed_fprint(
	 file_stream,
	 "smdevtest" );

	result = file_stream_close(
	          file_stream );

	file_stream = NULL;

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	file_stream = file_stream_open(
	               _SYSTEM_STRING( "smdev_test_tools_output.log" ),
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

	result = narrow_string_compare(
	          buffer,
	          "smdevtest",
	          9 );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "compare",
	 result,
	 0 );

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

#if defined( HAVE_SMDEV_TEST_FUNCTION_HOOK )

static int smdev_test_setvbuf_attempts_before_fail = -1;

/* Custom setvbuf for testing output initialization error cases
 * Returns 0 if successful or -1 on error
 */
int setvbuf(
     FILE *stream,
     char *buffer,
     int mode,
     size_t size )
{
	static int (*smdev_test_real_setvbuf)(FILE *, char *, int, size_t) = NULL;

	if( smdev_test_setvbuf_attempts_before_fail == 0 )
	{
		smdev_test_setvbuf_attempts_before_fail = -1;

		return( -1 );
	}
	else if( smdev_test_setvbuf_attempts_before_fail > 0 )
	{
		smdev_test_setvbuf_attempts_before_fail--;
	}
	if( smdev_test_real_setvbuf == NULL )
	{
		smdev_test_real_setvbuf = dlsym(
		                           RTLD_NEXT,
		                           "setvbuf" );

		if( smdev_test_real_setvbuf == NULL )
		{
			return( -1 );
		}
	}
	return( smdev_test_real_setvbuf(
	         stream,
	         buffer,
	         mode,
	         size ) );
}

/* Tests the smdevtools_output_initialize function with setvbuf failing
 * Returns 1 if successful or 0 if not
 */
int smdev_test_tools_output_initialize_setvbuf_errors(
     void )
{
	libcerror_error_t *error = NULL;
	int result               = 0;
	int test_number          = 0;

	/* Test where setting the IO mode of stdout and of stderr fails
	 */
	for( test_number = 0;
	     test_number < 2;
	     test_number++ )
	{
		smdev_test_setvbuf_attempts_before_fail = test_number;

		result = smdevtools_output_initialize(
		          _IONBF,
		          &error );

		SMDEV_TEST_ASSERT_EQUAL_INT(
		 "smdev_test_setvbuf_attempts_before_fail",
		 smdev_test_setvbuf_attempts_before_fail,
		 -1 );

		SMDEV_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		SMDEV_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );
	}
	return( 1 );

on_error:
	smdev_test_setvbuf_attempts_before_fail = -1;

	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

#endif /* defined( HAVE_SMDEV_TEST_FUNCTION_HOOK ) */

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
	 "smdevtools_output_initialize",
	 smdev_test_tools_output_initialize );

	SMDEV_TEST_RUN(
	 "smdevtools_output_copyright_fprint",
	 smdev_test_tools_output_copyright_fprint );

	SMDEV_TEST_RUN(
	 "smdevtools_output_version_fprint",
	 smdev_test_tools_output_version_fprint );

#if defined( HAVE_SMDEV_TEST_FUNCTION_HOOK )

	SMDEV_TEST_RUN(
	 "smdevtools_output_initialize setvbuf errors",
	 smdev_test_tools_output_initialize_setvbuf_errors );

#endif /* defined( HAVE_SMDEV_TEST_FUNCTION_HOOK ) */

	return( EXIT_SUCCESS );

on_error:
	return( EXIT_FAILURE );
}
