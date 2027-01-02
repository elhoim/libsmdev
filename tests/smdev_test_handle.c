/*
 * Library handle type test program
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
#include <wide_string.h>

#if defined( HAVE_ERRNO_H ) || defined( WINAPI )
#include <errno.h>
#endif

#if defined( HAVE_STDARG_H ) || defined( WINAPI )
#include <stdarg.h>
#endif

#if defined( HAVE_STDLIB_H ) || defined( WINAPI )
#include <stdlib.h>
#endif

#if defined( HAVE_SYS_IOCTL_H )
#include <sys/ioctl.h>
#endif

#if defined( HAVE_UNISTD_H )
#include <unistd.h>
#endif

#if defined( HAVE_LINUX_CDROM_H )
#include <linux/cdrom.h>
#endif

#if defined( HAVE_LINUX_FS_H )
#if !defined( HAVE_U64 )
typedef size_t u64;
#endif
#include <linux/fs.h>
#endif

#if defined( HAVE_LINUX_HDREG_H )
#include <linux/hdreg.h>
#endif

#if defined( HAVE_SCSI_SCSI_H )
#include <scsi/scsi.h>
#endif

#if defined( HAVE_SCSI_SCSI_IOCTL_H )
#include <scsi/scsi_ioctl.h>
#endif

#if defined( HAVE_SCSI_SG_H )
#include <scsi/sg.h>
#endif

#if defined( HAVE_GNU_DL_DLSYM ) && defined( HAVE_STDARG_H ) && defined( __GNUC__ ) && !defined( __clang__ ) && !defined( __CYGWIN__ ) && !defined( LIBSMDEV_DLL_IMPORT ) && !defined( __SANITIZE_ADDRESS__ )
#define __USE_GNU
#include <dlfcn.h>
#undef __USE_GNU

#include <fcntl.h>

#define HAVE_SMDEV_TEST_FUNCTION_HOOK	1

/* The functions with an off_t argument have another name if off_t is 64-bit on a 32-bit platform
 */
#if defined( __USE_FILE_OFFSET64 )
#define SMDEV_TEST_LSEEK_SYMBOL_NAME		"lseek64"
#define SMDEV_TEST_POSIX_FADVISE_SYMBOL_NAME	"posix_fadvise64"
#else
#define SMDEV_TEST_LSEEK_SYMBOL_NAME		"lseek"
#define SMDEV_TEST_POSIX_FADVISE_SYMBOL_NAME	"posix_fadvise"
#endif

#endif

#include "smdev_test_functions.h"
#include "smdev_test_libcerror.h"
#include "smdev_test_libcfile.h"
#include "smdev_test_libsmdev.h"
#include "smdev_test_macros.h"
#include "smdev_test_memory.h"
#include "smdev_test_unused.h"

#if defined( __GNUC__ ) && !defined( LIBSMDEV_DLL_IMPORT )
#include "../libsmdev/libsmdev_handle.h"
#include "../libsmdev/libsmdev_scsi.h"
#endif

#if defined( HAVE_WIDE_SYSTEM_CHARACTER ) && SIZEOF_WCHAR_T != 2 && SIZEOF_WCHAR_T != 4
#error Unsupported size of wchar_t
#endif

/* Define to make smdev_test_handle generate verbose output
#define SMDEV_TEST_HANDLE_VERBOSE
 */

/* The fixture file created by the main program for the file-based tests
 * consists of SMDEV_TEST_HANDLE_FIXTURE_FILE_SIZE bytes, where the byte at
 * offset n is defined as (n & 0xff)
 */
#define SMDEV_TEST_HANDLE_FIXTURE_FILENAME	"smdev_test_handle.tmp"
#define SMDEV_TEST_HANDLE_FIXTURE_FILE_SIZE	4096
#define SMDEV_TEST_HANDLE_REMOVED_FILENAME	"smdev_test_handle_removed.tmp"

#if defined( HAVE_SMDEV_TEST_FUNCTION_HOOK )

static int (*smdev_test_real_ioctl)(int, unsigned long, ...)  = NULL;
static ssize_t (*smdev_test_real_read)(int, void *, size_t)   = NULL;
static int smdev_test_ioctl_mock_mode                         = 0;
static int smdev_test_read_fail_count                         = 0;
static int smdev_test_read_fail_errno                         = 0;
static int smdev_test_read_return_zero                        = 0;

static int (*smdev_test_real_close)(int)                      = NULL;
static int smdev_test_close_fail_count                        = 0;

static off_t (*smdev_test_real_lseek)(int, off_t, int)        = NULL;
static int smdev_test_lseek_attempts_before_fail              = -1;
static off_t smdev_test_lseek_offset_drift                    = 0;

static int smdev_test_posix_fadvise_fail_count                = 0;

/* Values used by the ioctl mock
 */
static uint32_t smdev_test_ioctl_block_size                   = 512;

#if defined( HAVE_SMDEV_TEST_MEMORY )

/* Set to make the first memory function call after the next lseek fail
 */
static int smdev_test_lseek_arm_malloc                        = 0;
static int smdev_test_lseek_arm_memset                        = 0;

#endif /* defined( HAVE_SMDEV_TEST_MEMORY ) */

/* Custom ioctl for testing handle device probing
 * Mock modes:
 * 0: disabled
 * 1: BLKSSZGET=512 + ATA SCSI/HDIO fixed drive with vendor/model/serial
 * 2: BLKSSZGET=512 + USB removable drive
 * 3: BLKSSZGET=512 + Optical disc drive (device_type == 0x05)
 * 4: BLKSSZGET=512 + ATA drive on which SCSI inquiry and HDIO identity fail
 * 5: BLKSSZGET=512 + SCSI drive with a serial number that exceeds 64 characters
 * 6: BLKSSZGET=512 + Optical disc drive with an unsupported TOC entry format
 * BLKSSZGET returns smdev_test_ioctl_block_size instead of 512
 * Returns 0 if successful or -1 on error
 */
int ioctl(
     int fd,
     unsigned long request,
     ... )
{
	va_list argument_list;

	void *data                     = NULL;
	int result                     = 0;

#if defined( HAVE_SCSI_SG_H )
	struct sg_io_hdr *sg_io_header = NULL;
	uint8_t *cdb                   = NULL;
	uint8_t *dxferp                = NULL;
#endif
#if defined( HDIO_GET_IDENTITY )
	struct hd_driveid *drive_id    = NULL;
#endif

	va_start(
	 argument_list,
	 request );

	data = va_arg(
	        argument_list,
	        void * );

	va_end(
	 argument_list );

	if( smdev_test_ioctl_mock_mode != 0 )
	{
#if defined( BLKSSZGET )
		if( (uint32_t) request == (uint32_t) BLKSSZGET )
		{
			if( data != NULL )
			{
				*( (uint32_t *) data ) = smdev_test_ioctl_block_size;
			}
			return( 0 );
		}
#endif
#if defined( SCSI_IOCTL_PROBE_HOST )
		if( (uint32_t) request == (uint32_t) SCSI_IOCTL_PROBE_HOST )
		{
			if( data != NULL )
			{
				if( ( smdev_test_ioctl_mock_mode == 1 )
				 || ( smdev_test_ioctl_mock_mode == 4 ) )
				{
					if( memory_copy(
					     data,
					     "ahci",
					     5 ) == NULL )
					{
						return( -1 );
					}
				}
				else if( smdev_test_ioctl_mock_mode == 2 )
				{
					if( memory_copy(
					     data,
					     "usb-storage",
					     12 ) == NULL )
					{
						return( -1 );
					}
				}
				else
				{
					if( memory_copy(
					     data,
					     "scsi_host",
					     10 ) == NULL )
					{
						return( -1 );
					}
				}
			}
			return( 0 );
		}
#endif /* defined( SCSI_IOCTL_PROBE_HOST ) */

#if defined( HAVE_SCSI_SG_H )
		if( (uint32_t) request == (uint32_t) SG_IO )
		{
			sg_io_header = (struct sg_io_hdr *) data;
			cdb          = sg_io_header->cmdp;
			dxferp       = (uint8_t *) sg_io_header->dxferp;

			if( ( cdb[ 0 ] == LIBSMDEV_SCSI_OPERATION_CODE_INQUIRY )
			 && ( smdev_test_ioctl_mock_mode != 4 ) )
			{
				sg_io_header->info = SG_INFO_OK;

				if( memory_set(
				     dxferp,
				     0,
				     sg_io_header->dxfer_len ) == NULL )
				{
					return( -1 );
				}
				if( ( cdb[ 1 ] & 0x01 ) == 0 )
				{
					/* Standard inquiry
					 */
					dxferp[ 0 ] = ( ( smdev_test_ioctl_mock_mode == 3 )
					             || ( smdev_test_ioctl_mock_mode == 6 ) ) ? 0x05 : 0x00;
					dxferp[ 1 ] = ( smdev_test_ioctl_mock_mode == 2 ) ? 0x80 : 0x00;
					dxferp[ 4 ] = 31;

					if( memory_copy(
					     &( dxferp[ 8 ] ),
					     "TESTVND ",
					     8 ) == NULL )
					{
						return( -1 );
					}
					if( memory_copy(
					     &( dxferp[ 16 ] ),
					     "TESTMODEL       ",
					     16 ) == NULL )
					{
						return( -1 );
					}
				}
				else
				{
					/* VPD 0x80 serial number
					 */
					dxferp[ 3 ] = 8;

					if( memory_copy(
					     &( dxferp[ 4 ] ),
					     "SN123456",
					     8 ) == NULL )
					{
						return( -1 );
					}
					if( smdev_test_ioctl_mock_mode == 5 )
					{
						dxferp[ 3 ] = 200;

						if( memory_set(
						     &( dxferp[ 4 ] ),
						     'S',
						     200 ) == NULL )
						{
							return( -1 );
						}
					}
				}
				return( 0 );
			}
			return( -1 );
		}
#endif /* defined( HAVE_SCSI_SG_H ) */

#if defined( HDIO_GET_IDENTITY )
		if( (uint32_t) request == (uint32_t) HDIO_GET_IDENTITY )
		{
			if( smdev_test_ioctl_mock_mode == 1 )
			{
				drive_id = (struct hd_driveid *) data;

				if( memory_set(
				     drive_id,
				     0,
				     sizeof( struct hd_driveid ) ) == NULL )
				{
					return( -1 );
				}
				if( memory_copy(
				     drive_id->serial_no,
				     "ATASERIAL12345      ",
				     20 ) == NULL )
				{
					return( -1 );
				}
				if( memory_copy(
				     drive_id->model,
				     "ATAMODEL                                ",
				     40 ) == NULL )
				{
					return( -1 );
				}
				return( 0 );
			}
			return( -1 );
		}
#endif /* defined( HDIO_GET_IDENTITY ) */

#if defined( HAVE_LINUX_CDROM_H )
		if( smdev_test_ioctl_mock_mode == 6 )
		{
			if( (uint32_t) request == (uint32_t) CDROMREADTOCHDR )
			{
				( (struct cdrom_tochdr *) data )->cdth_trk0 = 1;
				( (struct cdrom_tochdr *) data )->cdth_trk1 = 1;

				return( 0 );
			}
			if( (uint32_t) request == (uint32_t) CDROMREADTOCENTRY )
			{
				( (struct cdrom_tocentry *) data )->cdte_format = 0x55;

				return( 0 );
			}
		}
		if( ( (uint32_t) request == (uint32_t) CDROMREADTOCHDR )
		 || ( (uint32_t) request == (uint32_t) CDROMREADTOCENTRY ) )
		{
			return( -1 );
		}
#endif
	}
	if( smdev_test_real_ioctl == NULL )
	{
		smdev_test_real_ioctl = dlsym(
		                         RTLD_NEXT,
		                         "ioctl" );

		if( smdev_test_real_ioctl == NULL )
		{
			return( -1 );
		}
	}
	result = smdev_test_real_ioctl(
	          fd,
	          request,
	          data );

	return( result );
}

/* Custom read for testing handle read error retries
 * Returns the number of bytes read or -1 on error
 */
ssize_t read(
         int fd,
         void *buffer,
         size_t count )
{
	ssize_t read_count = 0;

	if( smdev_test_read_fail_count > 0 )
	{
		smdev_test_read_fail_count--;

		errno = smdev_test_read_fail_errno;

		return( -1 );
	}
	if( smdev_test_read_return_zero != 0 )
	{
		smdev_test_read_return_zero = 0;

		return( 0 );
	}
	if( smdev_test_real_read == NULL )
	{
		smdev_test_real_read = dlsym(
		                        RTLD_NEXT,
		                        "read" );

		if( smdev_test_real_read == NULL )
		{
			errno = ENOSYS;

			return( -1 );
		}
	}
	read_count = smdev_test_real_read(
	              fd,
	              buffer,
	              count );

	return( read_count );
}

/* Custom close for testing handle close errors
 * Returns 0 if successful or -1 on error
 */
int close(
     int fd )
{
	if( smdev_test_close_fail_count > 0 )
	{
		smdev_test_close_fail_count--;

		errno = EIO;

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

/* Custom lseek for testing handle seek errors
 * Returns the offset if successful or -1 on error
 */
off_t lseek(
       int fd,
       off_t offset,
       int whence )
{
	off_t result = 0;

	if( smdev_test_lseek_attempts_before_fail == 0 )
	{
		smdev_test_lseek_attempts_before_fail = -1;

		errno = EIO;

		return( -1 );
	}
	else if( smdev_test_lseek_attempts_before_fail > 0 )
	{
		smdev_test_lseek_attempts_before_fail--;
	}
	if( smdev_test_real_lseek == NULL )
	{
		smdev_test_real_lseek = dlsym(
		                         RTLD_NEXT,
		                         SMDEV_TEST_LSEEK_SYMBOL_NAME );

		if( smdev_test_real_lseek == NULL )
		{
			return( -1 );
		}
	}
	result = smdev_test_real_lseek(
	          fd,
	          offset,
	          whence );

	if( smdev_test_lseek_offset_drift != 0 )
	{
		result += smdev_test_lseek_offset_drift;

		smdev_test_lseek_offset_drift = 0;
	}
#if defined( HAVE_SMDEV_TEST_MEMORY )
	if( smdev_test_lseek_arm_malloc != 0 )
	{
		smdev_test_lseek_arm_malloc            = 0;
		smdev_test_malloc_attempts_before_fail = 0;
	}
	if( smdev_test_lseek_arm_memset != 0 )
	{
		smdev_test_lseek_arm_memset            = 0;
		smdev_test_memset_attempts_before_fail = 0;
	}
#endif /* defined( HAVE_SMDEV_TEST_MEMORY ) */

	return( result );
}

/* Custom posix_fadvise for testing handle open errors
 * Returns 0 if successful or an error number on error
 */
int posix_fadvise(
     int fd,
     off_t offset,
     off_t length,
     int advice )
{
	static int (*smdev_test_real_posix_fadvise)(int, off_t, off_t, int) = NULL;

	if( smdev_test_posix_fadvise_fail_count > 0 )
	{
		smdev_test_posix_fadvise_fail_count--;

		return( EIO );
	}
	if( smdev_test_real_posix_fadvise == NULL )
	{
		smdev_test_real_posix_fadvise = dlsym(
		                                 RTLD_NEXT,
		                                 SMDEV_TEST_POSIX_FADVISE_SYMBOL_NAME );

		if( smdev_test_real_posix_fadvise == NULL )
		{
			return( ENOSYS );
		}
	}
	return( smdev_test_real_posix_fadvise(
	         fd,
	         offset,
	         length,
	         advice ) );
}

#endif /* defined( HAVE_SMDEV_TEST_FUNCTION_HOOK ) */

/* Creates and opens a source handle
 * Returns 1 if successful or -1 on error
 */
int smdev_test_handle_open_source(
     libsmdev_handle_t **handle,
     const system_character_t *source,
     libcerror_error_t **error )
{
	static char *function = "smdev_test_handle_open_source";
	int result            = 0;

	if( handle == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid handle.",
		 function );

		return( -1 );
	}
	if( source == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid source.",
		 function );

		return( -1 );
	}
	if( libsmdev_handle_initialize(
	     handle,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to initialize handle.",
		 function );

		goto on_error;
	}
#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
	result = libsmdev_handle_open_wide(
	          *handle,
	          source,
	          LIBSMDEV_OPEN_READ,
	          error );
#else
	result = libsmdev_handle_open(
	          *handle,
	          source,
	          LIBSMDEV_OPEN_READ,
	          error );
#endif
	if( result != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_OPEN_FAILED,
		 "%s: unable to open handle.",
		 function );

		goto on_error;
	}
	return( 1 );

on_error:
	if( *handle != NULL )
	{
		libsmdev_handle_free(
		 handle,
		 NULL );
	}
	return( -1 );
}

/* Closes and frees a source handle
 * Returns 1 if successful or -1 on error
 */
int smdev_test_handle_close_source(
     libsmdev_handle_t **handle,
     libcerror_error_t **error )
{
	static char *function = "smdev_test_handle_close_source";
	int result            = 0;

	if( handle == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid handle.",
		 function );

		return( -1 );
	}
	if( libsmdev_handle_close(
	     *handle,
	     error ) != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_CLOSE_FAILED,
		 "%s: unable to close handle.",
		 function );

		result = -1;
	}
	if( libsmdev_handle_free(
	     handle,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
		 "%s: unable to free handle.",
		 function );

		result = -1;
	}
	return( result );
}

/* Tests the libsmdev_handle_initialize function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_initialize(
     void )
{
	libcerror_error_t *error        = NULL;
	libsmdev_handle_t *handle       = NULL;
	int result                      = 0;

#if defined( HAVE_SMDEV_TEST_MEMORY )
	int number_of_malloc_fail_tests = 1;
	int number_of_memset_fail_tests = 1;
	int test_number                 = 0;
#endif

	/* Test regular cases
	 */
	result = libsmdev_handle_initialize(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "handle",
	 handle );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_free(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "handle",
	 handle );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libsmdev_handle_initialize(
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

	handle = (libsmdev_handle_t *) 0x12345678UL;

	result = libsmdev_handle_initialize(
	          &handle,
	          &error );

	handle = NULL;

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
		/* Test libsmdev_handle_initialize with malloc failing
		 */
		smdev_test_malloc_attempts_before_fail = test_number;

		result = libsmdev_handle_initialize(
		          &handle,
		          &error );

		if( smdev_test_malloc_attempts_before_fail != -1 )
		{
			smdev_test_malloc_attempts_before_fail = -1;

			if( handle != NULL )
			{
				libsmdev_handle_free(
				 &handle,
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
			 "handle",
			 handle );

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
		/* Test libsmdev_handle_initialize with memset failing
		 */
		smdev_test_memset_attempts_before_fail = test_number;

		result = libsmdev_handle_initialize(
		          &handle,
		          &error );

		if( smdev_test_memset_attempts_before_fail != -1 )
		{
			smdev_test_memset_attempts_before_fail = -1;

			if( handle != NULL )
			{
				libsmdev_handle_free(
				 &handle,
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
			 "handle",
			 handle );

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
	if( handle != NULL )
	{
		libsmdev_handle_free(
		 &handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the libsmdev_handle_free function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_free(
     void )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	/* Test error cases
	 */
	result = libsmdev_handle_free(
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

/* Tests the libsmdev_handle_open function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_open(
     const system_character_t *source )
{
	char narrow_source[ 256 ];

	libcerror_error_t *error  = NULL;
	libsmdev_handle_t *handle = NULL;
	int result                = 0;

	/* Initialize test
	 */
	result = smdev_test_get_narrow_source(
	          source,
	          narrow_source,
	          256,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_initialize(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "handle",
	 handle );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test open
	 */
	result = libsmdev_handle_open(
	          handle,
	          narrow_source,
	          LIBSMDEV_OPEN_READ,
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
	result = libsmdev_handle_open(
	          handle,
	          narrow_source,
	          LIBSMDEV_OPEN_READ,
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

	/* Clean up
	 */
	result = libsmdev_handle_free(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "handle",
	 handle );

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
	if( handle != NULL )
	{
		libsmdev_handle_free(
		 &handle,
		 NULL );
	}
	return( 0 );
}

#if defined( HAVE_WIDE_CHARACTER_TYPE )

/* Tests the libsmdev_handle_open_wide function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_open_wide(
     const system_character_t *source )
{
	wchar_t wide_source[ 256 ];

	libcerror_error_t *error  = NULL;
	libsmdev_handle_t *handle = NULL;
	int result                = 0;

	/* Initialize test
	 */
	result = smdev_test_get_wide_source(
	          source,
	          wide_source,
	          256,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_initialize(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "handle",
	 handle );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test open
	 */
	result = libsmdev_handle_open_wide(
	          handle,
	          wide_source,
	          LIBSMDEV_OPEN_READ,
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
	result = libsmdev_handle_open_wide(
	          handle,
	          wide_source,
	          LIBSMDEV_OPEN_READ,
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

	/* Clean up
	 */
	result = libsmdev_handle_free(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "handle",
	 handle );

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
	if( handle != NULL )
	{
		libsmdev_handle_free(
		 &handle,
		 NULL );
	}
	return( 0 );
}

#endif /* defined( HAVE_WIDE_CHARACTER_TYPE ) */

/* Tests the libsmdev_handle_close function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_close(
     void )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	/* Test error cases
	 */
	result = libsmdev_handle_close(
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

/* Tests the libsmdev_handle_open and libsmdev_handle_close functions
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_open_close(
     const system_character_t *source )
{
	libcerror_error_t *error  = NULL;
	libsmdev_handle_t *handle = NULL;
	int result                = 0;

	/* Initialize test
	 */
	result = libsmdev_handle_initialize(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "handle",
	 handle );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test open and close
	 */
#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
	result = libsmdev_handle_open_wide(
	          handle,
	          source,
	          LIBSMDEV_OPEN_READ,
	          &error );
#else
	result = libsmdev_handle_open(
	          handle,
	          source,
	          LIBSMDEV_OPEN_READ,
	          &error );
#endif

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_close(
	          handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test open and close a second time to validate clean up on close
	 */
#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
	result = libsmdev_handle_open_wide(
	          handle,
	          source,
	          LIBSMDEV_OPEN_READ,
	          &error );
#else
	result = libsmdev_handle_open(
	          handle,
	          source,
	          LIBSMDEV_OPEN_READ,
	          &error );
#endif

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_close(
	          handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Clean up
	 */
	result = libsmdev_handle_free(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "handle",
	 handle );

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
	if( handle != NULL )
	{
		libsmdev_handle_free(
		 &handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the libsmdev_handle_read_buffer function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_read_buffer(
     libsmdev_handle_t *handle )
{
	uint8_t buffer[ 16 ];
	uint8_t large_buffer[ SMDEV_TEST_HANDLE_FIXTURE_FILE_SIZE ];

	libcerror_error_t *error = NULL;
	off64_t seek_result      = 0;
	ssize_t read_count       = 0;
	size_t read_index        = 0;

	/* Test regular cases
	 */
	seek_result = libsmdev_handle_seek_offset(
	               handle,
	               0,
	               SEEK_SET,
	               &error );

	SMDEV_TEST_ASSERT_EQUAL_INT64(
	 "seek_result",
	 seek_result,
	 (int64_t) 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	read_count = libsmdev_handle_read_buffer(
	              handle,
	              buffer,
	              sizeof( buffer ),
	              &error );

	SMDEV_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) 16 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	for( read_index = 0;
	     read_index < sizeof( buffer );
	     read_index++ )
	{
		SMDEV_TEST_ASSERT_EQUAL_UINT8(
		 "buffer",
		 buffer[ read_index ],
		 (uint8_t) read_index );
	}

	seek_result = libsmdev_handle_seek_offset(
	               handle,
	               0,
	               SEEK_SET,
	               &error );

	SMDEV_TEST_ASSERT_EQUAL_INT64(
	 "seek_result",
	 seek_result,
	 (int64_t) 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Reading beyond the end of the media is limited to the media size
	 */
	read_count = libsmdev_handle_read_buffer(
	              handle,
	              large_buffer,
	              ( SMDEV_TEST_HANDLE_FIXTURE_FILE_SIZE * 2 ),
	              &error );

	SMDEV_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) SMDEV_TEST_HANDLE_FIXTURE_FILE_SIZE );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	read_count = libsmdev_handle_read_buffer(
	              NULL,
	              buffer,
	              sizeof( buffer ),
	              &error );

	SMDEV_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	read_count = libsmdev_handle_read_buffer(
	              handle,
	              NULL,
	              sizeof( buffer ),
	              &error );

	SMDEV_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	read_count = libsmdev_handle_read_buffer(
	              handle,
	              buffer,
	              (size_t) SSIZE_MAX + 1,
	              &error );

	SMDEV_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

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

/* Tests the libsmdev_handle_read_buffer_at_offset function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_read_buffer_at_offset(
     libsmdev_handle_t *handle )
{
	uint8_t buffer[ 16 ];

	libcerror_error_t *error = NULL;
	off64_t read_offset      = 0;
	ssize_t read_count       = 0;
	size_t read_index        = 0;

	/* Test regular cases
	 */
	read_offset = 0;

	read_count = libsmdev_handle_read_buffer_at_offset(
	              handle,
	              buffer,
	              sizeof( buffer ),
	              read_offset,
	              &error );

	SMDEV_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) 16 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	for( read_index = 0;
	     read_index < sizeof( buffer );
	     read_index++ )
	{
		SMDEV_TEST_ASSERT_EQUAL_UINT8(
		 "buffer",
		 buffer[ read_index ],
		 (uint8_t) read_index );
	}

	read_offset = ( SMDEV_TEST_HANDLE_FIXTURE_FILE_SIZE - 16 );

	read_count = libsmdev_handle_read_buffer_at_offset(
	              handle,
	              buffer,
	              sizeof( buffer ),
	              read_offset,
	              &error );

	SMDEV_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) 16 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	for( read_index = 0;
	     read_index < sizeof( buffer );
	     read_index++ )
	{
		SMDEV_TEST_ASSERT_EQUAL_UINT8(
		 "buffer",
		 buffer[ read_index ],
		 (uint8_t) ( read_offset + read_index ) );
	}

	/* Test error cases
	 */
	read_count = libsmdev_handle_read_buffer_at_offset(
	              NULL,
	              buffer,
	              sizeof( buffer ),
	              0,
	              &error );

	SMDEV_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Reading at an offset that is at or beyond the media size fails
	 */
	read_count = libsmdev_handle_read_buffer_at_offset(
	              handle,
	              buffer,
	              sizeof( buffer ),
	              SMDEV_TEST_HANDLE_FIXTURE_FILE_SIZE,
	              &error );

	SMDEV_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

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

/* Tests the libsmdev_handle_write_buffer function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_write_buffer(
     libsmdev_handle_t *handle )
{
	uint8_t data_buffer[ 16 ];

	libcerror_error_t *error = NULL;
	off64_t seek_result      = 0;
	size_t write_index       = 0;
	ssize_t write_count      = 0;
	ssize_t read_count       = 0;

	/* Test regular cases
	 */
	for( write_index = 0;
	     write_index < sizeof( data_buffer );
	     write_index++ )
	{
		data_buffer[ write_index ] = 0xaa;
	}

	seek_result = libsmdev_handle_seek_offset(
	               handle,
	               ( SMDEV_TEST_HANDLE_FIXTURE_FILE_SIZE / 2 ),
	               SEEK_SET,
	               &error );

	SMDEV_TEST_ASSERT_EQUAL_INT64(
	 "seek_result",
	 seek_result,
	 (int64_t) ( SMDEV_TEST_HANDLE_FIXTURE_FILE_SIZE / 2 ) );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	write_count = libsmdev_handle_write_buffer(
	               handle,
	               data_buffer,
	               sizeof( data_buffer ),
	               &error );

	SMDEV_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) 16 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	seek_result = libsmdev_handle_seek_offset(
	               handle,
	               ( SMDEV_TEST_HANDLE_FIXTURE_FILE_SIZE / 2 ),
	               SEEK_SET,
	               &error );

	SMDEV_TEST_ASSERT_EQUAL_INT64(
	 "seek_result",
	 seek_result,
	 (int64_t) ( SMDEV_TEST_HANDLE_FIXTURE_FILE_SIZE / 2 ) );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	read_count = libsmdev_handle_read_buffer(
	              handle,
	              data_buffer,
	              sizeof( data_buffer ),
	              &error );

	SMDEV_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) 16 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	for( write_index = 0;
	     write_index < sizeof( data_buffer );
	     write_index++ )
	{
		SMDEV_TEST_ASSERT_EQUAL_UINT8(
		 "data_buffer",
		 data_buffer[ write_index ],
		 0xaa );
	}

	/* Test error cases
	 */
	write_count = libsmdev_handle_write_buffer(
	               NULL,
	               data_buffer,
	               sizeof( data_buffer ),
	               &error );

	SMDEV_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) -1 );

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

/* Tests the libsmdev_handle_write_buffer_at_offset function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_write_buffer_at_offset(
     libsmdev_handle_t *handle )
{
	uint8_t data_buffer[ 16 ];

	libcerror_error_t *error = NULL;
	off64_t read_offset      = 0;
	ssize_t read_count       = 0;
	ssize_t write_count      = 0;
	size_t write_index       = 0;

	/* Test regular cases
	 */
	for( write_index = 0;
	     write_index < sizeof( data_buffer );
	     write_index++ )
	{
		data_buffer[ write_index ] = 0xbb;
	}

	read_offset = ( SMDEV_TEST_HANDLE_FIXTURE_FILE_SIZE / 4 );

	write_count = libsmdev_handle_write_buffer_at_offset(
	               handle,
	               data_buffer,
	               sizeof( data_buffer ),
	               read_offset,
	               &error );

	SMDEV_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) 16 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	read_count = libsmdev_handle_read_buffer_at_offset(
	              handle,
	              data_buffer,
	              sizeof( data_buffer ),
	              read_offset,
	              &error );

	SMDEV_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) 16 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	for( write_index = 0;
	     write_index < sizeof( data_buffer );
	     write_index++ )
	{
		SMDEV_TEST_ASSERT_EQUAL_UINT8(
		 "data_buffer",
		 data_buffer[ write_index ],
		 0xbb );
	}

	/* Test error cases
	 */
	write_count = libsmdev_handle_write_buffer_at_offset(
	               NULL,
	               data_buffer,
	               sizeof( data_buffer ),
	               0,
	               &error );

	SMDEV_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) -1 );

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

/* Tests the libsmdev_handle_seek_offset function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_seek_offset(
     libsmdev_handle_t *handle )
{
	libcerror_error_t *error = NULL;
	off64_t seek_result      = 0;

	/* Test regular cases
	 */
	seek_result = libsmdev_handle_seek_offset(
	               handle,
	               0,
	               SEEK_SET,
	               &error );

	SMDEV_TEST_ASSERT_EQUAL_INT64(
	 "seek_result",
	 seek_result,
	 (int64_t) 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	seek_result = libsmdev_handle_seek_offset(
	               handle,
	               16,
	               SEEK_SET,
	               &error );

	SMDEV_TEST_ASSERT_EQUAL_INT64(
	 "seek_result",
	 seek_result,
	 (int64_t) 16 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	seek_result = libsmdev_handle_seek_offset(
	               handle,
	               16,
	               SEEK_CUR,
	               &error );

	SMDEV_TEST_ASSERT_EQUAL_INT64(
	 "seek_result",
	 seek_result,
	 (int64_t) 32 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	seek_result = libsmdev_handle_seek_offset(
	               handle,
	               0,
	               SEEK_SET,
	               &error );

	SMDEV_TEST_ASSERT_EQUAL_INT64(
	 "seek_result",
	 seek_result,
	 (int64_t) 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	seek_result = libsmdev_handle_seek_offset(
	               NULL,
	               0,
	               SEEK_SET,
	               &error );

	SMDEV_TEST_ASSERT_EQUAL_INT64(
	 "seek_result",
	 seek_result,
	 (int64_t) -1 );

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

/* Tests the libsmdev_handle_signal_abort function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_signal_abort(
     libsmdev_handle_t *handle )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	/* Test regular cases
	 */
	result = libsmdev_handle_signal_abort(
	          handle,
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
	result = libsmdev_handle_signal_abort(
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

/* Tests the libsmdev_handle_get_offset function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_get_offset(
     libsmdev_handle_t *handle )
{
	libcerror_error_t *error = NULL;
	off64_t offset           = 0;
	int offset_is_set        = 0;
	int result               = 0;

	/* Test regular cases
	 */
	result = libsmdev_handle_get_offset(
	          handle,
	          &offset,
	          &error );

	SMDEV_TEST_ASSERT_NOT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	offset_is_set = result;

	/* Test error cases
	 */
	result = libsmdev_handle_get_offset(
	          NULL,
	          &offset,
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

	if( offset_is_set != 0 )
	{
		result = libsmdev_handle_get_offset(
		          handle,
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
	}
	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Tests the libsmdev_handle_get_media_size function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_get_media_size(
     libsmdev_handle_t *handle )
{
	libcerror_error_t *error = NULL;
	size64_t media_size      = 0;
	int result               = 0;

	/* Test regular cases
	 */
	result = libsmdev_handle_get_media_size(
	          handle,
	          &media_size,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	SMDEV_TEST_ASSERT_EQUAL_UINT64(
	 "media_size",
	 media_size,
	 (uint64_t) SMDEV_TEST_HANDLE_FIXTURE_FILE_SIZE );

	/* Test error cases
	 */
	result = libsmdev_handle_get_media_size(
	          NULL,
	          &media_size,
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

	result = libsmdev_handle_get_media_size(
	          handle,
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

/* Tests the libsmdev_handle_get_bytes_per_sector function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_get_bytes_per_sector(
     libsmdev_handle_t *handle )
{
	libcerror_error_t *error  = NULL;
	uint32_t bytes_per_sector = 0;
	int result                = 0;

	/* Test regular cases
	 */
	result = libsmdev_handle_get_bytes_per_sector(
	          handle,
	          &bytes_per_sector,
	          &error );

	SMDEV_TEST_ASSERT_NOT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libsmdev_handle_get_bytes_per_sector(
	          NULL,
	          &bytes_per_sector,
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

	result = libsmdev_handle_get_bytes_per_sector(
	          handle,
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

/* Tests the libsmdev_handle_get_media_type function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_get_media_type(
     libsmdev_handle_t *handle )
{
	libcerror_error_t *error = NULL;
	uint8_t media_type       = 0;
	int result               = 0;

	/* Test regular cases
	 */
	result = libsmdev_handle_get_media_type(
	          handle,
	          &media_type,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "media_type",
	 media_type,
	 LIBSMDEV_MEDIA_TYPE_FIXED );

	/* Test error cases
	 */
	result = libsmdev_handle_get_media_type(
	          NULL,
	          &media_type,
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

	result = libsmdev_handle_get_media_type(
	          handle,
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

/* Tests the libsmdev_handle_get_bus_type function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_get_bus_type(
     libsmdev_handle_t *handle )
{
	libcerror_error_t *error = NULL;
	uint8_t bus_type         = 0;
	int result               = 0;

	/* Test regular cases
	 */
	result = libsmdev_handle_get_bus_type(
	          handle,
	          &bus_type,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "bus_type",
	 bus_type,
	 LIBSMDEV_BUS_TYPE_UNKNOWN );

	/* Test error cases
	 */
	result = libsmdev_handle_get_bus_type(
	          NULL,
	          &bus_type,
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

	result = libsmdev_handle_get_bus_type(
	          handle,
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

/* Tests the libsmdev_handle_get_utf8_information_value function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_get_utf8_information_value(
     libsmdev_handle_t *handle )
{
	uint8_t utf8_string[ 64 ];

	libcerror_error_t *error = NULL;
	int result               = 0;

	/* Test regular cases
	 */
	result = libsmdev_handle_get_utf8_information_value(
	          handle,
	          (uint8_t *) "model",
	          5,
	          utf8_string,
	          sizeof( utf8_string ),
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_get_utf8_information_value(
	          handle,
	          (uint8_t *) "vendor",
	          6,
	          utf8_string,
	          sizeof( utf8_string ),
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_get_utf8_information_value(
	          handle,
	          (uint8_t *) "serial_number",
	          13,
	          utf8_string,
	          sizeof( utf8_string ),
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_get_utf8_information_value(
	          handle,
	          (uint8_t *) "unknown",
	          7,
	          utf8_string,
	          sizeof( utf8_string ),
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libsmdev_handle_get_utf8_information_value(
	          NULL,
	          (uint8_t *) "model",
	          5,
	          utf8_string,
	          sizeof( utf8_string ),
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

	result = libsmdev_handle_get_utf8_information_value(
	          handle,
	          NULL,
	          0,
	          utf8_string,
	          sizeof( utf8_string ),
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

/* Tests the libsmdev_handle_get_utf16_information_value function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_get_utf16_information_value(
     libsmdev_handle_t *handle )
{
	uint16_t utf16_string[ 64 ];

	libcerror_error_t *error = NULL;
	int result               = 0;

	/* Test regular cases
	 */
	result = libsmdev_handle_get_utf16_information_value(
	          handle,
	          (uint8_t *) "model",
	          5,
	          utf16_string,
	          sizeof( utf16_string ),
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_get_utf16_information_value(
	          handle,
	          (uint8_t *) "vendor",
	          6,
	          utf16_string,
	          sizeof( utf16_string ),
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_get_utf16_information_value(
	          handle,
	          (uint8_t *) "serial_number",
	          13,
	          utf16_string,
	          sizeof( utf16_string ),
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_get_utf16_information_value(
	          handle,
	          (uint8_t *) "unknown",
	          7,
	          utf16_string,
	          sizeof( utf16_string ),
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libsmdev_handle_get_utf16_information_value(
	          NULL,
	          (uint8_t *) "model",
	          5,
	          utf16_string,
	          sizeof( utf16_string ),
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

	result = libsmdev_handle_get_utf16_information_value(
	          handle,
	          NULL,
	          0,
	          utf16_string,
	          sizeof( utf16_string ),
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

/* Tests the libsmdev_handle_get_filename_size function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_get_filename_size(
     libsmdev_handle_t *handle,
     const system_character_t *source )
{
	char narrow_source[ 256 ];

	libcerror_error_t *error      = NULL;
	size_t expected_filename_size = 0;
	size_t filename_size          = 0;
	int filename_size_is_set      = 0;
	int result                    = 0;

	/* Test regular cases
	 */
	result = smdev_test_get_narrow_source(
	          source,
	          narrow_source,
	          256,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_get_filename_size(
	          handle,
	          &filename_size,
	          &error );

	SMDEV_TEST_ASSERT_NOT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	filename_size_is_set = result;

	if( filename_size_is_set != 0 )
	{
		expected_filename_size = narrow_string_length(
		                          narrow_source ) + 1;

		SMDEV_TEST_ASSERT_EQUAL_SIZE(
		 "filename_size",
		 filename_size,
		 expected_filename_size );
	}

	/* Test error cases
	 */
	result = libsmdev_handle_get_filename_size(
	          NULL,
	          &filename_size,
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

	if( filename_size_is_set != 0 )
	{
		result = libsmdev_handle_get_filename_size(
		          handle,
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
	}
	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

#if defined( HAVE_WIDE_CHARACTER_TYPE )

/* Tests the libsmdev_handle_get_filename_size_wide function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_get_filename_size_wide(
     libsmdev_handle_t *handle,
     const system_character_t *source )
{
	wchar_t wide_source[ 256 ];

	libcerror_error_t *error      = NULL;
	size_t expected_filename_size = 0;
	size_t filename_size_wide     = 0;
	int filename_size_wide_is_set = 0;
	int result                    = 0;

	/* Test regular cases
	 */
	result = smdev_test_get_wide_source(
	          source,
	          wide_source,
	          256,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_get_filename_size_wide(
	          handle,
	          &filename_size_wide,
	          &error );

	SMDEV_TEST_ASSERT_NOT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	filename_size_wide_is_set = result;

	if( filename_size_wide_is_set != 0 )
	{
		expected_filename_size = wide_string_length(
		                          wide_source ) + 1;

		SMDEV_TEST_ASSERT_EQUAL_SIZE(
		 "filename_size_wide",
		 filename_size_wide,
		 expected_filename_size );
	}

	/* Test error cases
	 */
	result = libsmdev_handle_get_filename_size_wide(
	          NULL,
	          &filename_size_wide,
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

	if( filename_size_wide_is_set != 0 )
	{
		result = libsmdev_handle_get_filename_size_wide(
		          handle,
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
	}
	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

#endif /* defined( HAVE_WIDE_CHARACTER_TYPE ) */

/* Tests the libsmdev_handle_get_filename function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_get_filename(
     libsmdev_handle_t *handle,
     const system_character_t *source )
{
	char filename_buffer[ 256 ];
	char narrow_source[ 256 ];

	libcerror_error_t *error = NULL;
	int result               = 0;

	/* Test regular cases
	 */
	result = smdev_test_get_narrow_source(
	          source,
	          narrow_source,
	          256,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_get_filename(
	          handle,
	          filename_buffer,
	          sizeof( filename_buffer ),
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = narrow_string_compare(
	          filename_buffer,
	          narrow_source,
	          narrow_string_length( narrow_source ) + 1 );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* Test error cases
	 */
	result = libsmdev_handle_get_filename(
	          NULL,
	          filename_buffer,
	          sizeof( filename_buffer ),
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

	result = libsmdev_handle_get_filename(
	          handle,
	          NULL,
	          sizeof( filename_buffer ),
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

	result = libsmdev_handle_get_filename(
	          handle,
	          filename_buffer,
	          narrow_string_length( narrow_source ),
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

#if defined( HAVE_WIDE_CHARACTER_TYPE )

/* Tests the libsmdev_handle_get_filename_wide function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_get_filename_wide(
     libsmdev_handle_t *handle,
     const system_character_t *source )
{
	wchar_t filename_buffer[ 256 ];
	wchar_t wide_source[ 256 ];

	libcerror_error_t *error = NULL;
	int result               = 0;

	/* Test regular cases
	 */
	result = smdev_test_get_wide_source(
	          source,
	          wide_source,
	          256,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_get_filename_wide(
	          handle,
	          filename_buffer,
	          sizeof( filename_buffer ),
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = wide_string_compare(
	          filename_buffer,
	          wide_source,
	          wide_string_length( wide_source ) + 1 );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* Test error cases
	 */
	result = libsmdev_handle_get_filename_wide(
	          NULL,
	          filename_buffer,
	          sizeof( filename_buffer ),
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

	result = libsmdev_handle_get_filename_wide(
	          handle,
	          NULL,
	          sizeof( filename_buffer ),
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

	result = libsmdev_handle_get_filename_wide(
	          handle,
	          filename_buffer,
	          wide_string_length( wide_source ),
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

#endif /* defined( HAVE_WIDE_CHARACTER_TYPE ) */

#if defined( __GNUC__ ) && !defined( LIBSMDEV_DLL_IMPORT )

/* Tests the libsmdev_handle_set_filename function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_set_filename(
     libsmdev_handle_t *handle )
{
	char filename_buffer[ 256 ];

	libcerror_error_t *error           = NULL;
	libsmdev_handle_t *unopened_handle = NULL;
	size_t filename_size               = 0;
	int result                         = 0;

	/* Test error cases
	 */
	result = libsmdev_handle_set_filename(
	          NULL,
	          "test",
	          4,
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

	/* Setting the filename fails when the device file is set
	 */
	result = libsmdev_handle_set_filename(
	          handle,
	          "test",
	          4,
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
	result = libsmdev_handle_initialize(
	          &unopened_handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "unopened_handle",
	 unopened_handle );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_set_filename(
	          unopened_handle,
	          NULL,
	          4,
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

	result = libsmdev_handle_set_filename(
	          unopened_handle,
	          "test",
	          0,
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

	result = libsmdev_handle_set_filename(
	          unopened_handle,
	          "test",
	          (size_t) SSIZE_MAX,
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

	result = libsmdev_handle_set_filename(
	          unopened_handle,
	          "test",
	          4,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* The filename size includes the end of string character
	 */
	result = libsmdev_handle_get_filename_size(
	          unopened_handle,
	          &filename_size,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	SMDEV_TEST_ASSERT_EQUAL_SIZE(
	 "filename_size",
	 filename_size,
	 (size_t) 5 );

	result = libsmdev_handle_get_filename(
	          unopened_handle,
	          filename_buffer,
	          sizeof( filename_buffer ),
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = narrow_string_compare(
	          filename_buffer,
	          "test",
	          5 );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* Clean up
	 */
	result = libsmdev_handle_free(
	          &unopened_handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "unopened_handle",
	 unopened_handle );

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
	if( unopened_handle != NULL )
	{
		libsmdev_handle_free(
		 &unopened_handle,
		 NULL );
	}
	return( 0 );
}

#if defined( HAVE_WIDE_CHARACTER_TYPE )

/* Tests the libsmdev_handle_set_filename_wide function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_set_filename_wide(
     libsmdev_handle_t *handle )
{
	wchar_t filename_buffer[ 256 ];
	wchar_t wide_filename[ 32 ];

	libcerror_error_t *error           = NULL;
	libsmdev_handle_t *unopened_handle = NULL;
	size_t filename_size_wide          = 0;
	int result                         = 0;

	/* Initialize test
	 */
	wide_filename[ 0 ] = 0;

	/* Test error cases
	 */
	result = libsmdev_handle_set_filename_wide(
	          NULL,
	          wide_filename,
	          4,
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

	/* Setting the filename fails when the device file is set
	 */
	result = libsmdev_handle_set_filename_wide(
	          handle,
	          wide_filename,
	          4,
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
	result = libsmdev_handle_initialize(
	          &unopened_handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "unopened_handle",
	 unopened_handle );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_set_filename_wide(
	          unopened_handle,
	          NULL,
	          4,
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

	result = libsmdev_handle_set_filename_wide(
	          unopened_handle,
	          wide_filename,
	          0,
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

	result = libsmdev_handle_set_filename_wide(
	          unopened_handle,
	          wide_filename,
	          (size_t) SSIZE_MAX,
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

	result = smdev_test_get_wide_source(
	          _SYSTEM_STRING( "test" ),
	          wide_filename,
	          32,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_set_filename_wide(
	          unopened_handle,
	          wide_filename,
	          4,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_get_filename_size_wide(
	          unopened_handle,
	          &filename_size_wide,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	SMDEV_TEST_ASSERT_EQUAL_SIZE(
	 "filename_size_wide",
	 filename_size_wide,
	 (size_t) 5 );

	result = libsmdev_handle_get_filename_wide(
	          unopened_handle,
	          filename_buffer,
	          256,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = wide_string_compare(
	          filename_buffer,
	          wide_filename,
	          wide_string_length( wide_filename ) + 1 );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* Clean up
	 */
	result = libsmdev_handle_free(
	          &unopened_handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "unopened_handle",
	 unopened_handle );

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
	if( unopened_handle != NULL )
	{
		libsmdev_handle_free(
		 &unopened_handle,
		 NULL );
	}
	return( 0 );
}

#endif /* defined( HAVE_WIDE_CHARACTER_TYPE ) */

#endif /* defined( __GNUC__ ) && !defined( LIBSMDEV_DLL_IMPORT ) */

/* Tests the libsmdev_handle_get_number_of_sessions function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_get_number_of_sessions(
     void )
{
	libcerror_error_t *error  = NULL;
	libsmdev_handle_t *handle = NULL;
	int number_of_sessions    = 0;
	int result                = 0;

	/* Test regular cases
	 */
	result = libsmdev_handle_initialize(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "handle",
	 handle );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_get_number_of_sessions(
	          handle,
	          &number_of_sessions,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "number_of_sessions",
	 number_of_sessions,
	 0 );

	result = libsmdev_handle_free(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "handle",
	 handle );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libsmdev_handle_get_number_of_sessions(
	          NULL,
	          &number_of_sessions,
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
	if( handle != NULL )
	{
		libsmdev_handle_free(
		 &handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the libsmdev_handle_get_session function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_get_session(
     void )
{
	libcerror_error_t *error   = NULL;
	libsmdev_handle_t *handle  = NULL;
	uint64_t start_sector      = 0;
	uint64_t number_of_sectors = 0;
	int result                 = 0;

	/* Test regular cases
	 */
	result = libsmdev_handle_initialize(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "handle",
	 handle );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Retrieving a session fails when no sessions are present
	 */
	result = libsmdev_handle_get_session(
	          handle,
	          0,
	          &start_sector,
	          &number_of_sectors,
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

	result = libsmdev_handle_free(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "handle",
	 handle );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libsmdev_handle_get_session(
	          NULL,
	          0,
	          &start_sector,
	          &number_of_sectors,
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
	if( handle != NULL )
	{
		libsmdev_handle_free(
		 &handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the libsmdev_handle_get_number_of_tracks function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_get_number_of_tracks(
     void )
{
	libcerror_error_t *error  = NULL;
	libsmdev_handle_t *handle = NULL;
	int number_of_tracks      = 0;
	int result                = 0;

	/* Test regular cases
	 */
	result = libsmdev_handle_initialize(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "handle",
	 handle );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_get_number_of_tracks(
	          handle,
	          &number_of_tracks,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "number_of_tracks",
	 number_of_tracks,
	 0 );

	result = libsmdev_handle_free(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "handle",
	 handle );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libsmdev_handle_get_number_of_tracks(
	          NULL,
	          &number_of_tracks,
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
	if( handle != NULL )
	{
		libsmdev_handle_free(
		 &handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the libsmdev_handle_get_track function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_get_track(
     void )
{
	libcerror_error_t *error   = NULL;
	libsmdev_handle_t *handle  = NULL;
	uint8_t type               = 0;
	uint64_t start_sector      = 0;
	uint64_t number_of_sectors = 0;
	int result                 = 0;

	/* Test regular cases
	 */
	result = libsmdev_handle_initialize(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "handle",
	 handle );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Retrieving a track fails when no tracks are present
	 */
	result = libsmdev_handle_get_track(
	          handle,
	          0,
	          &start_sector,
	          &number_of_sectors,
	          &type,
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

	result = libsmdev_handle_free(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "handle",
	 handle );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libsmdev_handle_get_track(
	          NULL,
	          0,
	          &start_sector,
	          &number_of_sectors,
	          &type,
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
	if( handle != NULL )
	{
		libsmdev_handle_free(
		 &handle,
		 NULL );
	}
	return( 0 );
}

#if defined( __GNUC__ ) && !defined( LIBSMDEV_DLL_IMPORT )

/* Tests the libsmdev_handle_append_session function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_append_session(
     void )
{
	libcerror_error_t *error   = NULL;
	libsmdev_handle_t *handle  = NULL;
	uint64_t start_sector      = 0;
	uint64_t number_of_sectors = 0;
	int number_of_sessions     = 0;
	int result                 = 0;

	/* Test regular cases
	 */
	result = libsmdev_handle_initialize(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "handle",
	 handle );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_append_session(
	          (libsmdev_internal_handle_t *) handle,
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

	result = libsmdev_handle_get_number_of_sessions(
	          handle,
	          &number_of_sessions,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "number_of_sessions",
	 number_of_sessions,
	 1 );

	result = libsmdev_handle_get_session(
	          handle,
	          0,
	          &start_sector,
	          &number_of_sectors,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	SMDEV_TEST_ASSERT_EQUAL_UINT64(
	 "start_sector",
	 start_sector,
	 (uint64_t) 0 );

	SMDEV_TEST_ASSERT_EQUAL_UINT64(
	 "number_of_sectors",
	 number_of_sectors,
	 (uint64_t) 100 );

	result = libsmdev_handle_free(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "handle",
	 handle );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libsmdev_handle_append_session(
	          NULL,
	          0,
	          100,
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
	if( handle != NULL )
	{
		libsmdev_handle_free(
		 &handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the libsmdev_handle_append_lead_out function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_append_lead_out(
     void )
{
	libcerror_error_t *error  = NULL;
	libsmdev_handle_t *handle = NULL;
	int result                = 0;

	/* Test regular cases
	 */
	result = libsmdev_handle_initialize(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "handle",
	 handle );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_append_lead_out(
	          (libsmdev_internal_handle_t *) handle,
	          100,
	          50,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_free(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "handle",
	 handle );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libsmdev_handle_append_lead_out(
	          NULL,
	          100,
	          50,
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
	if( handle != NULL )
	{
		libsmdev_handle_free(
		 &handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the libsmdev_handle_append_track function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_append_track(
     void )
{
	libcerror_error_t *error   = NULL;
	libsmdev_handle_t *handle  = NULL;
	uint8_t type               = 0;
	uint64_t start_sector      = 0;
	uint64_t number_of_sectors = 0;
	int number_of_tracks       = 0;
	int result                 = 0;

	/* Test regular cases
	 */
	result = libsmdev_handle_initialize(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "handle",
	 handle );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_append_track(
	          (libsmdev_internal_handle_t *) handle,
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

	result = libsmdev_handle_get_number_of_tracks(
	          handle,
	          &number_of_tracks,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "number_of_tracks",
	 number_of_tracks,
	 1 );

	result = libsmdev_handle_get_track(
	          handle,
	          0,
	          &start_sector,
	          &number_of_sectors,
	          &type,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	SMDEV_TEST_ASSERT_EQUAL_UINT64(
	 "start_sector",
	 start_sector,
	 (uint64_t) 0 );

	SMDEV_TEST_ASSERT_EQUAL_UINT64(
	 "number_of_sectors",
	 number_of_sectors,
	 (uint64_t) 50 );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "type",
	 type,
	 LIBSMDEV_TRACK_TYPE_MODE1_2048 );

	result = libsmdev_handle_free(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "handle",
	 handle );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libsmdev_handle_append_track(
	          NULL,
	          0,
	          50,
	          LIBSMDEV_TRACK_TYPE_MODE1_2048,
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
	if( handle != NULL )
	{
		libsmdev_handle_free(
		 &handle,
		 NULL );
	}
	return( 0 );
}

#endif /* defined( __GNUC__ ) && !defined( LIBSMDEV_DLL_IMPORT ) */

/* Tests the libsmdev_handle_get_number_of_error_retries function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_get_number_of_error_retries(
     void )
{
	libcerror_error_t *error        = NULL;
	libsmdev_handle_t *handle       = NULL;
	uint8_t number_of_error_retries = 0;
	int result                      = 0;

	/* Test regular cases
	 */
	result = libsmdev_handle_initialize(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "handle",
	 handle );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_get_number_of_error_retries(
	          handle,
	          &number_of_error_retries,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "number_of_error_retries",
	 number_of_error_retries,
	 2 );

	result = libsmdev_handle_free(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "handle",
	 handle );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libsmdev_handle_get_number_of_error_retries(
	          NULL,
	          &number_of_error_retries,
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

	result = libsmdev_handle_get_number_of_error_retries(
	          handle,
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
	if( handle != NULL )
	{
		libsmdev_handle_free(
		 &handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the libsmdev_handle_set_number_of_error_retries function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_set_number_of_error_retries(
     void )
{
	libcerror_error_t *error        = NULL;
	libsmdev_handle_t *handle       = NULL;
	uint8_t number_of_error_retries = 0;
	int result                      = 0;

	/* Test regular cases
	 */
	result = libsmdev_handle_initialize(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "handle",
	 handle );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_set_number_of_error_retries(
	          handle,
	          5,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_get_number_of_error_retries(
	          handle,
	          &number_of_error_retries,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "number_of_error_retries",
	 number_of_error_retries,
	 5 );

	result = libsmdev_handle_free(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "handle",
	 handle );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libsmdev_handle_set_number_of_error_retries(
	          NULL,
	          5,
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
	if( handle != NULL )
	{
		libsmdev_handle_free(
		 &handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the libsmdev_handle_get_error_granularity function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_get_error_granularity(
     void )
{
	libcerror_error_t *error  = NULL;
	libsmdev_handle_t *handle = NULL;
	size_t error_granularity  = 0;
	int result                = 0;

	/* Test regular cases
	 */
	result = libsmdev_handle_initialize(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "handle",
	 handle );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_get_error_granularity(
	          handle,
	          &error_granularity,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	SMDEV_TEST_ASSERT_EQUAL_SIZE(
	 "error_granularity",
	 error_granularity,
	 (size_t) 0 );

	result = libsmdev_handle_free(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "handle",
	 handle );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libsmdev_handle_get_error_granularity(
	          NULL,
	          &error_granularity,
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

	result = libsmdev_handle_get_error_granularity(
	          handle,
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
	if( handle != NULL )
	{
		libsmdev_handle_free(
		 &handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the libsmdev_handle_set_error_granularity function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_set_error_granularity(
     void )
{
	libcerror_error_t *error  = NULL;
	libsmdev_handle_t *handle = NULL;
	size_t error_granularity  = 0;
	int result                = 0;

	/* Test regular cases
	 */
	result = libsmdev_handle_initialize(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "handle",
	 handle );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_set_error_granularity(
	          handle,
	          512,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_get_error_granularity(
	          handle,
	          &error_granularity,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	SMDEV_TEST_ASSERT_EQUAL_SIZE(
	 "error_granularity",
	 error_granularity,
	 (size_t) 512 );

	result = libsmdev_handle_free(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "handle",
	 handle );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libsmdev_handle_set_error_granularity(
	          handle,
	          (size_t) SSIZE_MAX + 1,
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

	result = libsmdev_handle_set_error_granularity(
	          NULL,
	          512,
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
	if( handle != NULL )
	{
		libsmdev_handle_free(
		 &handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the libsmdev_handle_get_error_flags function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_get_error_flags(
     void )
{
	libcerror_error_t *error  = NULL;
	libsmdev_handle_t *handle = NULL;
	uint8_t error_flags       = 0;
	int result                = 0;

	/* Test regular cases
	 */
	result = libsmdev_handle_initialize(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "handle",
	 handle );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_get_error_flags(
	          handle,
	          &error_flags,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "error_flags",
	 error_flags,
	 0 );

	result = libsmdev_handle_free(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "handle",
	 handle );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libsmdev_handle_get_error_flags(
	          NULL,
	          &error_flags,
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

	result = libsmdev_handle_get_error_flags(
	          handle,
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
	if( handle != NULL )
	{
		libsmdev_handle_free(
		 &handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the libsmdev_handle_set_error_flags function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_set_error_flags(
     void )
{
	libcerror_error_t *error  = NULL;
	libsmdev_handle_t *handle = NULL;
	uint8_t error_flags       = 0;
	int result                = 0;

	/* Test regular cases
	 */
	result = libsmdev_handle_initialize(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "handle",
	 handle );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_set_error_flags(
	          handle,
	          LIBSMDEV_ERROR_FLAG_ZERO_ON_ERROR,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_get_error_flags(
	          handle,
	          &error_flags,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "error_flags",
	 error_flags,
	 LIBSMDEV_ERROR_FLAG_ZERO_ON_ERROR );

	result = libsmdev_handle_free(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "handle",
	 handle );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libsmdev_handle_set_error_flags(
	          handle,
	          0x80,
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

	result = libsmdev_handle_set_error_flags(
	          NULL,
	          LIBSMDEV_ERROR_FLAG_ZERO_ON_ERROR,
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
	if( handle != NULL )
	{
		libsmdev_handle_free(
		 &handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the libsmdev_handle_get_number_of_errors function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_get_number_of_errors(
     void )
{
	libcerror_error_t *error  = NULL;
	libsmdev_handle_t *handle = NULL;
	int number_of_errors      = 0;
	int result                = 0;

	/* Test regular cases
	 */
	result = libsmdev_handle_initialize(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "handle",
	 handle );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_get_number_of_errors(
	          handle,
	          &number_of_errors,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "number_of_errors",
	 number_of_errors,
	 0 );

	result = libsmdev_handle_free(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "handle",
	 handle );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libsmdev_handle_get_number_of_errors(
	          NULL,
	          &number_of_errors,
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
	if( handle != NULL )
	{
		libsmdev_handle_free(
		 &handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the libsmdev_handle_get_error function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_get_error(
     void )
{
	libcerror_error_t *error  = NULL;
	libsmdev_handle_t *handle = NULL;
	off64_t offset            = 0;
	size64_t size             = 0;
	int result                = 0;

	/* Test regular cases
	 */
	result = libsmdev_handle_initialize(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "handle",
	 handle );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Retrieving an error fails when no errors are present
	 */
	result = libsmdev_handle_get_error(
	          handle,
	          0,
	          &offset,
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

	result = libsmdev_handle_free(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "handle",
	 handle );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libsmdev_handle_get_error(
	          NULL,
	          0,
	          &offset,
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
	if( handle != NULL )
	{
		libsmdev_handle_free(
		 &handle,
		 NULL );
	}
	return( 0 );
}

/* Tests additional handle error, codepage, and memory fault-injection cases
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_additional_cases(
     const system_character_t *source )
{
	uint8_t buffer[ 64 ];
	uint16_t utf16_buffer[ 64 ];
	char filename_buffer[ 256 ];

#if defined( HAVE_WIDE_CHARACTER_TYPE )
	wchar_t wide_filename_buffer[ 256 ];
#endif

	libcerror_error_t *error        = NULL;
	libsmdev_handle_t *handle       = NULL;
	off64_t offset                  = 0;
	size64_t media_size             = 0;
	size_t filename_size            = 0;
	ssize_t read_count              = 0;
	ssize_t write_count             = 0;
	uint32_t bytes_per_sector       = 0;
	uint8_t bus_type                = 0;
	uint8_t media_type              = 0;
	int result                      = 0;

#if defined( __GNUC__ ) && !defined( LIBSMDEV_DLL_IMPORT )
	uint64_t sector_count           = 0;
	uint64_t start_sector           = 0;
	uint8_t track_type              = 0;
	int count                       = 0;
#endif

#if defined( HAVE_SMDEV_TEST_MEMORY )
	int number_of_malloc_fail_tests = 8;
	int test_number                 = 0;
#endif

#if defined( HAVE_SMDEV_TEST_MEMORY )
	/* Test libsmdev_handle_initialize with malloc failing at each sub-allocation
	 */
	for( test_number = 0;
	     test_number < number_of_malloc_fail_tests;
	     test_number++ )
	{
		smdev_test_malloc_attempts_before_fail = test_number;

		result = libsmdev_handle_initialize(
		          &handle,
		          &error );

		if( smdev_test_malloc_attempts_before_fail != -1 )
		{
			smdev_test_malloc_attempts_before_fail = -1;

			if( handle != NULL )
			{
				libsmdev_handle_free(
				 &handle,
				 NULL );
			}
			break;
		}
		else
		{
			SMDEV_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 -1 );

			SMDEV_TEST_ASSERT_IS_NULL(
			 "handle",
			 handle );

			SMDEV_TEST_ASSERT_IS_NOT_NULL(
			 "error",
			 error );

			libcerror_error_free(
			 &error );
		}
	}
#endif /* defined( HAVE_SMDEV_TEST_MEMORY ) */

	/* Initialize an unopened handle to test missing-device-file error paths
	 */
	result = libsmdev_handle_initialize(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "handle",
	 handle );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test libsmdev_handle_open and libsmdev_handle_open_wide error paths
	 */
	result = libsmdev_handle_open(
	          handle,
	          "smdev_test_handle_nonexistent_file",
	          LIBSMDEV_OPEN_READ,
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

#if defined( HAVE_WIDE_CHARACTER_TYPE )
	result = libsmdev_handle_open_wide(
	          handle,
	          L"smdev_test_handle_nonexistent_file",
	          LIBSMDEV_OPEN_READ,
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

#endif /* defined( HAVE_WIDE_CHARACTER_TYPE ) */

#if defined( HAVE_SMDEV_TEST_MEMORY )
	for( test_number = 0;
	     test_number < 2;
	     test_number++ )
	{
		smdev_test_malloc_attempts_before_fail = test_number;

		result = libsmdev_handle_open(
		          handle,
		          source,
		          LIBSMDEV_OPEN_READ,
		          &error );

		if( smdev_test_malloc_attempts_before_fail != -1 )
		{
			smdev_test_malloc_attempts_before_fail = -1;

			if( result == 1 )
			{
				libsmdev_handle_close(
				 handle,
				 NULL );
			}
			break;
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
	}
#if defined( HAVE_WIDE_CHARACTER_TYPE )
	result = smdev_test_get_wide_source(
	          source,
	          wide_filename_buffer,
	          256,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	for( test_number = 0;
	     test_number < 2;
	     test_number++ )
	{
		smdev_test_malloc_attempts_before_fail = test_number;

		result = libsmdev_handle_open_wide(
		          handle,
		          wide_filename_buffer,
		          LIBSMDEV_OPEN_READ,
		          &error );

		if( smdev_test_malloc_attempts_before_fail != -1 )
		{
			smdev_test_malloc_attempts_before_fail = -1;

			if( result == 1 )
			{
				libsmdev_handle_close(
				 handle,
				 NULL );
			}
			break;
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
	}
#endif /* defined( HAVE_WIDE_CHARACTER_TYPE ) */
#endif /* defined( HAVE_SMDEV_TEST_MEMORY ) */

	read_count = libsmdev_handle_read_buffer(
	              handle,
	              buffer,
	              64,
	              &error );

	SMDEV_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	write_count = libsmdev_handle_write_buffer(
	               handle,
	               buffer,
	               64,
	               &error );

	SMDEV_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) -1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	offset = libsmdev_handle_seek_offset(
	          handle,
	          0,
	          SEEK_SET,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) -1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libsmdev_handle_get_offset(
	          handle,
	          &offset,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_get_media_size(
	          handle,
	          &media_size,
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

	result = libsmdev_handle_get_bytes_per_sector(
	          handle,
	          &bytes_per_sector,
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

	result = libsmdev_handle_get_media_type(
	          handle,
	          &media_type,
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

	result = libsmdev_handle_get_bus_type(
	          handle,
	          &bus_type,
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

	result = libsmdev_handle_get_utf8_information_value(
	          handle,
	          (uint8_t *) "vendor",
	          6,
	          buffer,
	          64,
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

	result = libsmdev_handle_get_utf16_information_value(
	          handle,
	          (uint8_t *) "vendor",
	          6,
	          utf16_buffer,
	          64,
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

	result = libsmdev_handle_get_filename_size(
	          handle,
	          &filename_size,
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

	result = libsmdev_handle_get_filename(
	          handle,
	          filename_buffer,
	          256,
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

#if defined( HAVE_WIDE_CHARACTER_TYPE )
	result = libsmdev_handle_get_filename_size_wide(
	          handle,
	          &filename_size,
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

	result = libsmdev_handle_get_filename_wide(
	          handle,
	          wide_filename_buffer,
	          256,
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

#endif /* defined( HAVE_WIDE_CHARACTER_TYPE ) */

#if defined( __GNUC__ ) && !defined( LIBSMDEV_DLL_IMPORT )
	/* Test setting and replacing filename with non-zero codepage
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

	result = libsmdev_handle_set_filename(
	          handle,
	          "first",
	          5,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_set_filename(
	          handle,
	          "second",
	          6,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

#if defined( HAVE_WIDE_CHARACTER_TYPE )
	result = libsmdev_handle_get_filename_size_wide(
	          handle,
	          &filename_size,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_get_filename_wide(
	          handle,
	          wide_filename_buffer,
	          256,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_set_filename_wide(
	          handle,
	          L"third",
	          5,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_set_filename_wide(
	          handle,
	          L"fourth",
	          6,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

#endif /* defined( HAVE_WIDE_CHARACTER_TYPE ) */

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

	/* Test append_session / append_lead_out / append_track and getters
	 */
	result = libsmdev_handle_append_session(
	          (libsmdev_internal_handle_t *) handle,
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

	result = libsmdev_handle_get_number_of_sessions(
	          handle,
	          &count,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "count",
	 count,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_get_session(
	          handle,
	          0,
	          &start_sector,
	          &sector_count,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_EQUAL_UINT64(
	 "start_sector",
	 start_sector,
	 (uint64_t) 0 );

	SMDEV_TEST_ASSERT_EQUAL_UINT64(
	 "sector_count",
	 sector_count,
	 (uint64_t) 100 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_append_lead_out(
	          (libsmdev_internal_handle_t *) handle,
	          100,
	          50,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_append_track(
	          (libsmdev_internal_handle_t *) handle,
	          0,
	          100,
	          LIBSMDEV_TRACK_TYPE_MODE1_2048,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_get_number_of_tracks(
	          handle,
	          &count,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "count",
	 count,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_get_track(
	          handle,
	          0,
	          &start_sector,
	          &sector_count,
	          &track_type,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_EQUAL_UINT64(
	 "start_sector",
	 start_sector,
	 (uint64_t) 0 );

	SMDEV_TEST_ASSERT_EQUAL_UINT64(
	 "sector_count",
	 sector_count,
	 (uint64_t) 100 );

	SMDEV_TEST_ASSERT_EQUAL_UINT8(
	 "track_type",
	 track_type,
	 LIBSMDEV_TRACK_TYPE_MODE1_2048 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test append_* error cases with invalid parameters
	 */
	result = libsmdev_handle_append_session(
	          (libsmdev_internal_handle_t *) handle,
	          (uint64_t) INT64_MAX + 1,
	          100,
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

	result = libsmdev_handle_append_lead_out(
	          (libsmdev_internal_handle_t *) handle,
	          (uint64_t) INT64_MAX + 1,
	          50,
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

	result = libsmdev_handle_append_track(
	          (libsmdev_internal_handle_t *) handle,
	          0,
	          100,
	          0xff,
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

#if defined( HAVE_SMDEV_TEST_MEMORY )
	smdev_test_malloc_attempts_before_fail = 0;

	result = libsmdev_handle_append_session(
	          (libsmdev_internal_handle_t *) handle,
	          0,
	          10,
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
	smdev_test_malloc_attempts_before_fail = 0;

	result = libsmdev_handle_append_lead_out(
	          (libsmdev_internal_handle_t *) handle,
	          0,
	          10,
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
	smdev_test_malloc_attempts_before_fail = 0;

	result = libsmdev_handle_append_track(
	          (libsmdev_internal_handle_t *) handle,
	          0,
	          10,
	          LIBSMDEV_TRACK_TYPE_AUDIO,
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
#endif /* defined( HAVE_SMDEV_TEST_MEMORY ) */
#endif /* defined( __GNUC__ ) && !defined( LIBSMDEV_DLL_IMPORT ) */

	/* Open the fixture file on handle to test read/write/seek edge cases and abort
	 */
#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
	result = libsmdev_handle_open_wide(
	          handle,
	          source,
	          LIBSMDEV_OPEN_READ_WRITE,
	          &error );
#else
	result = libsmdev_handle_open(
	          handle,
	          source,
	          LIBSMDEV_OPEN_READ_WRITE,
	          &error );
#endif
	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test zero-size read and write
	 */
	read_count = libsmdev_handle_read_buffer(
	              handle,
	              buffer,
	              0,
	              &error );

	SMDEV_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	write_count = libsmdev_handle_write_buffer(
	               handle,
	               buffer,
	               0,
	               &error );

	SMDEV_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test invalid buffer / size / offset / whence
	 */
	read_count = libsmdev_handle_read_buffer(
	              handle,
	              NULL,
	              16,
	              &error );

	SMDEV_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	read_count = libsmdev_handle_read_buffer(
	              handle,
	              buffer,
	              (size_t) SSIZE_MAX + 1,
	              &error );

	SMDEV_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	read_count = libsmdev_handle_read_buffer_at_offset(
	              handle,
	              buffer,
	              16,
	              -1,
	              &error );

	SMDEV_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	write_count = libsmdev_handle_write_buffer(
	               handle,
	               NULL,
	               16,
	               &error );

	SMDEV_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) -1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	write_count = libsmdev_handle_write_buffer(
	               handle,
	               buffer,
	               (size_t) SSIZE_MAX + 1,
	               &error );

	SMDEV_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) -1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	write_count = libsmdev_handle_write_buffer_at_offset(
	               handle,
	               buffer,
	               16,
	               -1,
	               &error );

	SMDEV_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) -1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	offset = libsmdev_handle_seek_offset(
	          handle,
	          0,
	          SEEK_END,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) SMDEV_TEST_HANDLE_FIXTURE_FILE_SIZE );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	offset = libsmdev_handle_seek_offset(
	          handle,
	          0,
	          99,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) -1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	offset = libsmdev_handle_seek_offset(
	          handle,
	          -1,
	          SEEK_SET,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) -1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Test reading at EOF returns -1 (offset exceeds media size)
	 */
	offset = libsmdev_handle_seek_offset(
	          handle,
	          0,
	          SEEK_END,
	          &error );

	SMDEV_TEST_ASSERT_NOT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) -1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	read_count = libsmdev_handle_read_buffer(
	              handle,
	              buffer,
	              16,
	              &error );

	SMDEV_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Test signal_abort stops subsequent read/write
	 */
	offset = libsmdev_handle_seek_offset(
	          handle,
	          0,
	          SEEK_SET,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_signal_abort(
	          handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	read_count = libsmdev_handle_read_buffer(
	              handle,
	              buffer,
	              16,
	              &error );

	SMDEV_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Clean up (also tests freeing an open handle -> auto-close)
	 */
	result = libsmdev_handle_free(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "handle",
	 handle );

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
	if( handle != NULL )
	{
		libsmdev_handle_free(
		 &handle,
		 NULL );
	}
	libsmdev_set_codepage(
	 0,
	 NULL );

	return( 0 );
}

#if defined( HAVE_SMDEV_TEST_FUNCTION_HOOK )

/* Tests handle device probing and read-error retry logic with mocked ioctl/read
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_ioctl_and_read_errors(
     const system_character_t *source )
{
	uint8_t buffer[ 1024 ];
	uint8_t utf8_value[ 64 ];
	uint16_t utf16_value[ 64 ];

#if defined( HAVE_WIDE_CHARACTER_TYPE )
	wchar_t wide_source[ 256 ];
#endif

	libcerror_error_t *error  = NULL;
	libsmdev_handle_t *handle = NULL;
	void *memset_result       = NULL;
	off64_t error_offset      = 0;
	size64_t error_size       = 0;
	ssize_t read_count        = 0;
	uint32_t bytes_per_sector = 0;
	uint8_t bus_type          = 0;
	uint8_t media_type        = 0;
	int number_of_errors      = 0;
	int mock_mode             = 0;
	int result                = 0;

	/* Test modes 1 (fixed ATA), 2 (removable USB), 3 (optical disc)
	 */
	for( mock_mode = 1;
	     mock_mode <= 3;
	     mock_mode++ )
	{
		result = libsmdev_handle_initialize(
		          &handle,
		          &error );

		SMDEV_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		SMDEV_TEST_ASSERT_IS_NOT_NULL(
		 "handle",
		 handle );

		SMDEV_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		smdev_test_ioctl_mock_mode = mock_mode;

#if defined( HAVE_WIDE_CHARACTER_TYPE )
		if( mock_mode == 2 )
		{
			result = smdev_test_get_wide_source(
			          source,
			          wide_source,
			          256,
			          &error );

			SMDEV_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			SMDEV_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			result = libsmdev_handle_open_wide(
			          handle,
			          wide_source,
			          LIBSMDEV_OPEN_READ,
			          &error );
		}
		else
		{
			result = libsmdev_handle_open(
			          handle,
			          source,
			          LIBSMDEV_OPEN_READ,
			          &error );
		}
#else
		result = libsmdev_handle_open(
		          handle,
		          source,
		          LIBSMDEV_OPEN_READ,
		          &error );
#endif /* defined( HAVE_WIDE_CHARACTER_TYPE ) */

		SMDEV_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		SMDEV_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libsmdev_handle_get_bytes_per_sector(
		          handle,
		          &bytes_per_sector,
		          &error );

		SMDEV_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		SMDEV_TEST_ASSERT_EQUAL_UINT32(
		 "bytes_per_sector",
		 bytes_per_sector,
		 (uint32_t) 512 );

		SMDEV_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libsmdev_handle_get_media_type(
		          handle,
		          &media_type,
		          &error );

		SMDEV_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		SMDEV_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		if( mock_mode == 1 )
		{
			SMDEV_TEST_ASSERT_EQUAL_UINT8(
			 "media_type",
			 media_type,
			 LIBSMDEV_MEDIA_TYPE_FIXED );
		}
		else if( mock_mode == 2 )
		{
			SMDEV_TEST_ASSERT_EQUAL_UINT8(
			 "media_type",
			 media_type,
			 LIBSMDEV_MEDIA_TYPE_REMOVABLE );
		}
		else
		{
			SMDEV_TEST_ASSERT_EQUAL_UINT8(
			 "media_type",
			 media_type,
			 LIBSMDEV_MEDIA_TYPE_OPTICAL );
		}
		result = libsmdev_handle_get_bus_type(
		          handle,
		          &bus_type,
		          &error );

		SMDEV_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		SMDEV_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		if( mock_mode == 1 )
		{
			SMDEV_TEST_ASSERT_EQUAL_UINT8(
			 "bus_type",
			 bus_type,
			 LIBSMDEV_BUS_TYPE_ATA );

			/* Test populated UTF-8 and UTF-16 information values + buffer-too-small
			 */
			result = libsmdev_handle_get_utf8_information_value(
			          handle,
			          (uint8_t *) "vendor",
			          6,
			          utf8_value,
			          64,
			          &error );

			SMDEV_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			SMDEV_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			result = libsmdev_handle_get_utf8_information_value(
			          handle,
			          (uint8_t *) "vendor",
			          6,
			          utf8_value,
			          2,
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

			result = libsmdev_handle_get_utf8_information_value(
			          handle,
			          (uint8_t *) "model",
			          5,
			          utf8_value,
			          64,
			          &error );

			SMDEV_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			SMDEV_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			result = libsmdev_handle_get_utf8_information_value(
			          handle,
			          (uint8_t *) "serial_number",
			          13,
			          utf8_value,
			          64,
			          &error );

			SMDEV_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			SMDEV_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			result = libsmdev_handle_get_utf16_information_value(
			          handle,
			          (uint8_t *) "vendor",
			          6,
			          utf16_value,
			          64,
			          &error );

			SMDEV_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			SMDEV_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			result = libsmdev_handle_get_utf16_information_value(
			          handle,
			          (uint8_t *) "vendor",
			          6,
			          utf16_value,
			          2,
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

			result = libsmdev_handle_get_utf16_information_value(
			          handle,
			          (uint8_t *) "model",
			          5,
			          utf16_value,
			          64,
			          &error );

			SMDEV_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			SMDEV_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			result = libsmdev_handle_get_utf16_information_value(
			          handle,
			          (uint8_t *) "serial_number",
			          13,
			          utf16_value,
			          64,
			          &error );

			SMDEV_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			SMDEV_TEST_ASSERT_IS_NULL(
			 "error",
			 error );
		}
		smdev_test_ioctl_mock_mode = 0;

		result = libsmdev_handle_close(
		          handle,
		          &error );

		SMDEV_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		SMDEV_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libsmdev_handle_free(
		          &handle,
		          &error );

		SMDEV_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		SMDEV_TEST_ASSERT_IS_NULL(
		 "handle",
		 handle );

		SMDEV_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	/* Test read error retry loop, ZERO_ON_ERROR, error granularity, and ENODEV
	 */
	result = libsmdev_handle_initialize(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "handle",
	 handle );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_open(
	          handle,
	          source,
	          LIBSMDEV_OPEN_READ,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_set_number_of_error_retries(
	          handle,
	          1,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_set_error_granularity(
	          handle,
	          512,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_set_error_flags(
	          handle,
	          LIBSMDEV_ERROR_FLAG_ZERO_ON_ERROR,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Fail 2 reads with EIO (exceeds 1 retry) -> zeroes 512 bytes, skips, reads next 512 bytes
	 */
	memset_result = memory_set(
	                 buffer,
	                 0xff,
	                 sizeof( buffer ) );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "memset_result",
	 memset_result );

	smdev_test_read_fail_errno = EIO;
	smdev_test_read_fail_count = 2;

	read_count = libsmdev_handle_read_buffer(
	              handle,
	              buffer,
	              1024,
	              &error );

	smdev_test_read_fail_count = 0;

	SMDEV_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) 1024 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	SMDEV_TEST_ASSERT_EQUAL_UINT8(
	 "buffer[ 0 ]",
	 buffer[ 0 ],
	 0 );

	result = libsmdev_handle_get_number_of_errors(
	          handle,
	          &number_of_errors,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "number_of_errors",
	 number_of_errors,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_get_error(
	          handle,
	          0,
	          &error_offset,
	          &error_size,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_EQUAL_INT64(
	 "error_offset",
	 error_offset,
	 (int64_t) 0 );

	SMDEV_TEST_ASSERT_EQUAL_UINT64(
	 "error_size",
	 error_size,
	 (uint64_t) 512 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test without ZERO_ON_ERROR and with error_granularity == 0
	 */
	result = libsmdev_handle_set_error_flags(
	          handle,
	          0,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_set_error_granularity(
	          handle,
	          0,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	smdev_test_read_fail_errno = EIO;
	smdev_test_read_fail_count = 2;

	read_count = libsmdev_handle_read_buffer(
	              handle,
	              buffer,
	              512,
	              &error );

	smdev_test_read_fail_count = 0;

	SMDEV_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) 512 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error_granularity larger than read_size (clamps skip size to read_size)
	 */
	result = libsmdev_handle_set_error_granularity(
	          handle,
	          1024,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	smdev_test_read_fail_errno = EIO;
	smdev_test_read_fail_count = 2;

	read_count = libsmdev_handle_read_buffer(
	              handle,
	              buffer,
	              512,
	              &error );

	smdev_test_read_fail_count = 0;

	SMDEV_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) 512 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test non-retryable ENODEV error -> returns -1
	 */
	smdev_test_read_fail_errno = ENODEV;
	smdev_test_read_fail_count = 1;

	read_count = libsmdev_handle_read_buffer(
	              handle,
	              buffer,
	              512,
	              &error );

	smdev_test_read_fail_count = 0;

	SMDEV_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libsmdev_handle_close(
	          handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_free(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "handle",
	 handle );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	return( 1 );

on_error:
	smdev_test_ioctl_mock_mode = 0;
	smdev_test_read_fail_count = 0;

	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( handle != NULL )
	{
		libsmdev_handle_free(
		 &handle,
		 NULL );
	}
	return( 0 );
}

#endif /* defined( HAVE_SMDEV_TEST_FUNCTION_HOOK ) */

/* Tests the error cases of functions of a handle opened on a file
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_fixture_errors(
     const system_character_t *source )
{
	char narrow_source[ 256 ];
	uint8_t buffer[ 16 ];

	libcerror_error_t *error  = NULL;
	libsmdev_handle_t *handle = NULL;
	off64_t offset            = 0;
	size_t error_granularity  = 0;
	ssize_t write_count       = 0;
	uint8_t error_flags       = 0;
	int result                = 0;

	memory_set(
	 buffer,
	 0,
	 16 );

	/* Initialize test
	 */
	result = smdev_test_get_narrow_source(
	          source,
	          narrow_source,
	          256,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_initialize(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "handle",
	 handle );

	/* Test open with a missing handle and a missing filename
	 */
	result = libsmdev_handle_open(
	          NULL,
	          narrow_source,
	          LIBSMDEV_OPEN_READ,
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

	result = libsmdev_handle_open(
	          handle,
	          NULL,
	          LIBSMDEV_OPEN_READ,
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

	/* Test if a handle opened for reading cannot be written to
	 */
	result = libsmdev_handle_open(
	          handle,
	          narrow_source,
	          LIBSMDEV_OPEN_READ,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	write_count = libsmdev_handle_write_buffer(
	              handle,
	              buffer,
	              16,
	              &error );

	SMDEV_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) -1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	write_count = libsmdev_handle_write_buffer_at_offset(
	              handle,
	              buffer,
	              16,
	              0,
	              &error );

	SMDEV_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) -1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libsmdev_handle_get_offset(
	          handle,
	          &offset,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	SMDEV_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) 0 );

	/* Test error cases of the error retries, granularity and flags functions
	 */
	result = libsmdev_handle_get_number_of_error_retries(
	          handle,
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

	result = libsmdev_handle_get_error_granularity(
	          handle,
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

	result = libsmdev_handle_set_error_granularity(
	          handle,
	          1024,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_set_error_granularity(
	          handle,
	          (size_t) SSIZE_MAX + 1,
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

	result = libsmdev_handle_get_error_granularity(
	          handle,
	          &error_granularity,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	SMDEV_TEST_ASSERT_EQUAL_SIZE(
	 "error_granularity",
	 error_granularity,
	 (size_t) 1024 );

	result = libsmdev_handle_get_error_flags(
	          handle,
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

	result = libsmdev_handle_set_error_flags(
	          handle,
	          LIBSMDEV_ERROR_FLAG_ZERO_ON_ERROR,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_set_error_flags(
	          handle,
	          0x02,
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

	result = libsmdev_handle_get_error_flags(
	          handle,
	          &error_flags,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	SMDEV_TEST_ASSERT_EQUAL_UINT8(
	 "error_flags",
	 error_flags,
	 LIBSMDEV_ERROR_FLAG_ZERO_ON_ERROR );

	/* Clean up
	 */
	result = libsmdev_handle_close(
	          handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_free(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "handle",
	 handle );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( handle != NULL )
	{
		libsmdev_handle_free(
		 &handle,
		 NULL );
	}
	return( 0 );
}

#if defined( __GNUC__ ) && !defined( LIBSMDEV_DLL_IMPORT )

/* Tests the error cases that require changing the internals of the handle
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_internal_errors(
     const system_character_t *source )
{
	char narrow_source[ 256 ];

#if defined( HAVE_SMDEV_TEST_MEMORY ) && defined( OPTIMIZATION_DISABLED )
	char filename[ 256 ];
#endif

	libcerror_error_t *error                    = NULL;
	libsmdev_handle_t *handle                   = NULL;
	libsmdev_internal_handle_t *internal_handle = NULL;
	intptr_t *saved_value                       = NULL;
	off64_t error_offset                        = 0;
	size64_t error_size                         = 0;
	uint64_t number_of_sectors                  = 0;
	uint64_t start_sector                       = 0;
	uint8_t track_type                          = 0;
	int number_of_entries                       = 0;
	int result                                  = 0;

#if defined( HAVE_SMDEV_TEST_MEMORY )
	int test_number                             = 0;

#if defined( OPTIMIZATION_DISABLED )
	uint8_t bus_type                            = 0;
	uint8_t media_type                          = 0;
#endif
#endif /* defined( HAVE_SMDEV_TEST_MEMORY ) */

	/* Initialize test
	 */
	result = smdev_test_get_narrow_source(
	          source,
	          narrow_source,
	          256,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_initialize(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "handle",
	 handle );

	/* Test determine media information without a handle
	 */
	result = libsmdev_internal_handle_determine_media_information(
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

	internal_handle = (libsmdev_internal_handle_t *) handle;

	/* Test open with missing arrays and errors range list
	 */
	saved_value = (intptr_t *) internal_handle->tracks_array;

	internal_handle->tracks_array = NULL;

	result = libsmdev_handle_open(
	          handle,
	          narrow_source,
	          LIBSMDEV_OPEN_READ,
	          &error );

	internal_handle->tracks_array = (libcdata_array_t *) saved_value;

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
	 "device_file",
	 internal_handle->device_file );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "filename",
	 internal_handle->filename );

	saved_value = (intptr_t *) internal_handle->sessions_array;

	internal_handle->sessions_array = NULL;

	result = libsmdev_handle_open(
	          handle,
	          narrow_source,
	          LIBSMDEV_OPEN_READ,
	          &error );

	internal_handle->sessions_array = (libcdata_array_t *) saved_value;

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
	 "device_file",
	 internal_handle->device_file );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "filename",
	 internal_handle->filename );

	saved_value = (intptr_t *) internal_handle->lead_outs_array;

	internal_handle->lead_outs_array = NULL;

	result = libsmdev_handle_open(
	          handle,
	          narrow_source,
	          LIBSMDEV_OPEN_READ,
	          &error );

	internal_handle->lead_outs_array = (libcdata_array_t *) saved_value;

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
	 "device_file",
	 internal_handle->device_file );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "filename",
	 internal_handle->filename );

	saved_value = (intptr_t *) internal_handle->errors_range_list;

	internal_handle->errors_range_list = NULL;

	result = libsmdev_handle_open(
	          handle,
	          narrow_source,
	          LIBSMDEV_OPEN_READ,
	          &error );

	internal_handle->errors_range_list = (libcdata_range_list_t *) saved_value;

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
	 "device_file",
	 internal_handle->device_file );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "filename",
	 internal_handle->filename );

	/* Test close with missing arrays and errors range list
	 */
	result = libsmdev_handle_open(
	          handle,
	          narrow_source,
	          LIBSMDEV_OPEN_READ,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	saved_value = (intptr_t *) internal_handle->tracks_array;

	internal_handle->tracks_array = NULL;

	result = libsmdev_handle_close(
	          handle,
	          &error );

	internal_handle->tracks_array = (libcdata_array_t *) saved_value;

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
	 "device_file",
	 internal_handle->device_file );

	result = libsmdev_handle_open(
	          handle,
	          narrow_source,
	          LIBSMDEV_OPEN_READ,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	saved_value = (intptr_t *) internal_handle->sessions_array;

	internal_handle->sessions_array = NULL;

	result = libsmdev_handle_close(
	          handle,
	          &error );

	internal_handle->sessions_array = (libcdata_array_t *) saved_value;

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
	 "device_file",
	 internal_handle->device_file );

	result = libsmdev_handle_open(
	          handle,
	          narrow_source,
	          LIBSMDEV_OPEN_READ,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	saved_value = (intptr_t *) internal_handle->lead_outs_array;

	internal_handle->lead_outs_array = NULL;

	result = libsmdev_handle_close(
	          handle,
	          &error );

	internal_handle->lead_outs_array = (libcdata_array_t *) saved_value;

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
	 "device_file",
	 internal_handle->device_file );

	result = libsmdev_handle_open(
	          handle,
	          narrow_source,
	          LIBSMDEV_OPEN_READ,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	saved_value = (intptr_t *) internal_handle->errors_range_list;

	internal_handle->errors_range_list = NULL;

	result = libsmdev_handle_close(
	          handle,
	          &error );

	internal_handle->errors_range_list = (libcdata_range_list_t *) saved_value;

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
	 "device_file",
	 internal_handle->device_file );

	/* Test the functions that retrieve the sessions, lead-outs, tracks and errors
	 * with the corresponding array or range list missing
	 */
	result = libsmdev_handle_open(
	          handle,
	          narrow_source,
	          LIBSMDEV_OPEN_READ,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	saved_value = (intptr_t *) internal_handle->sessions_array;

	internal_handle->sessions_array = NULL;

	result = libsmdev_handle_get_number_of_sessions(
	          handle,
	          &number_of_entries,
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

	result = libsmdev_handle_get_session(
	          handle,
	          0,
	          &start_sector,
	          &number_of_sectors,
	          &error );

	internal_handle->sessions_array = (libcdata_array_t *) saved_value;

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	saved_value = (intptr_t *) internal_handle->tracks_array;

	internal_handle->tracks_array = NULL;

	result = libsmdev_handle_get_number_of_tracks(
	          handle,
	          &number_of_entries,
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

	result = libsmdev_handle_get_track(
	          handle,
	          0,
	          &start_sector,
	          &number_of_sectors,
	          &track_type,
	          &error );

	internal_handle->tracks_array = (libcdata_array_t *) saved_value;

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	saved_value = (intptr_t *) internal_handle->errors_range_list;

	internal_handle->errors_range_list = NULL;

	result = libsmdev_handle_get_number_of_errors(
	          handle,
	          &number_of_entries,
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

	result = libsmdev_handle_get_error(
	          handle,
	          0,
	          &error_offset,
	          &error_size,
	          &error );

	internal_handle->errors_range_list = (libcdata_range_list_t *) saved_value;

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "number_of_entries",
	 number_of_entries,
	 0 );

	/* Test the functions that retrieve a session and a track with a missing argument
	 */
	result = libsmdev_handle_append_session(
	          internal_handle,
	          0,
	          8,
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
	          8,
	          LIBSMDEV_TRACK_TYPE_AUDIO,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_get_session(
	          handle,
	          0,
	          NULL,
	          &number_of_sectors,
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

	result = libsmdev_handle_get_track(
	          handle,
	          0,
	          NULL,
	          &number_of_sectors,
	          &track_type,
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

	/* Test determine media information when already determined
	 */
	result = libsmdev_internal_handle_determine_media_information(
	          internal_handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_internal_handle_determine_media_information(
	          internal_handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

#if defined( HAVE_SMDEV_TEST_MEMORY )

#if defined( OPTIMIZATION_DISABLED )

	/* Test close with memset failing when clearing the vendor, model and serial number
	 */
	result = libsmdev_handle_close(
	          handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	for( test_number = 0;
	     test_number < 3;
	     test_number++ )
	{
		result = libsmdev_handle_open(
		          handle,
		          narrow_source,
		          LIBSMDEV_OPEN_READ,
		          &error );

		SMDEV_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		SMDEV_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		smdev_test_memset_attempts_before_fail = test_number;

		result = libsmdev_handle_close(
		          handle,
		          &error );

		if( smdev_test_memset_attempts_before_fail != -1 )
		{
			smdev_test_memset_attempts_before_fail = -1;

			break;
		}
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
	/* Test open and get filename with memcpy failing
	 */
	smdev_test_memcpy_attempts_before_fail = 0;

	result = libsmdev_handle_open(
	          handle,
	          narrow_source,
	          LIBSMDEV_OPEN_READ,
	          &error );

	if( smdev_test_memcpy_attempts_before_fail != -1 )
	{
		smdev_test_memcpy_attempts_before_fail = -1;

		libsmdev_handle_close(
		 handle,
		 NULL );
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

		SMDEV_TEST_ASSERT_IS_NULL(
		 "filename",
		 internal_handle->filename );
	}
	result = libsmdev_handle_open(
	          handle,
	          narrow_source,
	          LIBSMDEV_OPEN_READ,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	smdev_test_memcpy_attempts_before_fail = 0;

	result = libsmdev_handle_get_filename(
	          handle,
	          filename,
	          256,
	          &error );

	if( smdev_test_memcpy_attempts_before_fail != -1 )
	{
		smdev_test_memcpy_attempts_before_fail = -1;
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

	/* Test determine media information with memset failing
	 */
	internal_handle->media_information_set = 0;
	smdev_test_memset_attempts_before_fail = 0;

	result = libsmdev_handle_get_media_type(
	          handle,
	          &media_type,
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

	/* Test determine media information with malloc failing
	 */
	internal_handle->media_information_set = 0;
	smdev_test_malloc_attempts_before_fail = 0;

	result = libsmdev_handle_get_media_type(
	          handle,
	          &media_type,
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

		SMDEV_TEST_ASSERT_EQUAL_UINT8(
		 "media_type",
		 media_type,
		 0 );

		libcerror_error_free(
		 &error );
	}

	internal_handle->media_information_set = 0;
	smdev_test_malloc_attempts_before_fail = 0;

	result = libsmdev_handle_get_bus_type(
	          handle,
	          &bus_type,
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

		SMDEV_TEST_ASSERT_EQUAL_UINT8(
		 "bus_type",
		 bus_type,
		 0 );

		libcerror_error_free(
		 &error );
	}

#endif /* defined( OPTIMIZATION_DISABLED ) */

	/* Test append of a session, lead-out and track with realloc failing
	 * when the array needs to grow
	 */
	result = libsmdev_handle_close(
	          handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_free(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "handle",
	 handle );

	result = libsmdev_handle_initialize(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "handle",
	 handle );

	internal_handle = (libsmdev_internal_handle_t *) handle;

	for( test_number = 0;
	     test_number < 64;
	     test_number++ )
	{
		smdev_test_realloc_attempts_before_fail = 0;

		result = libsmdev_handle_append_session(
		          internal_handle,
		          0,
		          8,
		          &error );

		if( smdev_test_realloc_attempts_before_fail != -1 )
		{
			smdev_test_realloc_attempts_before_fail = -1;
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

			break;
		}
		SMDEV_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		SMDEV_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	for( test_number = 0;
	     test_number < 64;
	     test_number++ )
	{
		smdev_test_realloc_attempts_before_fail = 0;

		result = libsmdev_handle_append_lead_out(
		          internal_handle,
		          0,
		          8,
		          &error );

		if( smdev_test_realloc_attempts_before_fail != -1 )
		{
			smdev_test_realloc_attempts_before_fail = -1;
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

			break;
		}
		SMDEV_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		SMDEV_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	for( test_number = 0;
	     test_number < 64;
	     test_number++ )
	{
		smdev_test_realloc_attempts_before_fail = 0;

		result = libsmdev_handle_append_track(
		          internal_handle,
		          0,
		          8,
		          LIBSMDEV_TRACK_TYPE_AUDIO,
		          &error );

		if( smdev_test_realloc_attempts_before_fail != -1 )
		{
			smdev_test_realloc_attempts_before_fail = -1;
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

			break;
		}
		SMDEV_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		SMDEV_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	result = libsmdev_handle_open(
	          handle,
	          narrow_source,
	          LIBSMDEV_OPEN_READ,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

#endif /* defined( HAVE_SMDEV_TEST_MEMORY ) */

	/* Clean up
	 */
	result = libsmdev_handle_close(
	          handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_free(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "handle",
	 handle );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( handle != NULL )
	{
		libsmdev_handle_free(
		 &handle,
		 NULL );
	}
	return( 0 );
}

#endif /* defined( __GNUC__ ) && !defined( LIBSMDEV_DLL_IMPORT ) */

#if defined( HAVE_SMDEV_TEST_FUNCTION_HOOK )

/* Tests the device information and open and close errors with mocked system calls
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_device_errors(
     const system_character_t *source )
{
	char narrow_source[ 256 ];
	uint8_t utf8_value[ 64 ];

	libcerror_error_t *error  = NULL;
	libsmdev_handle_t *handle = NULL;
	uint8_t bus_type          = 0;
	uint8_t media_type        = 0;
	int result                = 0;

	/* Initialize test
	 */
	result = smdev_test_get_narrow_source(
	          source,
	          narrow_source,
	          256,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_initialize(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "handle",
	 handle );

	/* Test a drive on which the SCSI inquiry and HDIO identity fail
	 */
	smdev_test_ioctl_mock_mode = 4;

	result = libsmdev_handle_open(
	          handle,
	          narrow_source,
	          LIBSMDEV_OPEN_READ,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_get_bus_type(
	          handle,
	          &bus_type,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	SMDEV_TEST_ASSERT_EQUAL_UINT8(
	 "bus_type",
	 bus_type,
	 LIBSMDEV_BUS_TYPE_ATA );

	result = libsmdev_handle_get_utf8_information_value(
	          handle,
	          (uint8_t *) "vendor",
	          6,
	          utf8_value,
	          64,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_get_utf8_information_value(
	          handle,
	          (uint8_t *) "model",
	          5,
	          utf8_value,
	          64,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_get_utf8_information_value(
	          handle,
	          (uint8_t *) "serial_number",
	          13,
	          utf8_value,
	          64,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_close(
	          handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test a serial number that does not fit in the handle
	 */
	smdev_test_ioctl_mock_mode = 5;

	result = libsmdev_handle_open(
	          handle,
	          narrow_source,
	          LIBSMDEV_OPEN_READ,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_get_utf8_information_value(
	          handle,
	          (uint8_t *) "vendor",
	          6,
	          utf8_value,
	          64,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = narrow_string_compare(
	          (char *) utf8_value,
	          "TESTVND",
	          8 );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = libsmdev_handle_get_utf8_information_value(
	          handle,
	          (uint8_t *) "model",
	          5,
	          utf8_value,
	          64,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = narrow_string_compare(
	          (char *) utf8_value,
	          "TESTMODEL",
	          10 );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = libsmdev_handle_get_utf8_information_value(
	          handle,
	          (uint8_t *) "serial_number",
	          13,
	          utf8_value,
	          64,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_close(
	          handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test an optical disc drive with an invalid table of contents
	 */
	smdev_test_ioctl_mock_mode = 6;

	result = libsmdev_handle_open(
	          handle,
	          narrow_source,
	          LIBSMDEV_OPEN_READ,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_get_media_type(
	          handle,
	          &media_type,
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

	SMDEV_TEST_ASSERT_EQUAL_UINT8(
	 "media_type",
	 media_type,
	 0 );

	result = libsmdev_handle_close(
	          handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test a block size that does not fit the media size
	 */
	smdev_test_ioctl_mock_mode = 1;

	smdev_test_ioctl_block_size = 3000;

	result = libsmdev_handle_open(
	          handle,
	          narrow_source,
	          LIBSMDEV_OPEN_READ,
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

	smdev_test_ioctl_block_size = 512;

	smdev_test_ioctl_mock_mode = 0;

	result = libsmdev_handle_free(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "handle",
	 handle );

	result = libsmdev_handle_initialize(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "handle",
	 handle );

	/* Test open with posix_fadvise failing
	 */
	smdev_test_posix_fadvise_fail_count = 1;

	result = libsmdev_handle_open(
	          handle,
	          narrow_source,
	          LIBSMDEV_OPEN_READ,
	          &error );

	if( smdev_test_posix_fadvise_fail_count != 0 )
	{
		/* libcfile was built without posix_fadvise
		 */
		smdev_test_posix_fadvise_fail_count = 0;

		libsmdev_handle_close(
		 handle,
		 NULL );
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
	/* Test close and free with close failing
	 */
	result = libsmdev_handle_open(
	          handle,
	          narrow_source,
	          LIBSMDEV_OPEN_READ,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	smdev_test_close_fail_count = 1;

	result = libsmdev_handle_close(
	          handle,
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

	result = libsmdev_handle_open(
	          handle,
	          narrow_source,
	          LIBSMDEV_OPEN_READ,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Both the close and the free of the device file fail
	 */
	smdev_test_close_fail_count = 2;

	result = libsmdev_handle_close(
	          handle,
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

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "smdev_test_close_fail_count",
	 smdev_test_close_fail_count,
	 0 );

	result = libsmdev_handle_free(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "handle",
	 handle );

	result = libsmdev_handle_initialize(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "handle",
	 handle );

	result = libsmdev_handle_open(
	          handle,
	          narrow_source,
	          LIBSMDEV_OPEN_READ,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	smdev_test_close_fail_count = 1;

	result = libsmdev_handle_free(
	          &handle,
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
	 "handle",
	 handle );

	return( 1 );

on_error:
	smdev_test_ioctl_mock_mode          = 0;
	smdev_test_ioctl_block_size         = 512;
	smdev_test_posix_fadvise_fail_count = 0;
	smdev_test_close_fail_count         = 0;

	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( handle != NULL )
	{
		libsmdev_handle_free(
		 &handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the libsmdev_handle_read_buffer function with failing system calls
 * Returns 1 if successful or 0 if not
 */
int smdev_test_handle_read_buffer_errors(
     const system_character_t *source )
{
	char narrow_source[ 256 ];
	uint8_t buffer[ 512 ];

	FILE *file_stream         = NULL;
	libcerror_error_t *error  = NULL;
	libsmdev_handle_t *handle = NULL;
	off64_t offset            = 0;
	ssize_t read_count        = 0;
	int result                = 0;

#if defined( HAVE_SMDEV_TEST_MEMORY ) && defined( OPTIMIZATION_DISABLED )
	int number_of_errors      = 0;
#endif

	/* Initialize test
	 */
	result = smdev_test_get_narrow_source(
	          source,
	          narrow_source,
	          256,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_initialize(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "handle",
	 handle );

	result = libsmdev_handle_open(
	          handle,
	          narrow_source,
	          LIBSMDEV_OPEN_READ,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_set_number_of_error_retries(
	          handle,
	          1,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_set_error_granularity(
	          handle,
	          512,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test read that returns no data
	 */
	smdev_test_read_return_zero = 1;

	read_count = libsmdev_handle_read_buffer(
	              handle,
	              buffer,
	              512,
	              &error );

	SMDEV_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test seek of the current offset failing after a read error
	 */
	smdev_test_read_fail_errno = EIO;
	smdev_test_read_fail_count = 1;

	smdev_test_lseek_attempts_before_fail = 0;

	read_count = libsmdev_handle_read_buffer(
	              handle,
	              buffer,
	              512,
	              &error );

	SMDEV_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "smdev_test_lseek_attempts_before_fail",
	 smdev_test_lseek_attempts_before_fail,
	 -1 );

	/* Test seek past the unreadable data failing
	 */
	smdev_test_read_fail_errno            = EIO;
	smdev_test_read_fail_count            = 2;
	smdev_test_lseek_attempts_before_fail = 2;

	read_count = libsmdev_handle_read_buffer(
	              handle,
	              buffer,
	              512,
	              &error );

	SMDEV_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "smdev_test_lseek_attempts_before_fail",
	 smdev_test_lseek_attempts_before_fail,
	 -1 );

	/* Test a current offset that drifted forwards, the drifted size counts as read
	 */
	offset = libsmdev_handle_seek_offset(
	          handle,
	          0,
	          SEEK_SET,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	smdev_test_read_fail_errno = EIO;
	smdev_test_read_fail_count = 1;

	smdev_test_lseek_offset_drift = 100;

	read_count = libsmdev_handle_read_buffer(
	              handle,
	              buffer,
	              512,
	              &error );

	SMDEV_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) 512 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	SMDEV_TEST_ASSERT_EQUAL_UINT8(
	 "buffer[ 101 ]",
	 buffer[ 101 ],
	 1 );

	/* Test a current offset that drifted past the requested size
	 */
	offset = libsmdev_handle_seek_offset(
	          handle,
	          0,
	          SEEK_SET,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	smdev_test_read_fail_errno = EIO;
	smdev_test_read_fail_count = 1;

	smdev_test_lseek_offset_drift = 1000;

	read_count = libsmdev_handle_read_buffer(
	              handle,
	              buffer,
	              512,
	              &error );

	SMDEV_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	result = libcerror_error_matches(
	          error,
	          LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
	          LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	libcerror_error_free(
	 &error );

	/* Test a current offset that drifted backwards
	 */
	offset = libsmdev_handle_seek_offset(
	              handle,
	              1024,
	              SEEK_SET,
	              &error );

	SMDEV_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) 1024 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	smdev_test_read_fail_errno = EIO;
	smdev_test_read_fail_count = 1;

	smdev_test_lseek_offset_drift = -512;

	read_count = libsmdev_handle_read_buffer(
	              handle,
	              buffer,
	              512,
	              &error );

	SMDEV_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

#if defined( HAVE_SMDEV_TEST_MEMORY ) && defined( OPTIMIZATION_DISABLED )

	/* Without retries the first read error is handled immediately
	 */
	result = libsmdev_handle_set_number_of_error_retries(
	          handle,
	          0,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test zero-ing the buffer failing
	 */
	result = libsmdev_handle_set_error_flags(
	          handle,
	          LIBSMDEV_ERROR_FLAG_ZERO_ON_ERROR,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	offset = libsmdev_handle_seek_offset(
	          handle,
	          0,
	          SEEK_SET,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	smdev_test_read_fail_errno  = EIO;
	smdev_test_read_fail_count  = 1;
	smdev_test_lseek_arm_memset = 1;

	read_count = libsmdev_handle_read_buffer(
	              handle,
	              buffer,
	              512,
	              &error );

	if( smdev_test_memset_attempts_before_fail != -1 )
	{
		smdev_test_memset_attempts_before_fail = -1;
	}
	else
	{
		SMDEV_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) -1 );

		SMDEV_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );
	}

	/* Test zero-ing the remainder of the buffer failing
	 */
	result = libsmdev_handle_set_error_flags(
	          handle,
	          0,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	offset = libsmdev_handle_seek_offset(
	          handle,
	          0,
	          SEEK_SET,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	smdev_test_read_fail_errno  = EIO;
	smdev_test_read_fail_count  = 1;
	smdev_test_lseek_arm_memset = 1;

	read_count = libsmdev_handle_read_buffer(
	              handle,
	              buffer,
	              512,
	              &error );

	if( smdev_test_memset_attempts_before_fail != -1 )
	{
		smdev_test_memset_attempts_before_fail = -1;
	}
	else
	{
		SMDEV_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) -1 );

		SMDEV_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );
	}

	/* Test adding the read error to the range list failing, the only recorded error is the one of
	 * the failed seek past the unreadable data
	 */
	offset = libsmdev_handle_seek_offset(
	          handle,
	          0,
	          SEEK_SET,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	smdev_test_read_fail_errno  = EIO;
	smdev_test_read_fail_count  = 1;
	smdev_test_lseek_arm_malloc = 1;

	read_count = libsmdev_handle_read_buffer(
	              handle,
	              buffer,
	              512,
	              &error );

	if( smdev_test_malloc_attempts_before_fail != -1 )
	{
		smdev_test_malloc_attempts_before_fail = -1;
	}
	else
	{
		SMDEV_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) -1 );

		SMDEV_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );
	}

	result = libsmdev_handle_get_number_of_errors(
	          handle,
	          &number_of_errors,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "number_of_errors",
	 number_of_errors,
	 1 );

#endif /* defined( HAVE_SMDEV_TEST_MEMORY ) && defined( OPTIMIZATION_DISABLED ) */

	/* Test read of a device file that no longer exists
	 */
	result = libsmdev_handle_close(
	          handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	file_stream = file_stream_open(
	               SMDEV_TEST_HANDLE_REMOVED_FILENAME,
	               FILE_STREAM_BINARY_OPEN_WRITE );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "file_stream",
	 file_stream );

	result = (int) file_stream_write(
	                file_stream,
	                narrow_source,
	                16 );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 16 );

	result = file_stream_close(
	          file_stream );

	file_stream = NULL;

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = libsmdev_handle_open(
	          handle,
	          SMDEV_TEST_HANDLE_REMOVED_FILENAME,
	          LIBSMDEV_OPEN_READ,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = remove(
	          SMDEV_TEST_HANDLE_REMOVED_FILENAME );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	smdev_test_read_fail_errno = EIO;
	smdev_test_read_fail_count = 1;

	read_count = libsmdev_handle_read_buffer(
	              handle,
	              buffer,
	              512,
	              &error );

	SMDEV_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Clean up
	 */
	result = libsmdev_handle_close(
	          handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libsmdev_handle_free(
	          &handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "handle",
	 handle );

	return( 1 );

on_error:
	smdev_test_read_fail_count            = 0;
	smdev_test_read_return_zero           = 0;
	smdev_test_lseek_attempts_before_fail = -1;
	smdev_test_lseek_offset_drift         = 0;

#if defined( HAVE_SMDEV_TEST_MEMORY )
	smdev_test_lseek_arm_malloc           = 0;
	smdev_test_lseek_arm_memset           = 0;
#endif
	if( file_stream != NULL )
	{
		file_stream_close(
		 file_stream );
	}
	remove(
	 SMDEV_TEST_HANDLE_REMOVED_FILENAME );

	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( handle != NULL )
	{
		libsmdev_handle_free(
		 &handle,
		 NULL );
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
	uint8_t fixture_data[ SMDEV_TEST_HANDLE_FIXTURE_FILE_SIZE ];

	FILE *fixture_stream               = NULL;
	libcerror_error_t *error           = NULL;
	libcfile_file_t *device_file       = NULL;
	libsmdev_handle_t *fixture_handle  = NULL;
	libsmdev_handle_t *handle          = NULL;
	system_character_t *fixture_source = NULL;
	system_character_t *source         = NULL;
	size_t fixture_index               = 0;
	int result                         = 0;

	SMDEV_TEST_UNREFERENCED_PARAMETER( argc )
	SMDEV_TEST_UNREFERENCED_PARAMETER( argv )

#if defined( HAVE_DEBUG_OUTPUT ) && defined( SMDEV_TEST_HANDLE_VERBOSE )
	libsmdev_notify_set_verbose(
	 1 );
	libsmdev_notify_set_stream(
	 stderr,
	 NULL );
#endif

	SMDEV_TEST_RUN(
	 "libsmdev_handle_initialize",
	 smdev_test_handle_initialize );

	SMDEV_TEST_RUN(
	 "libsmdev_handle_free",
	 smdev_test_handle_free );

	SMDEV_TEST_RUN(
	 "libsmdev_handle_get_number_of_sessions",
	 smdev_test_handle_get_number_of_sessions );

	SMDEV_TEST_RUN(
	 "libsmdev_handle_get_session",
	 smdev_test_handle_get_session );

	SMDEV_TEST_RUN(
	 "libsmdev_handle_get_number_of_tracks",
	 smdev_test_handle_get_number_of_tracks );

	SMDEV_TEST_RUN(
	 "libsmdev_handle_get_track",
	 smdev_test_handle_get_track );

#if defined( __GNUC__ ) && !defined( LIBSMDEV_DLL_IMPORT )

	SMDEV_TEST_RUN(
	 "libsmdev_handle_append_session",
	 smdev_test_handle_append_session );

	SMDEV_TEST_RUN(
	 "libsmdev_handle_append_lead_out",
	 smdev_test_handle_append_lead_out );

	SMDEV_TEST_RUN(
	 "libsmdev_handle_append_track",
	 smdev_test_handle_append_track );

#endif /* defined( __GNUC__ ) && !defined( LIBSMDEV_DLL_IMPORT ) */

	SMDEV_TEST_RUN(
	 "libsmdev_handle_get_number_of_error_retries",
	 smdev_test_handle_get_number_of_error_retries );

	SMDEV_TEST_RUN(
	 "libsmdev_handle_set_number_of_error_retries",
	 smdev_test_handle_set_number_of_error_retries );

	SMDEV_TEST_RUN(
	 "libsmdev_handle_get_error_granularity",
	 smdev_test_handle_get_error_granularity );

	SMDEV_TEST_RUN(
	 "libsmdev_handle_set_error_granularity",
	 smdev_test_handle_set_error_granularity );

	SMDEV_TEST_RUN(
	 "libsmdev_handle_get_error_flags",
	 smdev_test_handle_get_error_flags );

	SMDEV_TEST_RUN(
	 "libsmdev_handle_set_error_flags",
	 smdev_test_handle_set_error_flags );

	SMDEV_TEST_RUN(
	 "libsmdev_handle_get_number_of_errors",
	 smdev_test_handle_get_number_of_errors );

	SMDEV_TEST_RUN(
	 "libsmdev_handle_get_error",
	 smdev_test_handle_get_error );

	/* Create a fixture file and run the file-based tests
	 */
	fixture_source = _SYSTEM_STRING( SMDEV_TEST_HANDLE_FIXTURE_FILENAME );

	for( fixture_index = 0;
	     fixture_index < sizeof( fixture_data );
	     fixture_index++ )
	{
		fixture_data[ fixture_index ] = (uint8_t) fixture_index;
	}

#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
	fixture_stream = file_stream_open_wide(
	                  fixture_source,
	                  _SYSTEM_STRING( "wb" ) );
#else
	fixture_stream = file_stream_open(
	                  fixture_source,
	                  FILE_STREAM_BINARY_OPEN_WRITE );
#endif

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "fixture_stream",
	 fixture_stream );

	result = file_stream_write(
	          fixture_stream,
	          fixture_data,
	          sizeof( fixture_data ) );

	SMDEV_TEST_ASSERT_EQUAL_SIZE(
	 "result",
	 (size_t) result,
	 sizeof( fixture_data ) );

	result = file_stream_close(
	          fixture_stream );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	fixture_stream = NULL;

	result = libsmdev_handle_initialize(
	          &fixture_handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "fixture_handle",
	 fixture_handle );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
	result = libsmdev_handle_open_wide(
	          fixture_handle,
	          fixture_source,
	          LIBSMDEV_OPEN_READ_WRITE,
	          &error );
#else
	result = libsmdev_handle_open(
	          fixture_handle,
	          fixture_source,
	          LIBSMDEV_OPEN_READ_WRITE,
	          &error );
#endif

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	SMDEV_TEST_RUN_WITH_ARGS(
	 "libsmdev_handle_get_offset",
	 smdev_test_handle_get_offset,
	 fixture_handle );

	SMDEV_TEST_RUN_WITH_ARGS(
	 "libsmdev_handle_read_buffer",
	 smdev_test_handle_read_buffer,
	 fixture_handle );

	SMDEV_TEST_RUN_WITH_ARGS(
	 "libsmdev_handle_read_buffer_at_offset",
	 smdev_test_handle_read_buffer_at_offset,
	 fixture_handle );

	SMDEV_TEST_RUN_WITH_ARGS(
	 "libsmdev_handle_write_buffer",
	 smdev_test_handle_write_buffer,
	 fixture_handle );

	SMDEV_TEST_RUN_WITH_ARGS(
	 "libsmdev_handle_write_buffer_at_offset",
	 smdev_test_handle_write_buffer_at_offset,
	 fixture_handle );

	SMDEV_TEST_RUN_WITH_ARGS(
	 "libsmdev_handle_seek_offset",
	 smdev_test_handle_seek_offset,
	 fixture_handle );

	SMDEV_TEST_RUN_WITH_ARGS(
	 "libsmdev_handle_get_media_size",
	 smdev_test_handle_get_media_size,
	 fixture_handle );

	SMDEV_TEST_RUN_WITH_ARGS(
	 "libsmdev_handle_get_bytes_per_sector",
	 smdev_test_handle_get_bytes_per_sector,
	 fixture_handle );

	SMDEV_TEST_RUN_WITH_ARGS(
	 "libsmdev_handle_get_media_type",
	 smdev_test_handle_get_media_type,
	 fixture_handle );

	SMDEV_TEST_RUN_WITH_ARGS(
	 "libsmdev_handle_get_bus_type",
	 smdev_test_handle_get_bus_type,
	 fixture_handle );

	SMDEV_TEST_RUN_WITH_ARGS(
	 "libsmdev_handle_get_utf8_information_value",
	 smdev_test_handle_get_utf8_information_value,
	 fixture_handle );

	SMDEV_TEST_RUN_WITH_ARGS(
	 "libsmdev_handle_get_utf16_information_value",
	 smdev_test_handle_get_utf16_information_value,
	 fixture_handle );

	SMDEV_TEST_RUN_WITH_ARGS(
	 "libsmdev_handle_get_filename_size",
	 smdev_test_handle_get_filename_size,
	 fixture_handle,
	 fixture_source );

	SMDEV_TEST_RUN_WITH_ARGS(
	 "libsmdev_handle_get_filename",
	 smdev_test_handle_get_filename,
	 fixture_handle,
	 fixture_source );

#if defined( HAVE_WIDE_CHARACTER_TYPE )

	SMDEV_TEST_RUN_WITH_ARGS(
	 "libsmdev_handle_get_filename_size_wide",
	 smdev_test_handle_get_filename_size_wide,
	 fixture_handle,
	 fixture_source );

	SMDEV_TEST_RUN_WITH_ARGS(
	 "libsmdev_handle_get_filename_wide",
	 smdev_test_handle_get_filename_wide,
	 fixture_handle,
	 fixture_source );

#endif /* defined( HAVE_WIDE_CHARACTER_TYPE ) */

#if defined( __GNUC__ ) && !defined( LIBSMDEV_DLL_IMPORT )

	SMDEV_TEST_RUN_WITH_ARGS(
	 "libsmdev_handle_set_filename",
	 smdev_test_handle_set_filename,
	 fixture_handle );

#endif /* defined( __GNUC__ ) && !defined( LIBSMDEV_DLL_IMPORT ) */

#if defined( HAVE_WIDE_CHARACTER_TYPE ) && defined( __GNUC__ ) && !defined( LIBSMDEV_DLL_IMPORT )

	SMDEV_TEST_RUN_WITH_ARGS(
	 "libsmdev_handle_set_filename_wide",
	 smdev_test_handle_set_filename_wide,
	 fixture_handle );

#endif /* defined( HAVE_WIDE_CHARACTER_TYPE ) && defined( __GNUC__ ) && !defined( LIBSMDEV_DLL_IMPORT ) */

	SMDEV_TEST_RUN_WITH_ARGS(
	 "libsmdev_handle_signal_abort",
	 smdev_test_handle_signal_abort,
	 fixture_handle );

	/* Clean up
	 */
	result = smdev_test_handle_close_source(
	          &fixture_handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "fixture_handle",
	 fixture_handle );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	SMDEV_TEST_RUN_WITH_ARGS(
	 "libsmdev_handle_open",
	 smdev_test_handle_open,
	 fixture_source );

#if defined( HAVE_WIDE_CHARACTER_TYPE )

	SMDEV_TEST_RUN_WITH_ARGS(
	 "libsmdev_handle_open_wide",
	 smdev_test_handle_open_wide,
	 fixture_source );

#endif /* defined( HAVE_WIDE_CHARACTER_TYPE ) */

	SMDEV_TEST_RUN(
	 "libsmdev_handle_close",
	 smdev_test_handle_close );

	SMDEV_TEST_RUN_WITH_ARGS(
	 "libsmdev_handle_open_close",
	 smdev_test_handle_open_close,
	 fixture_source );

	SMDEV_TEST_RUN_WITH_ARGS(
	 "libsmdev_handle_additional_cases",
	 smdev_test_handle_additional_cases,
	 fixture_source );

	SMDEV_TEST_RUN_WITH_ARGS(
	 "libsmdev_handle_fixture_errors",
	 smdev_test_handle_fixture_errors,
	 fixture_source );

#if defined( __GNUC__ ) && !defined( LIBSMDEV_DLL_IMPORT )

	SMDEV_TEST_RUN_WITH_ARGS(
	 "libsmdev_handle_internal_errors",
	 smdev_test_handle_internal_errors,
	 fixture_source );

#endif /* defined( __GNUC__ ) && !defined( LIBSMDEV_DLL_IMPORT ) */

#if defined( HAVE_SMDEV_TEST_FUNCTION_HOOK )

	SMDEV_TEST_RUN_WITH_ARGS(
	 "libsmdev_handle_device_errors",
	 smdev_test_handle_device_errors,
	 fixture_source );

	SMDEV_TEST_RUN_WITH_ARGS(
	 "libsmdev_handle_read_buffer_errors",
	 smdev_test_handle_read_buffer_errors,
	 fixture_source );

	SMDEV_TEST_RUN_WITH_ARGS(
	 "libsmdev_handle_ioctl_and_read_errors",
	 smdev_test_handle_ioctl_and_read_errors,
	 fixture_source );

#endif /* defined( HAVE_SMDEV_TEST_FUNCTION_HOOK ) */

	remove(
	 SMDEV_TEST_HANDLE_FIXTURE_FILENAME );

	/* Probe for a storage device and run the device-based tests
	 */
	result = libcfile_file_initialize(
	          &device_file,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "device_file",
	 device_file );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

#if defined( WINAPI )
	source = _SYSTEM_STRING( "\\\\.\\PhysicalDrive0" );
#else
	source = _SYSTEM_STRING( "/dev/sda" );

#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
	result = libcfile_file_exists_wide(
	          source,
	          NULL );
#else
	result = libcfile_file_exists(
	          source,
	          NULL );
#endif
	if( result != 1 )
	{
		source = _SYSTEM_STRING( "/dev/vda" );
	}
#endif
#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
	result = libcfile_file_open_wide(
	          device_file,
	          source,
	          LIBCFILE_OPEN_READ,
	          NULL );
#else
	result = libcfile_file_open(
	          device_file,
	          source,
	          LIBCFILE_OPEN_READ,
	          NULL );
#endif
	if( result != 1 )
	{
		source = NULL;
	}
	result = libcfile_file_close(
	          device_file,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcfile_file_free(
	          &device_file,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "device_file",
	 device_file );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

#if !defined( __BORLANDC__ ) || ( __BORLANDC__ >= 0x0560 )
	if( source != NULL )
	{
		SMDEV_TEST_RUN_WITH_ARGS(
		 "libsmdev_handle_open",
		 smdev_test_handle_open,
		 source );

#if defined( HAVE_WIDE_CHARACTER_TYPE )

		SMDEV_TEST_RUN_WITH_ARGS(
		 "libsmdev_handle_open_wide",
		 smdev_test_handle_open_wide,
		 source );

#endif /* defined( HAVE_WIDE_CHARACTER_TYPE ) */

#if defined( LIBSMDEV_HAVE_BFIO )

		/* TODO add test for libsmdev_handle_open_file_io_handle
		 */

#endif /* defined( LIBSMDEV_HAVE_BFIO ) */

		SMDEV_TEST_RUN(
		 "libsmdev_handle_close",
		 smdev_test_handle_close );

		SMDEV_TEST_RUN_WITH_ARGS(
		 "libsmdev_handle_open_close",
		 smdev_test_handle_open_close,
		 source );

		/* Initialize test
		 */
		result = smdev_test_handle_open_source(
		          &handle,
		          source,
		          &error );

		SMDEV_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		SMDEV_TEST_ASSERT_IS_NOT_NULL(
		 "handle",
		 handle );

		SMDEV_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		SMDEV_TEST_RUN_WITH_ARGS(
		 "libsmdev_handle_signal_abort",
		 smdev_test_handle_signal_abort,
		 handle );

		SMDEV_TEST_RUN_WITH_ARGS(
		 "libsmdev_handle_get_offset",
		 smdev_test_handle_get_offset,
		 handle );

		SMDEV_TEST_RUN_WITH_ARGS(
		 "libsmdev_handle_get_filename_size",
		 smdev_test_handle_get_filename_size,
		 handle,
		 source );

		SMDEV_TEST_RUN_WITH_ARGS(
		 "libsmdev_handle_get_filename",
		 smdev_test_handle_get_filename,
		 handle,
		 source );

#if defined( HAVE_WIDE_CHARACTER_TYPE )

		SMDEV_TEST_RUN_WITH_ARGS(
		 "libsmdev_handle_get_filename_size_wide",
		 smdev_test_handle_get_filename_size_wide,
		 handle,
		 source );

		SMDEV_TEST_RUN_WITH_ARGS(
		 "libsmdev_handle_get_filename_wide",
		 smdev_test_handle_get_filename_wide,
		 handle,
		 source );

#endif /* defined( HAVE_WIDE_CHARACTER_TYPE ) */

		/* Clean up
		 */
		result = smdev_test_handle_close_source(
		          &handle,
		          &error );

		SMDEV_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		SMDEV_TEST_ASSERT_IS_NULL(
		 "handle",
		 handle );

		SMDEV_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
#endif /* !defined( __BORLANDC__ ) || ( __BORLANDC__ >= 0x0560 ) */

	return( EXIT_SUCCESS );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( handle != NULL )
	{
		smdev_test_handle_close_source(
		 &handle,
		 NULL );
	}
	if( fixture_handle != NULL )
	{
		smdev_test_handle_close_source(
		 &fixture_handle,
		 NULL );
	}
	if( device_file != NULL )
	{
		libcfile_file_free(
		 &device_file,
		 NULL );
	}
	remove(
	 SMDEV_TEST_HANDLE_FIXTURE_FILENAME );
	return( EXIT_FAILURE );
}
