/*
 * Tools byte_size_string functions test program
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
#include "smdev_test_macros.h"
#include "smdev_test_unused.h"

#include "../smdevtools/byte_size_string.h"

/* Tests the byte_size_string_create function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_tools_byte_size_string_create(
     void )
{
	system_character_t byte_size_string[ 32 ];

	libcerror_error_t *error = NULL;
	uint64_t size            = 0;
	int factor               = 0;
	int result               = 0;

	/* Test regular cases with MiB units (factors 0..6 and remainder cases)
	 */
	result = byte_size_string_create(
	          byte_size_string,
	          32,
	          0,
	          BYTE_SIZE_STRING_UNIT_MEBIBYTE,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = byte_size_string_create(
	          byte_size_string,
	          32,
	          512,
	          BYTE_SIZE_STRING_UNIT_MEBIBYTE,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test remainder > 9 clamping (1024 + 1023 = 2047 -> remainder = 10 -> 9)
	 */
	result = byte_size_string_create(
	          byte_size_string,
	          32,
	          2047,
	          BYTE_SIZE_STRING_UNIT_MEBIBYTE,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	size = 1024;

	for( factor = 1;
	     factor <= 6;
	     factor++ )
	{
		result = byte_size_string_create(
		          byte_size_string,
		          32,
		          size,
		          BYTE_SIZE_STRING_UNIT_MEBIBYTE,
		          &error );

		SMDEV_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		SMDEV_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = byte_size_string_create(
		          byte_size_string,
		          32,
		          size * 10,
		          BYTE_SIZE_STRING_UNIT_MEBIBYTE,
		          &error );

		SMDEV_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		SMDEV_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		if( factor < 6 )
		{
			size *= 1024;
		}
	}
	/* Test regular cases with MB units (factors 0..6)
	 */
	size = 1000;

	for( factor = 1;
	     factor <= 6;
	     factor++ )
	{
		result = byte_size_string_create(
		          byte_size_string,
		          32,
		          size,
		          BYTE_SIZE_STRING_UNIT_MEGABYTE,
		          &error );

		SMDEV_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		SMDEV_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		if( factor < 6 )
		{
			size *= 1000;
		}
	}
	/* Test error cases
	 */
	result = byte_size_string_create(
	          NULL,
	          32,
	          1024,
	          BYTE_SIZE_STRING_UNIT_MEBIBYTE,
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

	result = byte_size_string_create(
	          byte_size_string,
	          8,
	          1024,
	          BYTE_SIZE_STRING_UNIT_MEBIBYTE,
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

	/* Test factor > 8 unsupported error case (10^9 with units = 10 -> factor = 9)
	 */
	result = byte_size_string_create(
	          byte_size_string,
	          32,
	          1000000000ULL,
	          10,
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

	/* Test factor 7 and 8 with units = 10
	 */
	result = byte_size_string_create(
	          byte_size_string,
	          32,
	          10000000ULL,
	          10,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = byte_size_string_create(
	          byte_size_string,
	          32,
	          100000000ULL,
	          10,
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
	return( 0 );
}

/* Tests the byte_size_string_convert function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_tools_byte_size_string_convert(
     void )
{
	libcerror_error_t *error = NULL;
	uint64_t size            = 0;
	int result               = 0;

	/* Test regular cases
	 */
	result = byte_size_string_convert(
	          _SYSTEM_STRING( "512" ),
	          3,
	          &size,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_EQUAL_UINT64(
	 "size",
	 size,
	 (uint64_t) 512 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = byte_size_string_convert(
	          _SYSTEM_STRING( "100 B" ),
	          5,
	          &size,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_EQUAL_UINT64(
	 "size",
	 size,
	 (uint64_t) 100 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = byte_size_string_convert(
	          _SYSTEM_STRING( "1.505 MiB" ),
	          9,
	          &size,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = byte_size_string_convert(
	          _SYSTEM_STRING( "2 MB" ),
	          4,
	          &size,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_EQUAL_UINT64(
	 "size",
	 size,
	 (uint64_t) 2000000 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = byte_size_string_convert(
	          _SYSTEM_STRING( "3 GiB" ),
	          5,
	          &size,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = byte_size_string_convert(
	          _SYSTEM_STRING( "1 TB" ),
	          4,
	          &size,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = byte_size_string_convert(
	          _SYSTEM_STRING( "1 PB" ),
	          4,
	          &size,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = byte_size_string_convert(
	          _SYSTEM_STRING( "1 EB" ),
	          4,
	          &size,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = byte_size_string_convert(
	          _SYSTEM_STRING( "1 ZB" ),
	          4,
	          &size,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = byte_size_string_convert(
	          _SYSTEM_STRING( "1 YB" ),
	          4,
	          &size,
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
	result = byte_size_string_convert(
	          NULL,
	          3,
	          &size,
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

	result = byte_size_string_convert(
	          _SYSTEM_STRING( "512" ),
	          3,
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

	result = byte_size_string_convert(
	          _SYSTEM_STRING( "100 XB" ),
	          6,
	          &size,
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

	result = byte_size_string_convert(
	          _SYSTEM_STRING( "100 KB" ),
	          6,
	          &size,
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

static int smdev_test_snprintf_fail_count = 0;

/* Custom snprintf for testing formatted string error cases
 * Returns the number of characters that would be printed or -1 on error
 */
int snprintf(
     char *string,
     size_t size,
     const char *format,
     ... )
{
	va_list argument_list;

	int result = 0;

	if( smdev_test_snprintf_fail_count > 0 )
	{
		smdev_test_snprintf_fail_count--;

		return( -1 );
	}
	va_start(
	 argument_list,
	 format );

	result = vsnprintf(
	          string,
	          size,
	          format,
	          argument_list );

	va_end(
	 argument_list );

	return( result );
}

/* Tests the byte_size_string functions with failing system functions
 * Returns 1 if successful or 0 if not
 */
int smdev_test_tools_byte_size_string_system_errors(
     void )
{
	system_character_t string[ 16 ];

	libcerror_error_t *error = NULL;
	uint64_t size            = 0;
	int result               = 0;

	/* Test create where the decimal point cannot be retrieved, for a size with a remainder
	 */
	smdev_test_localeconv_fail_count = 1;

	result = byte_size_string_create(
	          string,
	          16,
	          5000000,
	          BYTE_SIZE_STRING_UNIT_MEBIBYTE,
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

	/* Test convert where the decimal point cannot be retrieved
	 */
	smdev_test_localeconv_fail_count = 1;

	result = byte_size_string_convert(
	          _SYSTEM_STRING( "1 MiB" ),
	          5,
	          &size,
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

	SMDEV_TEST_ASSERT_EQUAL_UINT64(
	 "size",
	 size,
	 (uint64_t) 0 );

#if !defined( HAVE_WIDE_SYSTEM_CHARACTER )

	/* Test create where snprintf fails
	 */
	smdev_test_snprintf_fail_count = 1;

	result = byte_size_string_create(
	          string,
	          16,
	          1024000,
	          BYTE_SIZE_STRING_UNIT_MEBIBYTE,
	          &error );

	if( smdev_test_snprintf_fail_count != 0 )
	{
		smdev_test_snprintf_fail_count = 0;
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
#endif /* !defined( HAVE_WIDE_SYSTEM_CHARACTER ) */

	return( 1 );

on_error:
	smdev_test_localeconv_fail_count = 0;
	smdev_test_snprintf_fail_count   = 0;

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
	 "byte_size_string_create",
	 smdev_test_tools_byte_size_string_create );

	SMDEV_TEST_RUN(
	 "byte_size_string_convert",
	 smdev_test_tools_byte_size_string_convert );

#if defined( HAVE_SMDEV_TEST_FUNCTION_HOOK )

	SMDEV_TEST_RUN(
	 "byte_size_string system errors",
	 smdev_test_tools_byte_size_string_system_errors );

#endif /* defined( HAVE_SMDEV_TEST_FUNCTION_HOOK ) */

	return( EXIT_SUCCESS );

on_error:
	return( EXIT_FAILURE );
}
