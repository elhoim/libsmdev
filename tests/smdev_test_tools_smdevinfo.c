/*
 * Tools smdevinfo functions test program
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
#include <system_string.h>
#include <types.h>

#include <stdio.h>

#if defined( HAVE_STDLIB_H ) || defined( WINAPI )
#include <stdlib.h>
#endif

#if defined( HAVE_STRING_H ) || defined( WINAPI )
#include <string.h>
#endif

#if defined( HAVE_UNISTD_H )
#include <unistd.h>
#endif

#include "smdev_test_function_hooks.h"
#include "smdev_test_libcerror.h"
#include "smdev_test_macros.h"
#include "smdev_test_memory.h"
#include "smdev_test_unused.h"

#if defined( SMDEV_TEST_FUNCTION_HOOKS )
#if !defined( __USE_GNU )
#define __USE_GNU
#define SMDEV_TEST_DEFINITION_GNU
#endif

#include <dlfcn.h>

#if defined( SMDEV_TEST_DEFINITION_GNU )
#undef __USE_GNU
#undef SMDEV_TEST_DEFINITION_GNU
#endif
#endif

#include "../libsmdev/libsmdev_handle.h"

#include "../smdevtools/info_handle.h"
#include "../smdevtools/smdevtools_getopt.h"
#include "../smdevtools/smdevtools_libcnotify.h"
#include "../smdevtools/smdevtools_signal.h"

/* smdevinfo.c is built with its main function renamed to smdevinfo_main,
 * to be able to call it from the tests
 */
#undef main
#undef wmain

extern info_handle_t *smdevinfo_info_handle;
extern int smdevinfo_abort;

void smdevinfo_signal_handler(
      smdevtools_signal_t signal );

#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
int smdevinfo_main(
     int argc,
     wchar_t * const argv[] );
#else
int smdevinfo_main(
     int argc,
     char * const argv[] );
#endif

#if !defined( WINAPI ) && defined( HAVE_UNISTD_H )
#define SMDEV_TEST_CAPTURE_OUTPUT	1
#endif

#define SMDEV_TEST_SMDEVINFO_FIXTURE_FILENAME	"smdev_test_tools_smdevinfo_fixture.raw"
#define SMDEV_TEST_SMDEVINFO_OUTPUT_FILENAME	"smdev_test_tools_smdevinfo.log"

#if defined( SMDEV_TEST_FUNCTION_HOOKS )

static int smdev_test_close_fail_count   = 0;
static int smdev_test_setvbuf_fail_count = 0;

/* Custom close for testing error cases
 * Returns 0 if successful or -1 on error
 */
int close(
     int fd )
{
	static int (*smdev_test_real_close)(int) = NULL;

	if( smdev_test_close_fail_count > 0 )
	{
		smdev_test_close_fail_count--;

		return( -1 );
	}
	if( smdev_test_real_close == NULL )
	{
		smdev_test_real_close = dlsym(
		                         RTLD_NEXT,
		                         "close" );

		if( smdev_test_real_close == NULL )
		{
			return( -1 );
		}
	}
	return( smdev_test_real_close(
	         fd ) );
}

/* Custom setvbuf for testing error cases
 * Returns 0 if successful or -1 on error
 */
int setvbuf(
     FILE *stream,
     char *buffer,
     int mode,
     size_t size )
{
	static int (*smdev_test_real_setvbuf)(FILE *, char *, int, size_t) = NULL;

	if( smdev_test_setvbuf_fail_count > 0 )
	{
		smdev_test_setvbuf_fail_count--;

		return( -1 );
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

#endif /* defined( SMDEV_TEST_FUNCTION_HOOKS ) */

/* Runs the smdevinfo main function, where supported stdout and stderr are
 * redirected into the output string
 * Returns the exit status of the main function or -1 on error
 */
int smdev_test_tools_smdevinfo_run(
     int argument_count,
     system_character_t * const argument_values[],
     char *output,
     size_t output_size )
{
#if defined( SMDEV_TEST_CAPTURE_OUTPUT )
	FILE *output_stream = NULL;
	size_t read_count   = 0;
	int stderr_copy     = -1;
	int stdout_copy     = -1;
#endif
	int result          = 0;

	output[ 0 ] = 0;

#if defined( SMDEV_TEST_CAPTURE_OUTPUT )
	output_stream = file_stream_open(
	                 SMDEV_TEST_SMDEVINFO_OUTPUT_FILENAME,
	                 "w+" );

	if( output_stream == NULL )
	{
		return( -1 );
	}
	fflush(
	 stdout );
	fflush(
	 stderr );

	stdout_copy = dup(
	               1 );

	stderr_copy = dup(
	               2 );

	if( ( stdout_copy == -1 )
	 || ( stderr_copy == -1 )
	 || ( dup2(
	       fileno(
	        output_stream ),
	       1 ) == -1 )
	 || ( dup2(
	       fileno(
	        output_stream ),
	       2 ) == -1 ) )
	{
		if( stdout_copy != -1 )
		{
			dup2(
			 stdout_copy,
			 1 );
			close(
			 stdout_copy );
		}
		if( stderr_copy != -1 )
		{
			dup2(
			 stderr_copy,
			 2 );
			close(
			 stderr_copy );
		}
		file_stream_close(
		 output_stream );

		return( -1 );
	}
#else
	SMDEV_TEST_UNREFERENCED_PARAMETER( output_size )

#endif /* defined( SMDEV_TEST_CAPTURE_OUTPUT ) */

	/* Restart the parsing of the arguments
	 */
	optind = 1;

	result = smdevinfo_main(
	          argument_count,
	          argument_values );

#if defined( SMDEV_TEST_CAPTURE_OUTPUT )
	fflush(
	 stdout );
	fflush(
	 stderr );

	dup2(
	 stdout_copy,
	 1 );
	dup2(
	 stderr_copy,
	 2 );

	close(
	 stdout_copy );
	close(
	 stderr_copy );

	if( fseek(
	     output_stream,
	     0,
	     SEEK_SET ) == 0 )
	{
		read_count = fread(
		              output,
		              1,
		              output_size - 1,
		              output_stream );

		output[ read_count ] = 0;
	}
	file_stream_close(
	 output_stream );

	remove(
	 SMDEV_TEST_SMDEVINFO_OUTPUT_FILENAME );

#endif /* defined( SMDEV_TEST_CAPTURE_OUTPUT ) */

	return( result );
}

/* Tests the smdevinfo main function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_tools_smdevinfo_main(
     void )
{
	system_character_t *argument_values[ 4 ];

	uint8_t buffer[ 1024 ] = { 0 };
	char output[ 4096 ];

	FILE *file_stream      = NULL;
	int result             = 0;

	file_stream = file_stream_open(
	               SMDEV_TEST_SMDEVINFO_FIXTURE_FILENAME,
	               FILE_STREAM_BINARY_OPEN_WRITE );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "file_stream",
	 file_stream );

	result = (int) file_stream_write(
	                file_stream,
	                buffer,
	                1024 );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1024 );

	result = file_stream_close(
	          file_stream );

	file_stream = NULL;

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* Test the options that print information
	 */
	argument_values[ 0 ] = _SYSTEM_STRING( "smdevinfo" );
	argument_values[ 1 ] = _SYSTEM_STRING( "-h" );

	result = smdev_test_tools_smdevinfo_run(
	          2,
	          argument_values,
	          output,
	          4096 );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 EXIT_SUCCESS );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "smdevinfo_info_handle",
	 smdevinfo_info_handle );

#if defined( SMDEV_TEST_CAPTURE_OUTPUT )
	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "output",
	 strstr(
	  output,
	  "Usage: smdevinfo" ) );

#endif
	argument_values[ 0 ] = _SYSTEM_STRING( "smdevinfo" );
	argument_values[ 1 ] = _SYSTEM_STRING( "-V" );

	result = smdev_test_tools_smdevinfo_run(
	          2,
	          argument_values,
	          output,
	          4096 );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 EXIT_SUCCESS );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "smdevinfo_info_handle",
	 smdevinfo_info_handle );

#if defined( SMDEV_TEST_CAPTURE_OUTPUT )
	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "output",
	 strstr(
	  output,
	  "Copyright" ) );

#endif
	/* Test an invalid option and a missing source
	 */
	argument_values[ 0 ] = _SYSTEM_STRING( "smdevinfo" );
	argument_values[ 1 ] = _SYSTEM_STRING( "-Z" );

	result = smdev_test_tools_smdevinfo_run(
	          2,
	          argument_values,
	          output,
	          4096 );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 EXIT_FAILURE );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "smdevinfo_info_handle",
	 smdevinfo_info_handle );

#if defined( SMDEV_TEST_CAPTURE_OUTPUT )
	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "output",
	 strstr(
	  output,
	  "Invalid argument: -Z" ) );

#endif
	argument_values[ 0 ] = _SYSTEM_STRING( "smdevinfo" );

	result = smdev_test_tools_smdevinfo_run(
	          1,
	          argument_values,
	          output,
	          4096 );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 EXIT_FAILURE );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "smdevinfo_info_handle",
	 smdevinfo_info_handle );

#if defined( SMDEV_TEST_CAPTURE_OUTPUT )
	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "output",
	 strstr(
	  output,
	  "Missing source device." ) );

#endif
	/* Test a source that cannot be opened
	 */
	argument_values[ 0 ] = _SYSTEM_STRING( "smdevinfo" );
	argument_values[ 1 ] = _SYSTEM_STRING( "smdev_test_tools_smdevinfo_nonexistent" );

	result = smdev_test_tools_smdevinfo_run(
	          2,
	          argument_values,
	          output,
	          4096 );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 EXIT_FAILURE );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "smdevinfo_info_handle",
	 smdevinfo_info_handle );

#if defined( SMDEV_TEST_CAPTURE_OUTPUT )
	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "output",
	 strstr(
	  output,
	  "Unable to open source device." ) );

#endif
	/* Test showing information of a file
	 */
	argument_values[ 0 ] = _SYSTEM_STRING( "smdevinfo" );
	argument_values[ 1 ] = _SYSTEM_STRING( SMDEV_TEST_SMDEVINFO_FIXTURE_FILENAME );

	result = smdev_test_tools_smdevinfo_run(
	          2,
	          argument_values,
	          output,
	          4096 );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 EXIT_SUCCESS );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "smdevinfo_info_handle",
	 smdevinfo_info_handle );

#if defined( SMDEV_TEST_CAPTURE_OUTPUT )
	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "output",
	 strstr(
	  output,
	  "Storage media information:" ) );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "output",
	 strstr(
	  output,
	  "(1024 bytes)" ) );

#endif
	argument_values[ 0 ] = _SYSTEM_STRING( "smdevinfo" );
	argument_values[ 1 ] = _SYSTEM_STRING( "-v" );
	argument_values[ 2 ] = _SYSTEM_STRING( SMDEV_TEST_SMDEVINFO_FIXTURE_FILENAME );

	result = smdev_test_tools_smdevinfo_run(
	          3,
	          argument_values,
	          output,
	          4096 );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 EXIT_SUCCESS );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "smdevinfo_info_handle",
	 smdevinfo_info_handle );

#if defined( SMDEV_TEST_CAPTURE_OUTPUT )
	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "output",
	 strstr(
	  output,
	  "(1024 bytes)" ) );

#endif
	/* Test the abort that is set by the signal handler
	 */
	smdevinfo_abort = 1;

	argument_values[ 0 ] = _SYSTEM_STRING( "smdevinfo" );
	argument_values[ 1 ] = _SYSTEM_STRING( SMDEV_TEST_SMDEVINFO_FIXTURE_FILENAME );

	result = smdev_test_tools_smdevinfo_run(
	          2,
	          argument_values,
	          output,
	          4096 );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 EXIT_FAILURE );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "smdevinfo_info_handle",
	 smdevinfo_info_handle );

#if defined( SMDEV_TEST_CAPTURE_OUTPUT )
	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "output",
	 strstr(
	  output,
	  "smdevinfo: ABORTED" ) );

#endif
	smdevinfo_abort = 0;

	remove(
	 SMDEV_TEST_SMDEVINFO_FIXTURE_FILENAME );

	return( 1 );

on_error:
	smdevinfo_abort = 0;

	if( file_stream != NULL )
	{
		file_stream_close(
		 file_stream );
	}
	remove(
	 SMDEV_TEST_SMDEVINFO_FIXTURE_FILENAME );

	return( 0 );
}

#if defined( SMDEV_TEST_FUNCTION_HOOKS )

/* Tests the smdevinfo main function with failing system functions
 * Returns 1 if successful or 0 if not
 */
int smdev_test_tools_smdevinfo_system_errors(
     void )
{
	system_character_t *argument_values[ 4 ];

	uint8_t buffer[ 1024 ] = { 0 };
	char output[ 4096 ];

	FILE *file_stream      = NULL;
	int result             = 0;

#if defined( HAVE_SMDEV_TEST_MEMORY ) && defined( OPTIMIZATION_DISABLED ) && defined( SMDEV_TEST_CAPTURE_OUTPUT )
	int number_of_initialize_failures = 0;
	int number_of_print_failures      = 0;
	int test_number                   = 0;
#endif

	file_stream = file_stream_open(
	               SMDEV_TEST_SMDEVINFO_FIXTURE_FILENAME,
	               FILE_STREAM_BINARY_OPEN_WRITE );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "file_stream",
	 file_stream );

	result = (int) file_stream_write(
	                file_stream,
	                buffer,
	                1024 );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1024 );

	result = file_stream_close(
	          file_stream );

	file_stream = NULL;

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* Test the output initialization failing
	 */
	smdev_test_setvbuf_fail_count = 1;

	argument_values[ 0 ] = _SYSTEM_STRING( "smdevinfo" );
	argument_values[ 1 ] = _SYSTEM_STRING( SMDEV_TEST_SMDEVINFO_FIXTURE_FILENAME );

	result = smdev_test_tools_smdevinfo_run(
	          2,
	          argument_values,
	          output,
	          4096 );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 EXIT_FAILURE );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "smdevinfo_info_handle",
	 smdevinfo_info_handle );

#if defined( SMDEV_TEST_CAPTURE_OUTPUT )
	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "output",
	 strstr(
	  output,
	  "Unable to initialize output settings." ) );

#endif
	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "smdev_test_setvbuf_fail_count",
	 smdev_test_setvbuf_fail_count,
	 0 );

	/* Test attaching and detaching the signal handler failing, both are not fatal
	 */
	smdev_test_signal_attempts_before_fail = 0;

	argument_values[ 0 ] = _SYSTEM_STRING( "smdevinfo" );
	argument_values[ 1 ] = _SYSTEM_STRING( SMDEV_TEST_SMDEVINFO_FIXTURE_FILENAME );

	result = smdev_test_tools_smdevinfo_run(
	          2,
	          argument_values,
	          output,
	          4096 );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 EXIT_SUCCESS );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "smdevinfo_info_handle",
	 smdevinfo_info_handle );

#if defined( SMDEV_TEST_CAPTURE_OUTPUT )
	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "output",
	 strstr(
	  output,
	  "Unable to attach signal handler." ) );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "output",
	 strstr(
	  output,
	  "(1024 bytes)" ) );

#endif
	smdev_test_signal_attempts_before_fail = 1;

	argument_values[ 0 ] = _SYSTEM_STRING( "smdevinfo" );
	argument_values[ 1 ] = _SYSTEM_STRING( SMDEV_TEST_SMDEVINFO_FIXTURE_FILENAME );

	result = smdev_test_tools_smdevinfo_run(
	          2,
	          argument_values,
	          output,
	          4096 );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 EXIT_SUCCESS );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "smdevinfo_info_handle",
	 smdevinfo_info_handle );

#if defined( SMDEV_TEST_CAPTURE_OUTPUT )
	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "output",
	 strstr(
	  output,
	  "Unable to detach signal handler." ) );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "output",
	 strstr(
	  output,
	  "(1024 bytes)" ) );

#endif
	/* Test closing the source failing
	 */
	smdev_test_close_fail_count = 1;

	argument_values[ 0 ] = _SYSTEM_STRING( "smdevinfo" );
	argument_values[ 1 ] = _SYSTEM_STRING( SMDEV_TEST_SMDEVINFO_FIXTURE_FILENAME );

	result = smdev_test_tools_smdevinfo_run(
	          2,
	          argument_values,
	          output,
	          4096 );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 EXIT_FAILURE );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "smdevinfo_info_handle",
	 smdevinfo_info_handle );

#if defined( SMDEV_TEST_CAPTURE_OUTPUT )
	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "output",
	 strstr(
	  output,
	  "Unable to close info handle." ) );

#endif
	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "smdev_test_close_fail_count",
	 smdev_test_close_fail_count,
	 0 );

#if defined( HAVE_SMDEV_TEST_MEMORY ) && defined( OPTIMIZATION_DISABLED ) && defined( SMDEV_TEST_CAPTURE_OUTPUT )

	/* Test every malloc call failing in turn
	 */
	argument_values[ 0 ] = _SYSTEM_STRING( "smdevinfo" );
	argument_values[ 1 ] = _SYSTEM_STRING( SMDEV_TEST_SMDEVINFO_FIXTURE_FILENAME );

	for( test_number = 0;
	     test_number < 128;
	     test_number++ )
	{
		smdev_test_malloc_attempts_before_fail = test_number;

		result = smdev_test_tools_smdevinfo_run(
		          2,
		          argument_values,
		          output,
		          4096 );

		if( smdev_test_malloc_attempts_before_fail != -1 )
		{
			smdev_test_malloc_attempts_before_fail = -1;

			break;
		}
		SMDEV_TEST_ASSERT_IS_NULL(
		 "smdevinfo_info_handle",
		 smdevinfo_info_handle );

		if( strstr(
		     output,
		     "Unable to initialize info handle." ) != NULL )
		{
			SMDEV_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 EXIT_FAILURE );

			number_of_initialize_failures++;
		}
		if( strstr(
		     output,
		     "Unable to print device information." ) != NULL )
		{
			SMDEV_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 EXIT_FAILURE );

			number_of_print_failures++;
		}
	}
	/* The last call is made without malloc failing
	 */
	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 EXIT_SUCCESS );

	/* The number of malloc calls is 0 if memory functions cannot be replaced
	 */
	if( test_number > 0 )
	{
		SMDEV_TEST_ASSERT_GREATER_THAN_INT(
		 "number_of_initialize_failures",
		 number_of_initialize_failures,
		 0 );

		SMDEV_TEST_ASSERT_GREATER_THAN_INT(
		 "number_of_print_failures",
		 number_of_print_failures,
		 0 );
	}
#endif /* defined( HAVE_SMDEV_TEST_MEMORY ) && defined( OPTIMIZATION_DISABLED ) && defined( SMDEV_TEST_CAPTURE_OUTPUT ) */

	remove(
	 SMDEV_TEST_SMDEVINFO_FIXTURE_FILENAME );

	return( 1 );

on_error:
	smdev_test_close_fail_count            = 0;
	smdev_test_setvbuf_fail_count          = 0;
	smdev_test_signal_attempts_before_fail = -1;

#if defined( HAVE_SMDEV_TEST_MEMORY )
	smdev_test_malloc_attempts_before_fail = -1;
#endif
	if( file_stream != NULL )
	{
		file_stream_close(
		 file_stream );
	}
	remove(
	 SMDEV_TEST_SMDEVINFO_FIXTURE_FILENAME );

	return( 0 );
}

#endif /* defined( SMDEV_TEST_FUNCTION_HOOKS ) */

/* Tests the smdevinfo_signal_handler function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_tools_smdevinfo_signal_handler(
     void )
{
	char output[ 256 ];

	FILE *file_stream        = NULL;
	libcerror_error_t *error = NULL;
	size_t read_count        = 0;
	int result               = 0;

	/* The notifications are written to a file since the test suite expects no output on
	 * stderr, the file is opened before stdin is closed so that it does not get descriptor 0
	 */
	file_stream = file_stream_open(
	               SMDEV_TEST_SMDEVINFO_OUTPUT_FILENAME,
	               FILE_STREAM_OPEN_WRITE );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "file_stream",
	 file_stream );

	result = libcnotify_stream_set(
	          file_stream,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test without an info handle, which closes stdin
	 */
	smdevinfo_signal_handler(
	 0 );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "smdevinfo_abort",
	 smdevinfo_abort,
	 1 );

	/* Test with an info handle
	 */
	smdevinfo_abort = 0;

	result = info_handle_initialize(
	          &smdevinfo_info_handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

#if !defined( WINAPI )
	/* Closing stdin fails since it was already closed
	 */
	smdevinfo_signal_handler(
	 0 );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "smdevinfo_abort",
	 smdevinfo_abort,
	 1 );

#if defined( __GNUC__ ) && !defined( LIBSMDEV_DLL_IMPORT )
	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "abort",
	 ( (libsmdev_internal_handle_t *) smdevinfo_info_handle->input_handle )->abort,
	 1 );

#endif
#endif /* !defined( WINAPI ) */

	libcnotify_stream_set(
	 stderr,
	 NULL );

	result = file_stream_close(
	          file_stream );

	file_stream = NULL;

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

#if !defined( WINAPI )
	file_stream = file_stream_open(
	               SMDEV_TEST_SMDEVINFO_OUTPUT_FILENAME,
	               FILE_STREAM_OPEN_READ );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "file_stream",
	 file_stream );

	read_count = file_stream_read(
	              file_stream,
	              output,
	              255 );

	output[ read_count ] = 0;

	result = file_stream_close(
	          file_stream );

	file_stream = NULL;

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "output",
	 strstr(
	  output,
	  "unable to close stdin" ) );

#endif /* !defined( WINAPI ) */

	remove(
	 SMDEV_TEST_SMDEVINFO_OUTPUT_FILENAME );

	result = info_handle_free(
	          &smdevinfo_info_handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	smdevinfo_abort = 0;

	return( 1 );

on_error:
	smdevinfo_abort = 0;

	if( file_stream != NULL )
	{
		libcnotify_stream_set(
		 stderr,
		 NULL );

		file_stream_close(
		 file_stream );
	}
	remove(
	 SMDEV_TEST_SMDEVINFO_OUTPUT_FILENAME );

	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( smdevinfo_info_handle != NULL )
	{
		info_handle_free(
		 &smdevinfo_info_handle,
		 NULL );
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
	 "smdevinfo main",
	 smdev_test_tools_smdevinfo_main );

#if defined( SMDEV_TEST_FUNCTION_HOOKS )

	SMDEV_TEST_RUN(
	 "smdevinfo main system errors",
	 smdev_test_tools_smdevinfo_system_errors );

#endif /* defined( SMDEV_TEST_FUNCTION_HOOKS ) */

	/* This test closes stdin and therefore runs last
	 */
	SMDEV_TEST_RUN(
	 "smdevinfo_signal_handler",
	 smdev_test_tools_smdevinfo_signal_handler );

	return( EXIT_SUCCESS );

on_error:
	return( EXIT_FAILURE );
}
