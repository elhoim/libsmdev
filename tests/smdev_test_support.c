/*
 * Library support functions test program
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
#include <types.h>

#if defined( HAVE_ERRNO_H ) || defined( WINAPI )
#include <errno.h>
#endif

#if defined( HAVE_STDLIB_H ) || defined( WINAPI )
#include <stdlib.h>
#endif

#if defined( HAVE_GNU_DL_DLSYM ) && defined( __GNUC__ ) && !defined( __clang__ ) && !defined( __CYGWIN__ ) && !defined( LIBSMDEV_DLL_IMPORT ) && !defined( __SANITIZE_ADDRESS__ )
#if !defined( __USE_GNU )
#define __USE_GNU
#define SMDEV_TEST_DEFINITION_GNU
#endif

#include <dlfcn.h>

#if defined( SMDEV_TEST_DEFINITION_GNU )
#undef __USE_GNU
#undef SMDEV_TEST_DEFINITION_GNU
#endif

#include <sys/stat.h>

/* Before version 2.33 the GNU C library does not provide stat as a dynamic symbol
 */
#if !defined( __GLIBC__ ) || ( __GLIBC__ > 2 ) || ( ( __GLIBC__ == 2 ) && ( __GLIBC_MINOR__ >= 33 ) )
#define HAVE_SMDEV_TEST_FUNCTION_HOOK	1
#endif

/* stat has another name if off_t or time_t is 64-bit on a 32-bit platform
 */
#if defined( __USE_TIME_BITS64 ) && ( __WORDSIZE == 32 )
#define SMDEV_TEST_STAT_SYMBOL_NAME	"__stat64_time64"
#elif defined( __USE_FILE_OFFSET64 )
#define SMDEV_TEST_STAT_SYMBOL_NAME	"stat64"
#else
#define SMDEV_TEST_STAT_SYMBOL_NAME	"stat"
#endif
#endif

#include "smdev_test_libcerror.h"
#include "smdev_test_libsmdev.h"
#include "smdev_test_macros.h"
#include "smdev_test_memory.h"
#include "smdev_test_unused.h"

#define SMDEV_TEST_SUPPORT_FIXTURE_FILENAME	"smdev_test_support_fixture.raw"

/* Tests the libsmdev_get_version function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_get_version(
     void )
{
	const char *version_string = NULL;
	int result                 = 0;

	version_string = libsmdev_get_version();

	result = narrow_string_compare(
	          version_string,
	          LIBSMDEV_VERSION_STRING,
	          9 );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	return( 1 );

on_error:
	return( 0 );
}

/* Tests the libsmdev_get_access_flags_read function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_get_access_flags_read(
     void )
{
	int access_flags = 0;

	access_flags = libsmdev_get_access_flags_read();

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "access_flags",
	 access_flags,
	 LIBSMDEV_ACCESS_FLAG_READ );

	return( 1 );

on_error:
	return( 0 );
}

/* Tests the libsmdev_get_access_flags_read_write function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_get_access_flags_read_write(
     void )
{
	int access_flags = 0;

	access_flags = libsmdev_get_access_flags_read_write();

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "access_flags",
	 access_flags,
	 ( LIBSMDEV_ACCESS_FLAG_READ | LIBSMDEV_ACCESS_FLAG_WRITE ) );

	return( 1 );

on_error:
	return( 0 );
}

/* Tests the libsmdev_get_access_flags_write function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_get_access_flags_write(
     void )
{
	int access_flags = 0;

	access_flags = libsmdev_get_access_flags_write();

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "access_flags",
	 access_flags,
	 LIBSMDEV_ACCESS_FLAG_WRITE );

	return( 1 );

on_error:
	return( 0 );
}

/* Tests the libsmdev_get_codepage function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_get_codepage(
     void )
{
	libcerror_error_t *error = NULL;
	int codepage             = 0;
	int result               = 0;

	result = libsmdev_get_codepage(
	          &codepage,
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
	result = libsmdev_get_codepage(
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

/* Tests the libsmdev_set_codepage function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_set_codepage(
     void )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	result = libsmdev_set_codepage(
	          0,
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
	result = libsmdev_set_codepage(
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

/* Tests the libsmdev_check_device function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_check_device(
     void )
{
	FILE *fixture_stream     = NULL;
	libcerror_error_t *error = NULL;
	int result               = 0;

	/* Initialize test
	 */
	fixture_stream = file_stream_open(
	                  SMDEV_TEST_SUPPORT_FIXTURE_FILENAME,
	                  FILE_STREAM_BINARY_OPEN_WRITE );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "fixture_stream",
	 fixture_stream );

	result = file_stream_close(
	          fixture_stream );

	fixture_stream = NULL;

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* Test regular cases
	 */
	result = libsmdev_check_device(
	          SMDEV_TEST_SUPPORT_FIXTURE_FILENAME,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

#if !defined( WINAPI ) && !defined( __MINGW32__ )
	result = libsmdev_check_device(
	          "/dev/null",
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );
#endif
	/* Test error cases
	 */
	result = libsmdev_check_device(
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

	result = libsmdev_check_device(
	          "smdev_test_nonexistent_device_file",
	          &error );

	SMDEV_TEST_ASSERT_NOT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

#if !defined( WINAPI ) && !defined( __MINGW32__ )
	result = libsmdev_check_device(
	          "/dev/null/invalid",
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
#endif

#if defined( HAVE_SMDEV_TEST_MEMORY ) && defined( OPTIMIZATION_DISABLED ) && !defined( WINAPI )

	/* Test libsmdev_check_device with memset failing
	 */
	smdev_test_memset_attempts_before_fail = 0;

	result = libsmdev_check_device(
	          SMDEV_TEST_SUPPORT_FIXTURE_FILENAME,
	          &error );

	if( smdev_test_memset_attempts_before_fail != -1 )
	{
		smdev_test_memset_attempts_before_fail = -1;
	}
	else
	{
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
#endif /* defined( HAVE_SMDEV_TEST_MEMORY ) && defined( OPTIMIZATION_DISABLED ) && !defined( WINAPI ) */

	remove(
	 SMDEV_TEST_SUPPORT_FIXTURE_FILENAME );

	return( 1 );

on_error:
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
	remove(
	 SMDEV_TEST_SUPPORT_FIXTURE_FILENAME );

	return( 0 );
}

#if defined( HAVE_WIDE_CHARACTER_TYPE )

/* Tests the libsmdev_check_device_wide function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_check_device_wide(
     void )
{
#if !defined( WINAPI ) && ( SIZEOF_WCHAR_T == 4 )
	wchar_t invalid_filename[ 2 ];
#endif

	FILE *fixture_stream     = NULL;
	libcerror_error_t *error = NULL;
	int result               = 0;

	/* Initialize test
	 */
	fixture_stream = file_stream_open(
	                  SMDEV_TEST_SUPPORT_FIXTURE_FILENAME,
	                  FILE_STREAM_BINARY_OPEN_WRITE );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "fixture_stream",
	 fixture_stream );

	result = file_stream_close(
	          fixture_stream );

	fixture_stream = NULL;

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* Test regular cases
	 */
	result = libsmdev_check_device_wide(
	          L"smdev_test_support_fixture.raw",
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test with non-zero codepage
	 */
	result = libsmdev_set_codepage(
	          LIBSMDEV_CODEPAGE_WINDOWS_1252,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_check_device_wide(
	          L"smdev_test_support_fixture.raw",
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_set_codepage(
	          0,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

#if !defined( WINAPI ) && !defined( __MINGW32__ )
	result = libsmdev_check_device_wide(
	          L"/dev/null",
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );
#endif
	/* Test error cases
	 */
	result = libsmdev_check_device_wide(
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

	result = libsmdev_check_device_wide(
	          L"smdev_test_nonexistent_device_file",
	          &error );

	SMDEV_TEST_ASSERT_NOT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

#if !defined( WINAPI ) && !defined( __MINGW32__ )
	result = libsmdev_check_device_wide(
	          L"/dev/null/invalid",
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
#endif

#if !defined( WINAPI ) && ( SIZEOF_WCHAR_T == 4 )
	invalid_filename[ 0 ] = (wchar_t) 0xd800;
	invalid_filename[ 1 ] = 0;

	result = libsmdev_check_device_wide(
	          invalid_filename,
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
#endif

#if defined( HAVE_SMDEV_TEST_MEMORY ) && !defined( WINAPI )

	/* Test libsmdev_check_device_wide with malloc failing
	 */
	smdev_test_malloc_attempts_before_fail = 0;

	result = libsmdev_check_device_wide(
	          L"smdev_test_support_fixture.raw",
	          &error );

	if( smdev_test_malloc_attempts_before_fail != -1 )
	{
		smdev_test_malloc_attempts_before_fail = -1;
	}
	else
	{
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
#if defined( OPTIMIZATION_DISABLED )

	/* Test libsmdev_check_device_wide with memset failing
	 */
	smdev_test_memset_attempts_before_fail = 0;

	result = libsmdev_check_device_wide(
	          L"smdev_test_support_fixture.raw",
	          &error );

	if( smdev_test_memset_attempts_before_fail != -1 )
	{
		smdev_test_memset_attempts_before_fail = -1;
	}
	else
	{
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
#endif /* defined( OPTIMIZATION_DISABLED ) */
#endif /* defined( HAVE_SMDEV_TEST_MEMORY ) && !defined( WINAPI ) */

	remove(
	 SMDEV_TEST_SUPPORT_FIXTURE_FILENAME );

	return( 1 );

on_error:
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
	libsmdev_set_codepage(
	 0,
	 NULL );

	remove(
	 SMDEV_TEST_SUPPORT_FIXTURE_FILENAME );

	return( 0 );
}

#endif /* defined( HAVE_WIDE_CHARACTER_TYPE ) */

#if defined( HAVE_SMDEV_TEST_FUNCTION_HOOK )

static int smdev_test_stat_errno = 0;

/* Custom stat for testing check device error cases
 * Returns 0 if successful or -1 on error
 */
int stat(
     const char *path,
     struct stat *statistics )
{
	static int (*smdev_test_real_stat)(const char *, struct stat *) = NULL;

	if( smdev_test_stat_errno != 0 )
	{
		errno                 = smdev_test_stat_errno;
		smdev_test_stat_errno = 0;

		return( -1 );
	}
	if( smdev_test_real_stat == NULL )
	{
		smdev_test_real_stat = dlsym(
		                        RTLD_NEXT,
		                        SMDEV_TEST_STAT_SYMBOL_NAME );

		if( smdev_test_real_stat == NULL )
		{
			return( -1 );
		}
	}
	return( smdev_test_real_stat(
	         path,
	         statistics ) );
}

/* Tests the libsmdev_check_device function where access is denied
 * Returns 1 if successful or 0 if not
 */
int smdev_test_check_device_access_denied(
     void )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	/* Test check device where stat fails with access denied
	 */
	smdev_test_stat_errno = EACCES;

	result = libsmdev_check_device(
	          "smdev_test_support_device",
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "smdev_test_stat_errno",
	 smdev_test_stat_errno,
	 0 );

	SMDEV_TEST_ASSERT_NOT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	result = libcerror_error_matches(
	          error,
	          LIBCERROR_ERROR_DOMAIN_IO,
	          LIBCERROR_IO_ERROR_ACCESS_DENIED );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	libcerror_error_free(
	 &error );

	return( 1 );

on_error:
	smdev_test_stat_errno = 0;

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
	 "libsmdev_get_version",
	 smdev_test_get_version );

	SMDEV_TEST_RUN(
	 "libsmdev_get_access_flags_read",
	 smdev_test_get_access_flags_read );

	SMDEV_TEST_RUN(
	 "libsmdev_get_access_flags_read_write",
	 smdev_test_get_access_flags_read_write );

	SMDEV_TEST_RUN(
	 "libsmdev_get_access_flags_write",
	 smdev_test_get_access_flags_write );

	SMDEV_TEST_RUN(
	 "libsmdev_get_codepage",
	 smdev_test_get_codepage );

	SMDEV_TEST_RUN(
	 "libsmdev_set_codepage",
	 smdev_test_set_codepage );

	SMDEV_TEST_RUN(
	 "libsmdev_check_device",
	 smdev_test_check_device );

#if defined( HAVE_WIDE_CHARACTER_TYPE )

	SMDEV_TEST_RUN(
	 "libsmdev_check_device_wide",
	 smdev_test_check_device_wide );

#endif /* defined( HAVE_WIDE_CHARACTER_TYPE ) */

#if defined( HAVE_SMDEV_TEST_FUNCTION_HOOK )

	SMDEV_TEST_RUN(
	 "libsmdev_check_device access denied",
	 smdev_test_check_device_access_denied );

#endif /* defined( HAVE_SMDEV_TEST_FUNCTION_HOOK ) */

	return( EXIT_SUCCESS );

on_error:
	return( EXIT_FAILURE );
}

