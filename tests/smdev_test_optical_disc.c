/*
 * Library optical_disc functions test program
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
#include <types.h>

#if defined( HAVE_STDARG_H ) || defined( WINAPI )
#include <stdarg.h>
#endif

#if defined( HAVE_STDLIB_H ) || defined( WINAPI )
#include <stdlib.h>
#endif

#if defined( HAVE_SYS_IOCTL_H )
#include <sys/ioctl.h>
#endif

#if defined( HAVE_CYGWIN_HDREG_H )
#include <cygwin/hdreg.h>
#endif

#if defined( HAVE_LINUX_CDROM_H )
#include <linux/cdrom.h>
#endif

#if defined( HAVE_LINUX_HDREG_H )
#include <linux/hdreg.h>
#endif

#if defined( HAVE_SCSI_SG_H )
#include <scsi/sg.h>
#endif

#if defined( HAVE_GNU_DL_DLSYM ) && defined( HAVE_STDARG_H ) && defined( __GNUC__ ) && !defined( __clang__ ) && !defined( __CYGWIN__ ) && !defined( LIBSMDEV_DLL_IMPORT ) && !defined( __SANITIZE_ADDRESS__ )
#define __USE_GNU
#include <dlfcn.h>
#undef __USE_GNU

#define HAVE_SMDEV_TEST_FUNCTION_HOOK	1
#endif

#include "smdev_test_libcerror.h"
#include "smdev_test_libcfile.h"
#include "smdev_test_libsmdev.h"
#include "smdev_test_macros.h"
#include "smdev_test_memory.h"
#include "smdev_test_unused.h"

#include "../libsmdev/libsmdev_handle.h"
#include "../libsmdev/libsmdev_optical_disc.h"
#include "../libsmdev/libsmdev_scsi.h"

#if defined( __GNUC__ ) && !defined( LIBSMDEV_DLL_IMPORT )

#if defined( HAVE_LINUX_CDROM_H )

#if defined( HAVE_SMDEV_TEST_FUNCTION_HOOK )

static int (*smdev_test_real_ioctl)(int, unsigned long, ...) = NULL;
static int smdev_test_ioctl_mock_mode                        = 0;

#if defined( HAVE_SMDEV_TEST_MEMORY )

/* Number of mocked ioctl calls after which memset is made to fail, 0 for disabled,
 * and the number of memset calls that succeed after that before one fails
 */
static int smdev_test_ioctl_arm_memset                       = 0;
static int smdev_test_ioctl_memset_attempts                  = 0;

#endif /* defined( HAVE_SMDEV_TEST_MEMORY ) */

/* Mock modes:
 * 0: disabled
 * 1: CDROMREADTOCHDR + CDROMREADTOCENTRY valid multi-session LBA+MSF (SG_IO fails)
 * 2: CDROMREADTOCHDR + CDROMREADTOCENTRY unsupported format on track 1
 * 3: CDROMREADTOCHDR + CDROMREADTOCENTRY offset out of bounds on track 2
 * 4: CDROMREADTOCHDR + CDROMREADTOCENTRY track size < 11400 on session 0
 * 5: CDROMREADTOCHDR + CDROMREADTOCENTRY track size < 6900 on session 1
 * 6: CDROMREADTOCHDR + CDROMREADTOCENTRY unsupported format on leadout
 * 7: CDROMREADTOCHDR + CDROMREADTOCENTRY offset out of bounds on leadout
 * 8: CDROMREADTOCHDR + CDROMREADTOCENTRY fails on entry 2
 * 9: like 1 but CDROMREADTOCENTRY fails on the lead out
 * 10: SG_IO valid raw TOC (2 tracks + 0xa0/0xa1/0xa2/0xb0 + track info mode1/mode2/audio)
 * 11: SG_IO large raw TOC (> 1024 bytes, triggers realloc)
 * 12: SG_IO raw TOC empty (returns 4 bytes -> result == 0, clears arrays)
 * 13: SG_IO raw TOC with track info session mismatch
 * 14: SG_IO raw TOC with track info track number mismatch
 * 15: SG_IO raw TOC with session offset >= next_session_offset
 * 16: SG_IO raw TOC with session number mismatch
 * 17: SG_IO raw TOC with trailing track after loop (session_index == number_of_sessions)
 * 18: SG_IO raw TOC with track_offset < last_track_offset
 * 19: SG_IO raw TOC with (track_index + 1) != track_number
 * 20: SG_IO raw TOC with read_track_information failing in loop
 * 21: SG_IO raw TOC with trailing track mode1/mode2 and session mismatch
 * 22: SG_IO raw TOC with trailing track mode2 and valid session
 * 23: like 11 but the second READ TOC fails
 * 24: like 10 but the session number of 0xb0 and of the last track is 2
 */
int ioctl(
     int fd,
     unsigned long request,
     ... )
{
	va_list argument_list;

	struct cdrom_tocentry *toc_entry = NULL;
	struct cdrom_tochdr *toc_header  = NULL;
	void *data                       = NULL;
	int result                       = 0;

#if defined( HAVE_SCSI_SG_H )
	struct sg_io_hdr *sg_io_header   = NULL;
	uint8_t *cdb                     = NULL;
	uint8_t *dxferp                  = NULL;
#endif

	va_start(
	 argument_list,
	 request );

	data = va_arg(
	        argument_list,
	        void * );

	va_end(
	 argument_list );

#if defined( HAVE_SMDEV_TEST_MEMORY )
	if( smdev_test_ioctl_arm_memset > 0 )
	{
		smdev_test_ioctl_arm_memset--;

		if( smdev_test_ioctl_arm_memset == 0 )
		{
			result = ioctl(
			          fd,
			          request,
			          data );

			smdev_test_memset_attempts_before_fail = smdev_test_ioctl_memset_attempts;

			return( result );
		}
	}
#endif
	if( smdev_test_ioctl_mock_mode != 0 )
	{
		if( request == (unsigned long) CDROMREADTOCHDR )
		{
			if( ( smdev_test_ioctl_mock_mode >= 1 )
			 && ( smdev_test_ioctl_mock_mode <= 9 ) )
			{
				toc_header            = (struct cdrom_tochdr *) data;
				toc_header->cdth_trk0 = 1;
				toc_header->cdth_trk1 = 3;

				return( 0 );
			}
			return( -1 );
		}
		else if( request == (unsigned long) CDROMREADTOCENTRY )
		{
			toc_entry = (struct cdrom_tocentry *) data;

			if( ( smdev_test_ioctl_mock_mode == 9 )
			 && ( toc_entry->cdte_track == CDROM_LEADOUT ) )
			{
				return( -1 );
			}
			if( ( smdev_test_ioctl_mock_mode == 1 )
			 || ( smdev_test_ioctl_mock_mode == 9 ) )
			{
				if( toc_entry->cdte_track == 1 )
				{
					toc_entry->cdte_format   = CDROM_LBA;
					toc_entry->cdte_ctrl     = 0;
					toc_entry->cdte_addr.lba = 0;
				}
				else if( toc_entry->cdte_track == 2 )
				{
					toc_entry->cdte_format          = CDROM_MSF;
					toc_entry->cdte_ctrl            = CDROM_DATA_TRACK;
					toc_entry->cdte_addr.msf.minute = 3;
					toc_entry->cdte_addr.msf.second = 0;
					toc_entry->cdte_addr.msf.frame  = 0;
				}
				else if( toc_entry->cdte_track == 3 )
				{
					toc_entry->cdte_format   = CDROM_LBA;
					toc_entry->cdte_ctrl     = CDROM_DATA_TRACK;
					toc_entry->cdte_addr.lba = 25000;
				}
				else if( toc_entry->cdte_track == CDROM_LEADOUT )
				{
					toc_entry->cdte_format          = CDROM_MSF;
					toc_entry->cdte_ctrl            = CDROM_DATA_TRACK;
					toc_entry->cdte_addr.msf.minute = 10;
					toc_entry->cdte_addr.msf.second = 0;
					toc_entry->cdte_addr.msf.frame  = 0;
				}
				return( 0 );
			}
			else if( smdev_test_ioctl_mock_mode == 2 )
			{
				toc_entry->cdte_format = 99;

				return( 0 );
			}
			else if( smdev_test_ioctl_mock_mode == 3 )
			{
				toc_entry->cdte_format   = CDROM_LBA;
				toc_entry->cdte_ctrl     = 0;
				toc_entry->cdte_addr.lba = ( toc_entry->cdte_track == 1 ) ? 5000 : 100;

				return( 0 );
			}
			else if( smdev_test_ioctl_mock_mode == 4 )
			{
				toc_entry->cdte_format   = CDROM_LBA;
				toc_entry->cdte_ctrl     = CDROM_DATA_TRACK;
				toc_entry->cdte_addr.lba = ( toc_entry->cdte_track == 1 ) ? 0 : 100;

				return( 0 );
			}
			else if( smdev_test_ioctl_mock_mode == 5 )
			{
				toc_entry->cdte_format = CDROM_LBA;
				toc_entry->cdte_ctrl   = CDROM_DATA_TRACK;

				if( toc_entry->cdte_track == 1 )
				{
					toc_entry->cdte_addr.lba = 0;
				}
				else if( toc_entry->cdte_track == 2 )
				{
					toc_entry->cdte_addr.lba = 15000;
				}
				else
				{
					toc_entry->cdte_addr.lba = 16000;
				}
				return( 0 );
			}
			else if( smdev_test_ioctl_mock_mode == 6 )
			{
				toc_entry->cdte_ctrl = 0;

				if( toc_entry->cdte_track == CDROM_LEADOUT )
				{
					toc_entry->cdte_format = 99;
				}
				else
				{
					toc_entry->cdte_format   = CDROM_LBA;
					toc_entry->cdte_addr.lba = (int) toc_entry->cdte_track * 1000;
				}
				return( 0 );
			}
			else if( smdev_test_ioctl_mock_mode == 7 )
			{
				toc_entry->cdte_format = CDROM_LBA;
				toc_entry->cdte_ctrl   = 0;

				if( toc_entry->cdte_track == CDROM_LEADOUT )
				{
					toc_entry->cdte_addr.lba = 10;
				}
				else
				{
					toc_entry->cdte_addr.lba = (int) toc_entry->cdte_track * 1000;
				}
				return( 0 );
			}
			else if( smdev_test_ioctl_mock_mode == 8 )
			{
				if( toc_entry->cdte_track == 1 )
				{
					toc_entry->cdte_format   = CDROM_LBA;
					toc_entry->cdte_ctrl     = 0;
					toc_entry->cdte_addr.lba = 0;

					return( 0 );
				}
				return( -1 );
			}
			return( -1 );
		}
#if defined( HAVE_SCSI_SG_H )
		else if( request == (unsigned long) SG_IO )
		{
			sg_io_header = (struct sg_io_hdr *) data;
			cdb          = sg_io_header->cmdp;
			dxferp       = (uint8_t *) sg_io_header->dxferp;

			if( smdev_test_ioctl_mock_mode < 10 )
			{
				return( -1 );
			}
			sg_io_header->info = SG_INFO_OK;

			if( cdb[ 0 ] == LIBSMDEV_SCSI_OPERATION_CODE_READ_TOC )
			{
				if( memory_set(
				     dxferp,
				     0,
				     sg_io_header->dxfer_len ) == NULL )
				{
					return( -1 );
				}
				if( ( smdev_test_ioctl_mock_mode == 23 )
				 && ( sg_io_header->dxfer_len > 1024 ) )
				{
					return( -1 );
				}
				if( ( smdev_test_ioctl_mock_mode == 11 )
				 || ( smdev_test_ioctl_mock_mode == 23 ) )
				{
					/* Large TOC: header advertises 1038 bytes (4 + 94*11)
					 */
					if( memory_set(
					     dxferp,
					     0xff,
					     sg_io_header->dxfer_len ) == NULL )
					{
						return( -1 );
					}

					dxferp[ 0 ] = 0x04;
					dxferp[ 1 ] = 0x0e;
					dxferp[ 2 ] = 1;
					dxferp[ 3 ] = 0;

					return( 0 );
				}
				if( smdev_test_ioctl_mock_mode == 12 )
				{
					dxferp[ 0 ] = 0x00;
					dxferp[ 1 ] = 0x04;

					return( 0 );
				}
				/* Build 7 entries (4 + 7*11 = 81 bytes):
				 * 0: 0xa0 first_track = 1
				 * 1: 0xa1 last_track  = 3
				 * 2: 0xa2 lead_out    = 06:00.00 (26850)
				 * 3: 0x01 track 1     = 00:02.00 (0)
				 * 4: 0x02 track 2     = 02:00.00 (8850)
				 * 5: 0x03 track 3     = 04:00.00 (17850)
				 * 6: 0xb0 next_sess   = 07:00.00 (31500)
				 */
				dxferp[ 0 ] = 0x00;
				dxferp[ 1 ] = ( ( smdev_test_ioctl_mock_mode == 17 )
				             || ( smdev_test_ioctl_mock_mode == 21 )
				             || ( smdev_test_ioctl_mock_mode == 22 ) ) ? 70 : 81;
				dxferp[ 2 ] = 1;
				dxferp[ 3 ] = ( ( smdev_test_ioctl_mock_mode == 17 )
				             || ( smdev_test_ioctl_mock_mode == 22 ) ) ? 0 : 1;

				/* Entry 0: 0xa0
				 */
				dxferp[ 4 + 0 ] = 1;
				dxferp[ 4 + 3 ] = 0xa0;
				dxferp[ 4 + 8 ] = 1;

				/* Entry 1: 0xa1
				 */
				dxferp[ 15 + 0 ] = 1;
				dxferp[ 15 + 3 ] = 0xa1;
				dxferp[ 15 + 8 ] = 3;

				/* Entry 2: 0xa2
				 */
				dxferp[ 26 + 0 ]  = 1;
				dxferp[ 26 + 3 ]  = 0xa2;
				dxferp[ 26 + 8 ]  = 6;
				dxferp[ 26 + 9 ]  = 0;
				dxferp[ 26 + 10 ] = 0;

				/* Entry 3: track 1
				 */
				dxferp[ 37 + 0 ]  = 1;
				dxferp[ 37 + 3 ]  = 1;
				dxferp[ 37 + 8 ]  = 0;
				dxferp[ 37 + 9 ]  = 2;
				dxferp[ 37 + 10 ] = 0;

				/* Entry 4: track 2
				 */
				dxferp[ 48 + 0 ]  = 1;
				dxferp[ 48 + 3 ]  = ( smdev_test_ioctl_mock_mode == 19 ) ? 5 : 2;
				dxferp[ 48 + 8 ]  = 2;
				dxferp[ 48 + 9 ]  = 0;
				dxferp[ 48 + 10 ] = 0;

				/* Entry 5: track 3
				 */
				dxferp[ 59 + 0 ]  = 1;
				dxferp[ 59 + 3 ]  = 3;
				dxferp[ 59 + 8 ]  = ( smdev_test_ioctl_mock_mode == 18 ) ? 1 : 4;
				dxferp[ 59 + 9 ]  = 0;
				dxferp[ 59 + 10 ] = 0;

				if( ( smdev_test_ioctl_mock_mode != 17 )
				 && ( smdev_test_ioctl_mock_mode != 21 )
				 && ( smdev_test_ioctl_mock_mode != 22 ) )
				{
					/* Entry 6: 0xb0
					 */
					dxferp[ 70 + 0 ] = ( ( smdev_test_ioctl_mock_mode == 16 )
					                  || ( smdev_test_ioctl_mock_mode == 24 ) ) ? 2 : 1;
					dxferp[ 70 + 3 ] = 0xb0;
					dxferp[ 70 + 4 ] = ( smdev_test_ioctl_mock_mode == 15 ) ? 0 : 7;
					dxferp[ 70 + 5 ] = 0;
					dxferp[ 70 + 6 ] = 0;
				}
				return( 0 );
			}
			else if( cdb[ 0 ] == LIBSMDEV_SCSI_OPERATION_CODE_READ_TRACK_INFORMATION )
			{
				if( smdev_test_ioctl_mock_mode == 20 )
				{
					return( -1 );
				}
				if( memory_set(
				     dxferp,
				     0,
				     sg_io_header->dxfer_len ) == NULL )
				{
					return( -1 );
				}

				dxferp[ 0 ] = 0x00;
				dxferp[ 1 ] = 0x20;
				dxferp[ 2 ] = ( smdev_test_ioctl_mock_mode == 13 ) ? 9 : 1;

				/* Determine track number from offset in cdb[ 2..5 ]
				 */
				if( ( cdb[ 2 ] == 0 )
				 && ( cdb[ 3 ] == 0 )
				 && ( cdb[ 4 ] == 0 )
				 && ( cdb[ 5 ] == 0 ) )
				{
					dxferp[ 3 ] = ( smdev_test_ioctl_mock_mode == 14 ) ? 9 : 1;
					dxferp[ 5 ] = 0x04;
					dxferp[ 6 ] = 0x01;
				}
				else if( cdb[ 4 ] == 0x22 )
				{
					dxferp[ 3 ] = 2;
					dxferp[ 5 ] = 0x04;
					dxferp[ 6 ] = 0x02;
				}
				else
				{
					if( ( smdev_test_ioctl_mock_mode == 17 )
					 || ( smdev_test_ioctl_mock_mode == 21 )
					 || ( smdev_test_ioctl_mock_mode == 22 ) )
					{
						dxferp[ 2 ] = 0;
						dxferp[ 3 ] = 0;
					}
					else
					{
						dxferp[ 2 ] = ( smdev_test_ioctl_mock_mode == 24 ) ? 2 : dxferp[ 2 ];
						dxferp[ 3 ] = 3;
					}
					if( smdev_test_ioctl_mock_mode == 21 )
					{
						dxferp[ 5 ] = 0x04;
						dxferp[ 6 ] = 0x01;
					}
					else if( smdev_test_ioctl_mock_mode == 22 )
					{
						dxferp[ 5 ] = 0x04;
						dxferp[ 6 ] = 0x02;
					}
					else
					{
						dxferp[ 5 ] = 0x00;
						dxferp[ 6 ] = 0x00;
					}
				}
				return( 0 );
			}
			return( -1 );
		}
#endif /* defined( HAVE_SCSI_SG_H ) */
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

#endif /* defined( HAVE_SMDEV_TEST_FUNCTION_HOOK ) */

/* Tests the libsmdev_optical_disc_get_table_of_contents function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_optical_disc_get_table_of_contents(
     void )
{
	libcerror_error_t *error     = NULL;
	libcfile_file_t *device_file = NULL;
	libsmdev_handle_t *handle    = NULL;
	int result                   = 0;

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

	/* Test regular cases
	 */
#if defined( WINAPI )
	result = libcfile_file_open_wide(
	          device_file,
	          L"\\\\.\\CDROM0",
	          LIBCFILE_OPEN_READ,
	          NULL );
#else
	result = libcfile_file_open(
	          device_file,
	          "/dev/cdrom",
	          LIBCFILE_OPEN_READ,
	          NULL );
#endif

	if( result == 1 )
	{
		result = libsmdev_optical_disc_get_table_of_contents(
		          device_file,
		          (libsmdev_internal_handle_t *) handle,
		          &error );

		SMDEV_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		SMDEV_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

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
	}
	/* Test on a closed file
	 */
	result = libsmdev_optical_disc_get_table_of_contents(
	          device_file,
	          (libsmdev_internal_handle_t *) handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

#if defined( HAVE_SMDEV_TEST_FUNCTION_HOOK )
	/* Test fallback from SCSI to IOCTL with mocked ioctl
	 */
	result = libcfile_file_open(
	          device_file,
	          "/dev/null",
	          LIBCFILE_OPEN_READ,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Mode 12: SCSI returns 0 -> falls back to IOCTL (fails -> returns 0)
	 */
	smdev_test_ioctl_mock_mode = 12;

	result = libsmdev_optical_disc_get_table_of_contents(
	          device_file,
	          (libsmdev_internal_handle_t *) handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Mode 17: SCSI returns 1 directly
	 */
	smdev_test_ioctl_mock_mode = 17;

	result = libsmdev_optical_disc_get_table_of_contents(
	          device_file,
	          (libsmdev_internal_handle_t *) handle,
	          &error );

	smdev_test_ioctl_mock_mode = 0;

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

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
#endif /* defined( HAVE_SMDEV_TEST_FUNCTION_HOOK ) */

	/* Test error cases
	 */
	result = libsmdev_optical_disc_get_table_of_contents(
	          NULL,
	          (libsmdev_internal_handle_t *) handle,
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

	result = libsmdev_optical_disc_get_table_of_contents(
	          device_file,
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

	/* Clean up
	 */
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
	if( device_file != NULL )
	{
		libcfile_file_free(
		 &device_file,
		 NULL );
	}
	if( handle != NULL )
	{
		libsmdev_handle_free(
		 &handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the libsmdev_optical_disc_get_table_of_contents_ioctl function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_optical_disc_get_table_of_contents_ioctl(
     void )
{
	libcerror_error_t *error     = NULL;
	libcfile_file_t *device_file = NULL;
	libsmdev_handle_t *handle    = NULL;
	int result                   = 0;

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

	/* Test regular cases
	 */
#if defined( WINAPI )
	result = libcfile_file_open_wide(
	          device_file,
	          L"\\\\.\\CDROM0",
	          LIBCFILE_OPEN_READ,
	          NULL );
#else
	result = libcfile_file_open(
	          device_file,
	          "/dev/cdrom",
	          LIBCFILE_OPEN_READ,
	          NULL );
#endif

	if( result == 1 )
	{
		result = libsmdev_optical_disc_get_table_of_contents_ioctl(
		          device_file,
		          (libsmdev_internal_handle_t *) handle,
		          &error );

		SMDEV_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		SMDEV_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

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
	}
	/* Test on a closed file
	 */
	result = libsmdev_optical_disc_get_table_of_contents_ioctl(
	          device_file,
	          (libsmdev_internal_handle_t *) handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

#if defined( HAVE_SMDEV_TEST_FUNCTION_HOOK )
	/* Test regular and error cases with mocked CDROM ioctls
	 */
	result = libcfile_file_open(
	          device_file,
	          "/dev/null",
	          LIBCFILE_OPEN_READ,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	smdev_test_ioctl_mock_mode = 1;

	result = libsmdev_optical_disc_get_table_of_contents_ioctl(
	          device_file,
	          (libsmdev_internal_handle_t *) handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases: modes 2..7
	 */
	smdev_test_ioctl_mock_mode = 2;

	result = libsmdev_optical_disc_get_table_of_contents_ioctl(
	          device_file,
	          (libsmdev_internal_handle_t *) handle,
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

	smdev_test_ioctl_mock_mode = 3;

	result = libsmdev_optical_disc_get_table_of_contents_ioctl(
	          device_file,
	          (libsmdev_internal_handle_t *) handle,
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

	smdev_test_ioctl_mock_mode = 4;

	result = libsmdev_optical_disc_get_table_of_contents_ioctl(
	          device_file,
	          (libsmdev_internal_handle_t *) handle,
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

	smdev_test_ioctl_mock_mode = 5;

	result = libsmdev_optical_disc_get_table_of_contents_ioctl(
	          device_file,
	          (libsmdev_internal_handle_t *) handle,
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

	smdev_test_ioctl_mock_mode = 6;

	result = libsmdev_optical_disc_get_table_of_contents_ioctl(
	          device_file,
	          (libsmdev_internal_handle_t *) handle,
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

	smdev_test_ioctl_mock_mode = 7;

	result = libsmdev_optical_disc_get_table_of_contents_ioctl(
	          device_file,
	          (libsmdev_internal_handle_t *) handle,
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

	smdev_test_ioctl_mock_mode = 8;

	result = libsmdev_optical_disc_get_table_of_contents_ioctl(
	          device_file,
	          (libsmdev_internal_handle_t *) handle,
	          &error );

	smdev_test_ioctl_mock_mode = 0;

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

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
#endif /* defined( HAVE_SMDEV_TEST_FUNCTION_HOOK ) */

	/* Test error cases
	 */
	result = libsmdev_optical_disc_get_table_of_contents_ioctl(
	          NULL,
	          (libsmdev_internal_handle_t *) handle,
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

	result = libsmdev_optical_disc_get_table_of_contents_ioctl(
	          device_file,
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

	/* Clean up
	 */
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
	if( device_file != NULL )
	{
		libcfile_file_free(
		 &device_file,
		 NULL );
	}
	if( handle != NULL )
	{
		libsmdev_handle_free(
		 &handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the libsmdev_optical_disc_get_table_of_contents_scsi function
 * Returns 1 if successful or 0 if not
 */
int smdev_test_optical_disc_get_table_of_contents_scsi(
     void )
{
	libcerror_error_t *error     = NULL;
	libcfile_file_t *device_file = NULL;
	libsmdev_handle_t *handle    = NULL;
	int result                   = 0;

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

	/* Test regular cases
	 */
#if defined( WINAPI )
	result = libcfile_file_open_wide(
	          device_file,
	          L"\\\\.\\CDROM0",
	          LIBCFILE_OPEN_READ,
	          NULL );
#else
	result = libcfile_file_open(
	          device_file,
	          "/dev/cdrom",
	          LIBCFILE_OPEN_READ,
	          NULL );
#endif

	if( result == 1 )
	{
		result = libsmdev_optical_disc_get_table_of_contents_scsi(
		          device_file,
		          (libsmdev_internal_handle_t *) handle,
		          &error );

		SMDEV_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		SMDEV_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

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
	}
	/* Test on a closed file
	 */
	result = libsmdev_optical_disc_get_table_of_contents_scsi(
	          device_file,
	          (libsmdev_internal_handle_t *) handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

#if defined( HAVE_SMDEV_TEST_MEMORY )

	/* Test libsmdev_optical_disc_get_table_of_contents_scsi with malloc failing
	 */
	smdev_test_malloc_attempts_before_fail = 0;

	result = libsmdev_optical_disc_get_table_of_contents_scsi(
	          device_file,
	          (libsmdev_internal_handle_t *) handle,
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

	/* Test libsmdev_optical_disc_get_table_of_contents_scsi with memset failing
	 */
	smdev_test_memset_attempts_before_fail = 0;

	result = libsmdev_optical_disc_get_table_of_contents_scsi(
	          device_file,
	          (libsmdev_internal_handle_t *) handle,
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
#endif /* defined( HAVE_SMDEV_TEST_MEMORY ) */

#if defined( HAVE_SMDEV_TEST_FUNCTION_HOOK ) && defined( HAVE_SCSI_SG_H )
	/* Test regular and error cases with mocked SG_IO ioctl
	 */
	result = libcfile_file_open(
	          device_file,
	          "/dev/null",
	          LIBCFILE_OPEN_READ,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Mode 10: valid 3-track session with 0xb0
	 */
	smdev_test_ioctl_mock_mode = 10;

	result = libsmdev_optical_disc_get_table_of_contents_scsi(
	          device_file,
	          (libsmdev_internal_handle_t *) handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Mode 11: large TOC triggering memory_reallocate
	 */
	smdev_test_ioctl_mock_mode = 11;

	result = libsmdev_optical_disc_get_table_of_contents_scsi(
	          device_file,
	          (libsmdev_internal_handle_t *) handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Mode 13..16: validation error paths
	 */
	smdev_test_ioctl_mock_mode = 13;

	result = libsmdev_optical_disc_get_table_of_contents_scsi(
	          device_file,
	          (libsmdev_internal_handle_t *) handle,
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

	smdev_test_ioctl_mock_mode = 14;

	result = libsmdev_optical_disc_get_table_of_contents_scsi(
	          device_file,
	          (libsmdev_internal_handle_t *) handle,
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

	smdev_test_ioctl_mock_mode = 15;

	result = libsmdev_optical_disc_get_table_of_contents_scsi(
	          device_file,
	          (libsmdev_internal_handle_t *) handle,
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

	smdev_test_ioctl_mock_mode = 16;

	result = libsmdev_optical_disc_get_table_of_contents_scsi(
	          device_file,
	          (libsmdev_internal_handle_t *) handle,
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

	/* Mode 17: trailing track processed after loop -> returns 1
	 */
	smdev_test_ioctl_mock_mode = 17;

	result = libsmdev_optical_disc_get_table_of_contents_scsi(
	          device_file,
	          (libsmdev_internal_handle_t *) handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Mode 18: track_offset < last_track_offset
	 */
	smdev_test_ioctl_mock_mode = 18;

	result = libsmdev_optical_disc_get_table_of_contents_scsi(
	          device_file,
	          (libsmdev_internal_handle_t *) handle,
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

	/* Mode 19: track number out of bounds
	 */
	smdev_test_ioctl_mock_mode = 19;

	result = libsmdev_optical_disc_get_table_of_contents_scsi(
	          device_file,
	          (libsmdev_internal_handle_t *) handle,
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

	/* Mode 20: read_track_information failing in loop
	 */
	smdev_test_ioctl_mock_mode = 20;

	result = libsmdev_optical_disc_get_table_of_contents_scsi(
	          device_file,
	          (libsmdev_internal_handle_t *) handle,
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

	/* Mode 21: trailing track mode1 with session_index != number_of_sessions
	 */
	smdev_test_ioctl_mock_mode = 21;

	result = libsmdev_optical_disc_get_table_of_contents_scsi(
	          device_file,
	          (libsmdev_internal_handle_t *) handle,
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

	/* Mode 22: trailing track mode2 with valid session
	 */
	smdev_test_ioctl_mock_mode = 22;

	result = libsmdev_optical_disc_get_table_of_contents_scsi(
	          device_file,
	          (libsmdev_internal_handle_t *) handle,
	          &error );

	smdev_test_ioctl_mock_mode = 0;

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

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
#endif /* defined( HAVE_SMDEV_TEST_FUNCTION_HOOK ) && defined( HAVE_SCSI_SG_H ) */

	/* Test error cases
	 */
	result = libsmdev_optical_disc_get_table_of_contents_scsi(
	          NULL,
	          (libsmdev_internal_handle_t *) handle,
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

	result = libsmdev_optical_disc_get_table_of_contents_scsi(
	          device_file,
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

	/* Clean up
	 */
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
	if( device_file != NULL )
	{
		libcfile_file_free(
		 &device_file,
		 NULL );
	}
	if( handle != NULL )
	{
		libsmdev_handle_free(
		 &handle,
		 NULL );
	}
	return( 0 );
}

#if defined( HAVE_SMDEV_TEST_FUNCTION_HOOK ) && defined( HAVE_SCSI_SG_H )

/* Tests a table of contents function where one of the arrays of the handle is missing
 * Returns 1 if successful or 0 if not
 */
int smdev_test_optical_disc_get_table_of_contents_missing_array(
     int (*get_table_of_contents)(
            libcfile_file_t *device_file,
            libsmdev_internal_handle_t *internal_handle,
            libcerror_error_t **error ),
     int mock_mode,
     libcfile_file_t *device_file,
     libsmdev_handle_t *handle,
     libcdata_array_t **array )
{
	libcdata_array_t *saved_array = NULL;
	libcerror_error_t *error      = NULL;
	int result                    = 0;

	smdev_test_ioctl_mock_mode = mock_mode;

	saved_array = *array;
	*array      = NULL;

	result = get_table_of_contents(
	          device_file,
	          (libsmdev_internal_handle_t *) handle,
	          &error );

	*array = saved_array;

	smdev_test_ioctl_mock_mode = 0;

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

#if defined( HAVE_SMDEV_TEST_MEMORY )

/* Tests a table of contents function with every call of a memory function failing in turn
 * Returns 1 if successful or 0 if not
 */
int smdev_test_optical_disc_get_table_of_contents_failing_memory(
     int (*get_table_of_contents)(
            libcfile_file_t *device_file,
            libsmdev_internal_handle_t *internal_handle,
            libcerror_error_t **error ),
     int mock_mode,
     libcfile_file_t *device_file,
     int *attempts_before_fail )
{
	libcerror_error_t *error  = NULL;
	libsmdev_handle_t *handle = NULL;
	int number_of_tracks      = 0;
	int result                = 0;
	int test_number           = 0;

	smdev_test_ioctl_mock_mode = mock_mode;

	for( test_number = 0;
	     test_number < 64;
	     test_number++ )
	{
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

		*attempts_before_fail = test_number;

		result = get_table_of_contents(
		          device_file,
		          (libsmdev_internal_handle_t *) handle,
		          &error );

		if( *attempts_before_fail != -1 )
		{
			*attempts_before_fail = -1;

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
		 "error",
		 error );
	}
	smdev_test_ioctl_mock_mode = 0;

	/* The last call is made without a failing memory function
	 */
	SMDEV_TEST_ASSERT_NOT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	SMDEV_TEST_ASSERT_IS_NOT_NULL(
	 "handle",
	 handle );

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

	return( 1 );

on_error:
	*attempts_before_fail      = -1;
	smdev_test_ioctl_mock_mode = 0;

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

#endif /* defined( HAVE_SMDEV_TEST_MEMORY ) */

/* Tests the error cases of the table of contents functions with mocked ioctl
 * Returns 1 if successful or 0 if not
 */
int smdev_test_optical_disc_get_table_of_contents_errors(
     void )
{
	libcerror_error_t *error     = NULL;
	libcfile_file_t *device_file = NULL;
	libsmdev_handle_t *handle    = NULL;
	int number_of_tracks         = 0;
	int result                   = 0;

#if defined( HAVE_SMDEV_TEST_MEMORY )
	int number_of_failures       = 0;
	int test_number              = 0;
#endif

	/* Initialize test
	 */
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

	result = libcfile_file_initialize(
	          &device_file,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcfile_file_open(
	          device_file,
	          "/dev/null",
	          LIBCFILE_OPEN_READ,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test IO control failing after the SCSI command returns no table of contents
	 */
	smdev_test_ioctl_mock_mode = 2;

	result = libsmdev_optical_disc_get_table_of_contents(
	          device_file,
	          (libsmdev_internal_handle_t *) handle,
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

	/* Test IO control where the lead out cannot be read, no tracks are kept
	 */
	smdev_test_ioctl_mock_mode = 9;

	result = libsmdev_optical_disc_get_table_of_contents_ioctl(
	          device_file,
	          (libsmdev_internal_handle_t *) handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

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

	/* Test a second READ TOC with a larger buffer failing
	 */
	smdev_test_ioctl_mock_mode = 23;

	result = libsmdev_optical_disc_get_table_of_contents_scsi(
	          device_file,
	          (libsmdev_internal_handle_t *) handle,
	          &error );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test a session number that does not follow the previous session
	 */
	smdev_test_ioctl_mock_mode = 24;

	result = libsmdev_optical_disc_get_table_of_contents_scsi(
	          device_file,
	          (libsmdev_internal_handle_t *) handle,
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

	/* Test clearing the arrays failing when no table of contents was found
	 */
	result = smdev_test_optical_disc_get_table_of_contents_missing_array(
	          &libsmdev_optical_disc_get_table_of_contents_ioctl,
	          8,
	          device_file,
	          handle,
	          &( ( (libsmdev_internal_handle_t *) handle )->tracks_array ) );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = smdev_test_optical_disc_get_table_of_contents_missing_array(
	          &libsmdev_optical_disc_get_table_of_contents_ioctl,
	          8,
	          device_file,
	          handle,
	          &( ( (libsmdev_internal_handle_t *) handle )->sessions_array ) );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = smdev_test_optical_disc_get_table_of_contents_missing_array(
	          &libsmdev_optical_disc_get_table_of_contents_scsi,
	          12,
	          device_file,
	          handle,
	          &( ( (libsmdev_internal_handle_t *) handle )->tracks_array ) );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = smdev_test_optical_disc_get_table_of_contents_missing_array(
	          &libsmdev_optical_disc_get_table_of_contents_scsi,
	          12,
	          device_file,
	          handle,
	          &( ( (libsmdev_internal_handle_t *) handle )->lead_outs_array ) );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = smdev_test_optical_disc_get_table_of_contents_missing_array(
	          &libsmdev_optical_disc_get_table_of_contents_scsi,
	          12,
	          device_file,
	          handle,
	          &( ( (libsmdev_internal_handle_t *) handle )->sessions_array ) );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

#if defined( HAVE_SMDEV_TEST_MEMORY )

	/* Test appending the tracks, lead-outs and sessions with malloc and realloc failing
	 */
	result = smdev_test_optical_disc_get_table_of_contents_failing_memory(
	          &libsmdev_optical_disc_get_table_of_contents_ioctl,
	          1,
	          device_file,
	          &smdev_test_malloc_attempts_before_fail );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = smdev_test_optical_disc_get_table_of_contents_failing_memory(
	          &libsmdev_optical_disc_get_table_of_contents_ioctl,
	          1,
	          device_file,
	          &smdev_test_realloc_attempts_before_fail );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = smdev_test_optical_disc_get_table_of_contents_failing_memory(
	          &libsmdev_optical_disc_get_table_of_contents_scsi,
	          22,
	          device_file,
	          &smdev_test_malloc_attempts_before_fail );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = smdev_test_optical_disc_get_table_of_contents_failing_memory(
	          &libsmdev_optical_disc_get_table_of_contents_scsi,
	          22,
	          device_file,
	          &smdev_test_realloc_attempts_before_fail );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = smdev_test_optical_disc_get_table_of_contents_failing_memory(
	          &libsmdev_optical_disc_get_table_of_contents_scsi,
	          10,
	          device_file,
	          &smdev_test_malloc_attempts_before_fail );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = smdev_test_optical_disc_get_table_of_contents_failing_memory(
	          &libsmdev_optical_disc_get_table_of_contents_scsi,
	          10,
	          device_file,
	          &smdev_test_realloc_attempts_before_fail );

	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

#if defined( OPTIMIZATION_DISABLED )

	/* Test clearing the TOC entry failing
	 */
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

	smdev_test_ioctl_mock_mode = 1;

	smdev_test_memset_attempts_before_fail = 0;

	result = libsmdev_optical_disc_get_table_of_contents_ioctl(
	          device_file,
	          (libsmdev_internal_handle_t *) handle,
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

	/* Test clearing the TOC entry of the lead out failing, after the header and 3 entries
	 * and the memset calls of the appended track and session
	 */
	smdev_test_ioctl_mock_mode = 1;

	smdev_test_ioctl_memset_attempts = 2;
	smdev_test_ioctl_arm_memset      = 4;

	result = libsmdev_optical_disc_get_table_of_contents_ioctl(
	          device_file,
	          (libsmdev_internal_handle_t *) handle,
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

	/* Test clearing the track information data failing, after the READ TOC command
	 */
	smdev_test_ioctl_mock_mode = 22;

	smdev_test_ioctl_memset_attempts = 0;
	smdev_test_ioctl_arm_memset      = 1;

	result = libsmdev_optical_disc_get_table_of_contents_scsi(
	          device_file,
	          (libsmdev_internal_handle_t *) handle,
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

	/* Test clearing the track information data of the trailing track failing,
	 * after the memset call of the last appended track
	 */
	smdev_test_ioctl_mock_mode = 22;

	smdev_test_ioctl_memset_attempts = 1;
	smdev_test_ioctl_arm_memset      = 3;

	result = libsmdev_optical_disc_get_table_of_contents_scsi(
	          device_file,
	          (libsmdev_internal_handle_t *) handle,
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

	/* Test resizing the TOC data failing, libcerror also uses realloc therefore fail
	 * every realloc call in turn, only the one of the TOC data is an error
	 */
	smdev_test_ioctl_mock_mode = 11;

	for( test_number = 0;
	     test_number < 64;
	     test_number++ )
	{
		smdev_test_realloc_attempts_before_fail = test_number;

		result = libsmdev_optical_disc_get_table_of_contents_scsi(
		          device_file,
		          (libsmdev_internal_handle_t *) handle,
		          &error );

		if( smdev_test_realloc_attempts_before_fail != -1 )
		{
			smdev_test_realloc_attempts_before_fail = -1;

			break;
		}
		if( result == -1 )
		{
			SMDEV_TEST_ASSERT_IS_NOT_NULL(
			 "error",
			 error );

			libcerror_error_free(
			 &error );

			number_of_failures++;
		}
		else
		{
			SMDEV_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 0 );

			SMDEV_TEST_ASSERT_IS_NULL(
			 "error",
			 error );
		}
	}
	SMDEV_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	SMDEV_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* The number of realloc calls is 0 if memory functions cannot be replaced
	 */
	if( test_number > 0 )
	{
		SMDEV_TEST_ASSERT_EQUAL_INT(
		 "number_of_failures",
		 number_of_failures,
		 1 );
	}

#endif /* defined( HAVE_SMDEV_TEST_MEMORY ) */

	/* Clean up
	 */
	smdev_test_ioctl_mock_mode = 0;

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

	return( 1 );

on_error:
	smdev_test_ioctl_mock_mode = 0;

#if defined( HAVE_SMDEV_TEST_MEMORY )
	smdev_test_ioctl_arm_memset             = 0;
	smdev_test_memset_attempts_before_fail  = -1;
	smdev_test_realloc_attempts_before_fail = -1;
#endif

	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( device_file != NULL )
	{
		libcfile_file_free(
		 &device_file,
		 NULL );
	}
	if( handle != NULL )
	{
		libsmdev_handle_free(
		 &handle,
		 NULL );
	}
	return( 0 );
}

#endif /* defined( HAVE_SMDEV_TEST_FUNCTION_HOOK ) && defined( HAVE_SCSI_SG_H ) */

#endif /* defined( HAVE_LINUX_CDROM_H ) */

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

#if defined( HAVE_LINUX_CDROM_H )

	SMDEV_TEST_RUN(
	 "libsmdev_optical_disc_get_table_of_contents",
	 smdev_test_optical_disc_get_table_of_contents );

	SMDEV_TEST_RUN(
	 "libsmdev_optical_disc_get_table_of_contents_ioctl",
	 smdev_test_optical_disc_get_table_of_contents_ioctl );

	SMDEV_TEST_RUN(
	 "libsmdev_optical_disc_get_table_of_contents_scsi",
	 smdev_test_optical_disc_get_table_of_contents_scsi );

#if defined( HAVE_SMDEV_TEST_FUNCTION_HOOK ) && defined( HAVE_SCSI_SG_H )

	SMDEV_TEST_RUN(
	 "libsmdev_optical_disc_get_table_of_contents errors",
	 smdev_test_optical_disc_get_table_of_contents_errors );

#endif /* defined( HAVE_SMDEV_TEST_FUNCTION_HOOK ) && defined( HAVE_SCSI_SG_H ) */
#endif /* defined( HAVE_LINUX_CDROM_H ) */

#endif /* defined( __GNUC__ ) && !defined( LIBSMDEV_DLL_IMPORT ) */

	return( EXIT_SUCCESS );

#if defined( __GNUC__ ) && !defined( LIBSMDEV_DLL_IMPORT )
#if defined( HAVE_LINUX_CDROM_H )

on_error:
	return( EXIT_FAILURE );

#endif /* defined( HAVE_LINUX_CDROM_H ) */
#endif /* defined( __GNUC__ ) && !defined( LIBSMDEV_DLL_IMPORT ) */
}

