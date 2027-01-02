/*
 * Library debug functions test program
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
#include <types.h>

#if defined( HAVE_STDLIB_H ) || defined( WINAPI )
#include <stdlib.h>
#endif

#include "smdev_test_libsmdev.h"
#include "smdev_test_macros.h"
#include "smdev_test_unused.h"

#include "../libsmdev/libsmdev_debug.h"

#if defined( __GNUC__ ) && !defined( LIBSMDEV_DLL_IMPORT )

#if defined( HAVE_DEBUG_OUTPUT )

/* Tests the libsmdev_debug_print_device_type function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_debug_print_device_type(
     void )
{
	const char *string  = NULL;
	uint8_t device_type = 0;

	/* Test regular cases
	 */
	for( device_type = 0;
	     device_type <= 0x20;
	     device_type++ )
	{
		string = libsmdev_debug_print_device_type(
		          device_type );

		SMDEV_TEST_ASSERT_IS_NOT_NULL(
		 "string",
		 string );
	}
	return( 1 );

on_error:
	return( 0 );
}

#endif /* defined( HAVE_DEBUG_OUTPUT ) */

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

#if defined( __GNUC__ ) && !defined( LIBSMDEV_DLL_IMPORT )

#if defined( HAVE_DEBUG_OUTPUT )

	SMDEV_TEST_RUN(
	 "libsmdev_debug_print_device_type",
	 smdev_test_debug_print_device_type );

#endif /* defined( HAVE_DEBUG_OUTPUT ) */

#endif /* defined( __GNUC__ ) && !defined( LIBSMDEV_DLL_IMPORT ) */

	return( EXIT_SUCCESS );

#if defined( __GNUC__ ) && !defined( LIBSMDEV_DLL_IMPORT )
#if defined( HAVE_DEBUG_OUTPUT )

on_error:
	return( EXIT_FAILURE );

#endif /* defined( HAVE_DEBUG_OUTPUT ) */
#endif /* defined( __GNUC__ ) && !defined( LIBSMDEV_DLL_IMPORT ) */
}
