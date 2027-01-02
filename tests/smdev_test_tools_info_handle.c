/*
 * Tools info_handle type test program
 *
 * Copyright (C) 2010-2027, Joachim Metz <joachim.metz@gmail.com>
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

#if defined( HAVE_STDARG_H ) || defined( WINAPI )
#include <stdarg.h>
#endif

#if defined( HAVE_STDLIB_H ) || defined( WINAPI )
#include <stdlib.h>
#endif

#if defined( HAVE_LOCALE_H ) || defined( WINAPI )
#include <locale.h>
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
#include "smdev_test_libsmdev.h"
#include "smdev_test_macros.h"
#include "smdev_test_memory.h"
#include "smdev_test_unused.h"

#include "../libsmdev/libsmdev_handle.h"
#include "../libsmdev/libsmdev_libcdata.h"
#include "../smdevtools/info_handle.h"

#define SMDEV_TEST_INFO_HANDLE_FIXTURE_FILENAME	"smdev_test_tools_info_handle_fixture.raw"
#define SMDEV_TEST_INFO_HANDLE_NOTIFY_FILENAME	"smdev_test_tools_info_handle_errors.tmp"

#if defined( HAVE_SMDEV_TEST_FUNCTION_HOOK )

static int smdev_test_localeconv_fail_count = 0;

/* Custom localeconv for testing locale error cases
 * Returns the locale conventions or NULL on error
 */
struct lconv *localeconv(
               void )
{
	static struct lconv *(*smdev_test_real_localeconv)(void) = NULL;

	if( smdev_test_localeconv_fail_count > 0 )
	{
		smdev_test_localeconv_fail_count--;

		return( NULL );
	}
	if( smdev_test_real_localeconv == NULL )
	{
		smdev_test_real_localeconv = dlsym(
		                              RTLD_NEXT,
		                              "localeconv" );

		if( smdev_test_real_localeconv == NULL )
		{
			return( NULL );
		}
	}
	return( smdev_test_real_localeconv() );
}

static int smdev_test_close_fail_count = 0;

/* Custom close for testing close error cases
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

#endif /* defined( HAVE_SMDEV_TEST_FUNCTION_HOOK ) */

/* Tests the info_handle_get_track_type function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_tools_info_handle_get_track_type(
     void )
{
	const char *track_type_string = NULL;
	uint8_t track_type            = 0;

	/* Test all known track types and an unknown track type
	 */
	for( track_type = 0;
	     track_type <= 0x10;
	     track_type++ )
	{
		track_type_string = info_handle_get_track_type(
		                     track_type );

		SMDEV_TEST_ASSERT_IS_NOT_NULL(
		 "track_type_string",
		 track_type_string );
	}
	track_type_string = info_handle_get_track_type(
	                     0xff );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "track_type_string",
	 track_type_string );

	return( 1 );

on_error:
	return( 0 );
}

/* Tests the info_handle_initialize function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_tools_info_handle_initialize(
     void )
{
	info_handle_t *info_handle      = NULL;
	libcerror_error_t *error        = NULL;
	int result                      = 0;

#if defined( HAVE_SMDEV_TEST_MEMORY )
	int number_of_malloc_fail_tests = 2;
	int number_of_memset_fail_tests = 1;
	int test_number                 = 0;
#endif

	/* Test regular cases
	 */
	result = info_handle_initialize(
	          &info_handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "info_handle",
	 info_handle );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = info_handle_free(
	          &info_handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "info_handle",
	 info_handle );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = info_handle_initialize(
	          NULL,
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

	info_handle = (info_handle_t *) 0x12345678UL;

	result = info_handle_initialize(
	          &info_handle,
	          &error );

	info_handle = NULL;

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

#if defined( HAVE_SMDEV_TEST_MEMORY )

	for( test_number = 0;
	     test_number < number_of_malloc_fail_tests;
	     test_number++ )
	{
		/* Test info_handle_initialize with malloc failing
		 */
		smdev_test_malloc_attempts_before_fail = test_number;

		result = info_handle_initialize(
		          &info_handle,
		          &error );

		if( smdev_test_malloc_attempts_before_fail != -1 )
		{
			smdev_test_malloc_attempts_before_fail = -1;

			if( info_handle != NULL )
			{
				info_handle_free(
				 &info_handle,
				 NULL );
			}
		}
		else
		{
			SMDEV_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 -1 );

			SMDEV_TEST_ASSERT_IS_NULL(
			 "info_handle",
			 info_handle );

			SMDEV_TEST_ASSERT_IS_NOT_NULL(
			 "error",
			 error );

			libcerror_error_free(
			 &error );
		}
	}
	for( test_number = 0;
	     test_number < number_of_memset_fail_tests;
	     test_number++ )
	{
		/* Test info_handle_initialize with memset failing
		 */
		smdev_test_memset_attempts_before_fail = test_number;

		result = info_handle_initialize(
		          &info_handle,
		          &error );

		if( smdev_test_memset_attempts_before_fail != -1 )
		{
			smdev_test_memset_attempts_before_fail = -1;

			if( info_handle != NULL )
			{
				info_handle_free(
				 &info_handle,
				 NULL );
			}
		}
		else
		{
			SMDEV_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 -1 );

			SMDEV_TEST_ASSERT_IS_NULL(
			 "info_handle",
			 info_handle );

			SMDEV_TEST_ASSERT_IS_NOT_NULL(
			 "error",
			 error );

			libcerror_error_free(
			 &error );
		}
	}
#endif /* defined( HAVE_SMDEV_TEST_MEMORY ) */

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( info_handle != NULL )
	{
		info_handle_free(
		 &info_handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the info_handle_free function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_tools_info_handle_free(
     void )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	/* Test error cases
	 */
	result = info_handle_free(
	          NULL,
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

/* Tests the info_handle_signal_abort function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_tools_info_handle_signal_abort(
     void )
{
	info_handle_t *info_handle = NULL;
	libcerror_error_t *error   = NULL;
	int result                 = 0;

	/* Test error cases
	 */
	result = info_handle_signal_abort(
	          NULL,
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

	/* Test regular cases
	 */
	result = info_handle_initialize(
	          &info_handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = info_handle_signal_abort(
	          info_handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = info_handle_free(
	          &info_handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( info_handle != NULL )
	{
		info_handle_free(
		 &info_handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the info_handle_open_input and info_handle_close functions
 * Returns 1 if successful or 0 if not
 */
int smdev_test_tools_info_handle_open_input(
     void )
{
	uint8_t fixture_data[ 512 ];

	FILE *fixture_stream                = NULL;
	info_handle_t *info_handle          = NULL;
	libcerror_error_t *error            = NULL;
	libsmdev_handle_t *saved_handle     = NULL;
	void *memset_result                 = NULL;
	size_t write_count                  = 0;
	int result                          = 0;

	/* Test error cases
	 */
	result = info_handle_open_input(
	          NULL,
	          NULL,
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

	result = info_handle_close(
	          NULL,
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

	result = info_handle_initialize(
	          &info_handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test missing input_handle error paths
	 */
	saved_handle              = info_handle->input_handle;
	info_handle->input_handle = NULL;

	result = info_handle_open_input(
	          info_handle,
	          _SYSTEM_STRING( SMDEV_TEST_INFO_HANDLE_FIXTURE_FILENAME ),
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

	result = info_handle_close(
	          info_handle,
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

	info_handle->input_handle = saved_handle;
	saved_handle              = NULL;

	/* Test opening a non-existent file and closing an unopened handle
	 */
	result = info_handle_open_input(
	          info_handle,
	          _SYSTEM_STRING( "smdev_test_tools_info_handle_nonexistent" ),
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

	result = info_handle_close(
	          info_handle,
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

	/* Create a temporary fixture file and test regular open/close
	 */
	memset_result = memory_set(
	                 fixture_data,
	                 0,
	                 sizeof( fixture_data ) );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "memset_result",
	 memset_result );

	fixture_stream = file_stream_open(
	                  _SYSTEM_STRING( SMDEV_TEST_INFO_HANDLE_FIXTURE_FILENAME ),
	                  FILE_STREAM_BINARY_OPEN_WRITE );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "fixture_stream",
	 fixture_stream );

	write_count = file_stream_write(
	               fixture_stream,
	               fixture_data,
	               sizeof( fixture_data ) );

	SMDEV_TEST_ASSERT_EQUAL_SIZE(
	 "write_count",
	 write_count,
	 sizeof( fixture_data ) );

	result = file_stream_close(
	          fixture_stream );

	fixture_stream = NULL;

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = info_handle_open_input(
	          info_handle,
	          _SYSTEM_STRING( SMDEV_TEST_INFO_HANDLE_FIXTURE_FILENAME ),
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = info_handle_close(
	          info_handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = info_handle_free(
	          &info_handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	remove(
	 SMDEV_TEST_INFO_HANDLE_FIXTURE_FILENAME );

	return( 1 );

on_error:
	if( saved_handle != NULL )
	{
		info_handle->input_handle = saved_handle;
	}
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( fixture_stream != NULL )
	{
		file_stream_close(
		 fixture_stream );
	}
	if( info_handle != NULL )
	{
		info_handle_free(
		 &info_handle,
		 NULL );
	}
	remove(
	 SMDEV_TEST_INFO_HANDLE_FIXTURE_FILENAME );

	return( 0 );
}

/* Tests the info_handle_sessions_fprint, info_handle_tracks_fprint
 * and info_handle_device_fprint functions
 * Returns 1 if successful or 0 if not
 */
int smdev_test_tools_info_handle_fprint(
     void )
{
	uint8_t fixture_data[ 1024 ];
#if defined( __GNUC__ ) && !defined( LIBSMDEV_DLL_IMPORT )
	uint8_t bus_types[ 5 ];
#endif

	FILE *fixture_stream                        = NULL;
	FILE *notify_stream                         = NULL;
	info_handle_t *info_handle                  = NULL;
	libcerror_error_t *error                    = NULL;
	libsmdev_handle_t *saved_handle             = NULL;
	void *memset_result                         = NULL;
	size_t write_count                          = 0;
	int result                                  = 0;

#if defined( __GNUC__ ) && !defined( LIBSMDEV_DLL_IMPORT )
	libsmdev_internal_handle_t *internal_handle = NULL;
	void *memcpy_result                         = NULL;
	int variant_index                           = 0;
#endif

	/* Test error cases with NULL info_handle
	 */
	result = info_handle_sessions_fprint(
	          NULL,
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

	result = info_handle_tracks_fprint(
	          NULL,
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

	result = info_handle_device_fprint(
	          NULL,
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

	/* Initialize handle and redirect notify_stream to a log file
	 */
	result = info_handle_initialize(
	          &info_handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	notify_stream = file_stream_open(
	                 _SYSTEM_STRING( "smdev_test_tools_info_handle.log" ),
	                 FILE_STREAM_OPEN_WRITE );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "notify_stream",
	 notify_stream );

	info_handle->notify_stream = notify_stream;

	/* Test missing input_handle error cases
	 */
	saved_handle              = info_handle->input_handle;
	info_handle->input_handle = NULL;

	result = info_handle_sessions_fprint(
	          info_handle,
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

	result = info_handle_tracks_fprint(
	          info_handle,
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

	result = info_handle_device_fprint(
	          info_handle,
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

	info_handle->input_handle = saved_handle;
	saved_handle              = NULL;

	/* Test info_handle_device_fprint on unopened handle (get_bus_type fails)
	 */
	result = info_handle_device_fprint(
	          info_handle,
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

	/* Create fixture file and open input
	 */
	memset_result = memory_set(
	                 fixture_data,
	                 0,
	                 sizeof( fixture_data ) );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "memset_result",
	 memset_result );

	fixture_stream = file_stream_open(
	                  _SYSTEM_STRING( SMDEV_TEST_INFO_HANDLE_FIXTURE_FILENAME ),
	                  FILE_STREAM_BINARY_OPEN_WRITE );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "fixture_stream",
	 fixture_stream );

	write_count = file_stream_write(
	               fixture_stream,
	               fixture_data,
	               sizeof( fixture_data ) );

	SMDEV_TEST_ASSERT_EQUAL_SIZE(
	 "write_count",
	 write_count,
	 sizeof( fixture_data ) );

	result = file_stream_close(
	          fixture_stream );

	fixture_stream = NULL;

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = info_handle_open_input(
	          info_handle,
	          _SYSTEM_STRING( SMDEV_TEST_INFO_HANDLE_FIXTURE_FILENAME ),
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test regular info_handle_device_fprint with default empty metadata
	 */
	result = info_handle_device_fprint(
	          info_handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

#if defined( __GNUC__ ) && !defined( LIBSMDEV_DLL_IMPORT )
	/* Populate internal handle fields to test all bus types, media types,
	 * vendor/model/serial strings, bytes_per_sector, sessions and tracks
	 */
	internal_handle = (libsmdev_internal_handle_t *) info_handle->input_handle;

	internal_handle->media_information_set = 1;
	internal_handle->bytes_per_sector      = 512;
	internal_handle->bytes_per_sector_set  = 1;

	memcpy_result = memory_copy(
	                 internal_handle->vendor,
	                 "TESTVEND",
	                 9 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "memcpy_result",
	 memcpy_result );

	memcpy_result = memory_copy(
	                 internal_handle->model,
	                 "TESTMODEL",
	                 10 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "memcpy_result",
	 memcpy_result );

	memcpy_result = memory_copy(
	                 internal_handle->serial_number,
	                 "SN123456",
	                 9 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "memcpy_result",
	 memcpy_result );

	result = libsmdev_handle_append_session(
	          internal_handle,
	          0,
	          100,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_append_session(
	          internal_handle,
	          100,
	          0,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_append_track(
	          internal_handle,
	          0,
	          50,
	          LIBSMDEV_TRACK_TYPE_MODE1_2048,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_append_track(
	          internal_handle,
	          50,
	          0,
	          LIBSMDEV_TRACK_TYPE_AUDIO,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	bus_types[ 0 ] = LIBSMDEV_BUS_TYPE_ATA;
	bus_types[ 1 ] = LIBSMDEV_BUS_TYPE_FIREWIRE;
	bus_types[ 2 ] = LIBSMDEV_BUS_TYPE_SCSI;
	bus_types[ 3 ] = LIBSMDEV_BUS_TYPE_USB;
	bus_types[ 4 ] = 0xff;

	for( variant_index = 0;
	     variant_index < 5;
	     variant_index++ )
	{
		internal_handle->bus_type = bus_types[ variant_index ];

		if( variant_index == 0 )
		{
			internal_handle->device_type = 0x05;
			internal_handle->removable   = 0;
		}
		else if( variant_index == 1 )
		{
			internal_handle->device_type = 0x00;
			internal_handle->removable   = 1;
		}
		else
		{
			internal_handle->device_type = 0x00;
			internal_handle->removable   = 0;
		}
		result = info_handle_device_fprint(
		          info_handle,
		          &error );

		SMDEV_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		SMDEV_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
#endif /* defined( __GNUC__ ) && !defined( LIBSMDEV_DLL_IMPORT ) */

	result = info_handle_close(
	          info_handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = file_stream_close(
	          notify_stream );

	notify_stream              = NULL;
	info_handle->notify_stream = stdout;

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = info_handle_free(
	          &info_handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	remove(
	 SMDEV_TEST_INFO_HANDLE_FIXTURE_FILENAME );

	return( 1 );

on_error:
	if( saved_handle != NULL )
	{
		info_handle->input_handle = saved_handle;
	}
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( fixture_stream != NULL )
	{
		file_stream_close(
		 fixture_stream );
	}
	if( notify_stream != NULL )
	{
		file_stream_close(
		 notify_stream );
	}
	if( info_handle != NULL )
	{
		info_handle_free(
		 &info_handle,
		 NULL );
	}
	remove(
	 SMDEV_TEST_INFO_HANDLE_FIXTURE_FILENAME );

	return( 0 );
}

#if defined( __GNUC__ ) && !defined( LIBSMDEV_DLL_IMPORT )

/* Tests the error cases of the info_handle print and free functions
 * Returns 1 if successful or 0 if not
 */
int smdev_test_tools_info_handle_fprint_errors(
     void )
{
	uint8_t buffer[ 512 ] = { 0 };

#if defined( HAVE_SMDEV_TEST_FUNCTION_HOOK )
	char output[ 4096 ];
#endif

	FILE *file_stream                           = NULL;
	info_handle_t *info_handle                  = NULL;
	libcdata_array_t *saved_array               = NULL;
	libcerror_error_t *error                    = NULL;
	libsmdev_internal_handle_t *internal_handle = NULL;
	int result                                  = 0;

#if defined( HAVE_SMDEV_TEST_FUNCTION_HOOK )
	char *search_result                         = NULL;
	size_t read_count                           = 0;
#endif

	/* Initialize test
	 */
	file_stream = file_stream_open(
	               SMDEV_TEST_INFO_HANDLE_FIXTURE_FILENAME,
	               FILE_STREAM_BINARY_OPEN_WRITE );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "file_stream",
	 file_stream );

	result = (int) file_stream_write(
	                file_stream,
	                buffer,
	                512 );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 512 );

	result = file_stream_close(
	          file_stream );

	file_stream = NULL;

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = info_handle_initialize(
	          &info_handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	file_stream = file_stream_open(
	               SMDEV_TEST_INFO_HANDLE_NOTIFY_FILENAME,
	               FILE_STREAM_OPEN_WRITE );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "file_stream",
	 file_stream );

	info_handle->notify_stream = file_stream;

	result = info_handle_open_input(
	          info_handle,
	          _SYSTEM_STRING( SMDEV_TEST_INFO_HANDLE_FIXTURE_FILENAME ),
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	internal_handle = (libsmdev_internal_handle_t *) info_handle->input_handle;

	internal_handle->media_information_set = 1;

	/* Test printing the sessions where an entry cannot be retrieved
	 */
	result = libcdata_array_resize(
	          internal_handle->sessions_array,
	          1,
	          NULL,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = info_handle_sessions_fprint(
	          info_handle,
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

	result = info_handle_device_fprint(
	          info_handle,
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

	result = libcdata_array_resize(
	          internal_handle->sessions_array,
	          0,
	          NULL,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test printing the sessions where the number of entries cannot be retrieved
	 */
	saved_array                     = internal_handle->sessions_array;
	internal_handle->sessions_array = NULL;

	result = info_handle_sessions_fprint(
	          info_handle,
	          &error );

	internal_handle->sessions_array = saved_array;

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Test printing the tracks where an entry cannot be retrieved
	 */
	result = libcdata_array_resize(
	          internal_handle->tracks_array,
	          1,
	          NULL,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = info_handle_tracks_fprint(
	          info_handle,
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

	result = info_handle_device_fprint(
	          info_handle,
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

	result = libcdata_array_resize(
	          internal_handle->tracks_array,
	          0,
	          NULL,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test printing the tracks where the number of entries cannot be retrieved
	 */
	saved_array                   = internal_handle->tracks_array;
	internal_handle->tracks_array = NULL;

	result = info_handle_tracks_fprint(
	          info_handle,
	          &error );

	internal_handle->tracks_array = saved_array;

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Test printing the device information where a value does not fit, which requires
	 * a value without an end of string character
	 */
	memory_set(
	 internal_handle->vendor,
	 'A',
	 64 );

	result = info_handle_device_fprint(
	          info_handle,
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

	memory_set(
	 internal_handle->vendor,
	 0,
	 64 );

	memory_set(
	 internal_handle->model,
	 'A',
	 64 );

	result = info_handle_device_fprint(
	          info_handle,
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

	memory_set(
	 internal_handle->model,
	 0,
	 64 );

	memory_set(
	 internal_handle->serial_number,
	 'A',
	 64 );

	result = info_handle_device_fprint(
	          info_handle,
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

	memory_set(
	 internal_handle->serial_number,
	 0,
	 64 );

#if defined( HAVE_SMDEV_TEST_FUNCTION_HOOK )

	/* Test that the media size is printed in bytes if no byte size string can be created
	 */
	internal_handle->media_size     = 5000000;
	internal_handle->media_size_set = 1;

	smdev_test_localeconv_fail_count = 1;

	result = info_handle_device_fprint(
	          info_handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "smdev_test_localeconv_fail_count",
	 smdev_test_localeconv_fail_count,
	 0 );

	/* Test free where the input handle cannot be freed
	 */
	smdev_test_close_fail_count = 1;

	result = info_handle_free(
	          &info_handle,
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

	SMDEV_TEST_ASSERT_IS_NULL(
	 "info_handle",
	 info_handle );

#endif /* defined( HAVE_SMDEV_TEST_FUNCTION_HOOK ) */

	/* Clean up
	 */
	if( info_handle != NULL )
	{
		result = info_handle_free(
		          &info_handle,
		          &error );

		SMDEV_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		SMDEV_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	result = file_stream_close(
	          file_stream );

	file_stream = NULL;

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

#if defined( HAVE_SMDEV_TEST_FUNCTION_HOOK )

	file_stream = file_stream_open(
	               SMDEV_TEST_INFO_HANDLE_NOTIFY_FILENAME,
	               FILE_STREAM_OPEN_READ );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "file_stream",
	 file_stream );

	read_count = file_stream_read(
	              file_stream,
	              output,
	              4095 );

	output[ read_count ] = 0;

	result = file_stream_close(
	          file_stream );

	file_stream = NULL;

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	search_result = narrow_string_search_string(
	                 output,
	                 ": 5000000 bytes\n",
	                 read_count );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "search_result",
	 search_result );

#endif /* defined( HAVE_SMDEV_TEST_FUNCTION_HOOK ) */

	remove(
	 SMDEV_TEST_INFO_HANDLE_FIXTURE_FILENAME );

	remove(
	 SMDEV_TEST_INFO_HANDLE_NOTIFY_FILENAME );

	return( 1 );

on_error:
#if defined( HAVE_SMDEV_TEST_FUNCTION_HOOK )
	smdev_test_close_fail_count      = 0;
	smdev_test_localeconv_fail_count = 0;

#endif
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( info_handle != NULL )
	{
		info_handle_free(
		 &info_handle,
		 NULL );
	}
	if( file_stream != NULL )
	{
		file_stream_close(
		 file_stream );
	}
	remove(
	 SMDEV_TEST_INFO_HANDLE_FIXTURE_FILENAME );

	remove(
	 SMDEV_TEST_INFO_HANDLE_NOTIFY_FILENAME );

	return( 0 );
}

#endif /* defined( __GNUC__ ) && !defined( LIBSMDEV_DLL_IMPORT ) */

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
	 "info_handle_get_track_type",
	 smdev_test_tools_info_handle_get_track_type );

	SMDEV_TEST_RUN(
	 "info_handle_initialize",
	 smdev_test_tools_info_handle_initialize );

	SMDEV_TEST_RUN(
	 "info_handle_free",
	 smdev_test_tools_info_handle_free );

	SMDEV_TEST_RUN(
	 "info_handle_signal_abort",
	 smdev_test_tools_info_handle_signal_abort );

	SMDEV_TEST_RUN(
	 "info_handle_open_input",
	 smdev_test_tools_info_handle_open_input );

	SMDEV_TEST_RUN(
	 "info_handle_fprint",
	 smdev_test_tools_info_handle_fprint );

#if defined( __GNUC__ ) && !defined( LIBSMDEV_DLL_IMPORT )

	SMDEV_TEST_RUN(
	 "info_handle_fprint errors",
	 smdev_test_tools_info_handle_fprint_errors );

#endif /* defined( __GNUC__ ) && !defined( LIBSMDEV_DLL_IMPORT ) */

	return( EXIT_SUCCESS );

on_error:
	return( EXIT_FAILURE );
}
