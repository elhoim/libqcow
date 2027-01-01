/*
 * Tools mount_fuse type test program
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
#include <byte_stream.h>
#include <file_stream.h>
#include <memory.h>
#include <narrow_string.h>
#include <system_string.h>
#include <types.h>

#if defined( HAVE_ERRNO_H ) || defined( WINAPI )
#include <errno.h>
#endif

#if defined( HAVE_FCNTL_H ) || defined( WINAPI )
#include <fcntl.h>
#endif

#if defined( HAVE_STDLIB_H ) || defined( WINAPI )
#include <stdlib.h>
#endif

#include "qcow_test_libcerror.h"
#include "qcow_test_macros.h"
#include "qcow_test_memory.h"
#include "qcow_test_unused.h"

#include "../qcowtools/mount_fuse.h"
#include "../qcowtools/mount_handle.h"

#if ( defined( HAVE_LIBFUSE ) || defined( HAVE_LIBFUSE3 ) || defined( HAVE_LIBOSXFUSE ) ) && !( defined( __APPLE__ ) && defined( FUSE_DARWIN_ENABLE_EXTENSIONS ) && FUSE_DARWIN_ENABLE_EXTENSIONS == 1 )
#define HAVE_QCOW_TEST_MOUNT_FUSE	1
#endif

/* The mount handle used by the mount_fuse functions
 */
mount_handle_t *qcowmount_mount_handle = NULL;

#if defined( HAVE_QCOW_TEST_MOUNT_FUSE )

/* The names of the directory entries passed to the filler function
 */
char qcow_test_tools_mount_fuse_names[ 256 ];

/* The number of calls of the filler function before it fails, or -1 to not fail
 */
int qcow_test_tools_mount_fuse_filler_attempts_before_fail = -1;

/* Directory entry filler function
 * Returns 0 if successful or 1 if the buffer is full
 */
#if defined( HAVE_LIBFUSE3 )
int qcow_test_tools_mount_fuse_filler(
     void *buffer QCOW_TEST_ATTRIBUTE_UNUSED,
     const char *name,
     const mount_fuse_stat_t *stat_info QCOW_TEST_ATTRIBUTE_UNUSED,
     off_t offset QCOW_TEST_ATTRIBUTE_UNUSED,
     enum fuse_fill_dir_flags flags QCOW_TEST_ATTRIBUTE_UNUSED )
#else
int qcow_test_tools_mount_fuse_filler(
     void *buffer QCOW_TEST_ATTRIBUTE_UNUSED,
     const char *name,
     const mount_fuse_stat_t *stat_info QCOW_TEST_ATTRIBUTE_UNUSED,
     off_t offset QCOW_TEST_ATTRIBUTE_UNUSED )
#endif
{
	size_t name_length  = 0;
	size_t names_length = 0;

	QCOW_TEST_UNREFERENCED_PARAMETER( buffer )
	QCOW_TEST_UNREFERENCED_PARAMETER( stat_info )
	QCOW_TEST_UNREFERENCED_PARAMETER( offset )

#if defined( HAVE_LIBFUSE3 )
	QCOW_TEST_UNREFERENCED_PARAMETER( flags )
#endif

	if( qcow_test_tools_mount_fuse_filler_attempts_before_fail == 0 )
	{
		qcow_test_tools_mount_fuse_filler_attempts_before_fail = -1;

		return( 1 );
	}
	else if( qcow_test_tools_mount_fuse_filler_attempts_before_fail > 0 )
	{
		qcow_test_tools_mount_fuse_filler_attempts_before_fail--;
	}
	name_length  = narrow_string_length(
	                name );
	names_length = narrow_string_length(
	                qcow_test_tools_mount_fuse_names );

	if( ( names_length + name_length + 2 ) <= 256 )
	{
		if( memory_copy(
		     &( qcow_test_tools_mount_fuse_names[ names_length ] ),
		     name,
		     name_length ) == NULL )
		{
			return( 1 );
		}
		qcow_test_tools_mount_fuse_names[ names_length + name_length ]     = ';';
		qcow_test_tools_mount_fuse_names[ names_length + name_length + 1 ] = 0;
	}
	return( 0 );
}

/* Calls mount_fuse_getattr
 * Returns the result of mount_fuse_getattr
 */
int qcow_test_tools_mount_fuse_call_getattr(
     const char *path,
     mount_fuse_stat_t *stat_info )
{
#if defined( HAVE_LIBFUSE3 )
	return( mount_fuse_getattr(
	         path,
	         stat_info,
	         NULL ) );
#else
	return( mount_fuse_getattr(
	         path,
	         stat_info ) );
#endif
}

/* Calls mount_fuse_readdir
 * Returns the result of mount_fuse_readdir
 */
int qcow_test_tools_mount_fuse_call_readdir(
     const char *path,
     struct fuse_file_info *file_info )
{
	uint8_t buffer[ 1 ];

	qcow_test_tools_mount_fuse_names[ 0 ] = 0;

#if defined( HAVE_LIBFUSE3 )
	return( mount_fuse_readdir(
	         path,
	         buffer,
	         &qcow_test_tools_mount_fuse_filler,
	         0,
	         file_info,
	         (enum fuse_readdir_flags) 0 ) );
#else
	return( mount_fuse_readdir(
	         path,
	         buffer,
	         &qcow_test_tools_mount_fuse_filler,
	         0,
	         file_info ) );
#endif
}

/* Writes a synthetic QCOW v2 image file with a single cluster of 'A' values
 * Returns 1 if successful or -1 on error
 */
int qcow_test_tools_mount_fuse_write_image(
     const char *filename,
     uint64_t media_size )
{
	uint8_t image_data[ 2048 ];

	FILE *file_stream  = NULL;
	size_t write_count = 0;

	if( memory_set(
	     image_data,
	     0,
	     2048 ) == NULL )
	{
		return( -1 );
	}
	byte_stream_copy_from_uint32_big_endian(
	 &( image_data[ 0 ] ),
	 0x514649fbUL );
	byte_stream_copy_from_uint32_big_endian(
	 &( image_data[ 4 ] ),
	 2 );
	byte_stream_copy_from_uint32_big_endian(
	 &( image_data[ 20 ] ),
	 9 );
	byte_stream_copy_from_uint64_big_endian(
	 &( image_data[ 24 ] ),
	 media_size );
	byte_stream_copy_from_uint32_big_endian(
	 &( image_data[ 36 ] ),
	 1 );
	byte_stream_copy_from_uint64_big_endian(
	 &( image_data[ 40 ] ),
	 (uint64_t) 512 );
	byte_stream_copy_from_uint64_big_endian(
	 &( image_data[ 512 ] ),
	 (uint64_t) 1024 );
	byte_stream_copy_from_uint64_big_endian(
	 &( image_data[ 1024 ] ),
	 (uint64_t) 1536 );

	if( memory_set(
	     &( image_data[ 1536 ] ),
	     'A',
	     512 ) == NULL )
	{
		return( -1 );
	}
	file_stream = file_stream_open(
	               filename,
	               FILE_STREAM_BINARY_OPEN_WRITE );

	if( file_stream == NULL )
	{
		return( -1 );
	}
	write_count = file_stream_write(
	               file_stream,
	               image_data,
	               2048 );

	if( file_stream_close(
	     file_stream ) != 0 )
	{
		return( -1 );
	}
	if( write_count != 2048 )
	{
		return( -1 );
	}
	return( 1 );
}

/* Creates the mount handle and opens an image
 * Returns 1 if successful or 0 if not
 */
int qcow_test_tools_mount_fuse_open_mount_handle(
     uint64_t media_size )
{
	libcerror_error_t *error = NULL;

	if( qcow_test_tools_mount_fuse_write_image(
	     "qcow_test_tools_mount_fuse.qcow2",
	     media_size ) != 1 )
	{
		return( 0 );
	}
	if( mount_handle_initialize(
	     &qcowmount_mount_handle,
	     &error ) != 1 )
	{
		goto on_error;
	}
	if( mount_handle_set_path_prefix(
	     qcowmount_mount_handle,
	     _SYSTEM_STRING( "/qcow" ),
	     6,
	     &error ) != 1 )
	{
		goto on_error;
	}
	if( mount_handle_open(
	     qcowmount_mount_handle,
	     _SYSTEM_STRING( "qcow_test_tools_mount_fuse.qcow2" ),
	     &error ) != 1 )
	{
		goto on_error;
	}
	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( qcowmount_mount_handle != NULL )
	{
		mount_handle_free(
		 &qcowmount_mount_handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the mount_fuse_set_stat_info and mount_fuse_filldir functions
 * Returns 1 if successful or 0 if not
 */
int qcow_test_tools_mount_fuse_set_stat_info(
     void )
{
	mount_fuse_stat_t stat_info;

	uint8_t buffer[ 1 ];

	libcerror_error_t *error = NULL;
	int result               = 0;

	result = mount_fuse_set_stat_info(
	          &stat_info,
	          1024,
	          0x8124,
	          1000000000,
	          2000000000,
	          3000000000LL,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_EQUAL_UINT64(
	 "stat_info.st_size",
	 (uint64_t) stat_info.st_size,
	 (uint64_t) 1024 );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "stat_info.st_mode",
	 (int) stat_info.st_mode,
	 0x8124 );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "stat_info.st_nlink",
	 (int) stat_info.st_nlink,
	 1 );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "stat_info.st_atime",
	 (int) stat_info.st_atime,
	 1 );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "stat_info.st_ctime",
	 (int) stat_info.st_ctime,
	 2 );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "stat_info.st_mtime",
	 (int) stat_info.st_mtime,
	 3 );

	result = mount_fuse_set_stat_info(
	          &stat_info,
	          0,
	          0x416d,
	          0,
	          0,
	          0,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "stat_info.st_nlink",
	 (int) stat_info.st_nlink,
	 2 );

	/* Test error cases
	 */
	result = mount_fuse_set_stat_info(
	          NULL,
	          0,
	          0,
	          0,
	          0,
	          0,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = mount_fuse_set_stat_info(
	          &stat_info,
	          (size64_t) INT64_MAX + 1,
	          0,
	          0,
	          0,
	          0,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = mount_fuse_filldir(
	          buffer,
	          NULL,
	          ".",
	          &stat_info,
	          NULL,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	qcow_test_tools_mount_fuse_filler_attempts_before_fail = 0;

	result = mount_fuse_filldir(
	          buffer,
	          &qcow_test_tools_mount_fuse_filler,
	          ".",
	          &stat_info,
	          NULL,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

#if defined( HAVE_QCOW_TEST_MEMORY ) && defined( OPTIMIZATION_DISABLED )

	qcow_test_memset_attempts_before_fail = 0;

	result = mount_fuse_filldir(
	          buffer,
	          &qcow_test_tools_mount_fuse_filler,
	          ".",
	          &stat_info,
	          NULL,
	          &error );

	if( qcow_test_memset_attempts_before_fail != -1 )
	{
		qcow_test_memset_attempts_before_fail = -1;
	}
	else
	{
		QCOW_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		QCOW_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );
	}
#endif /* defined( HAVE_QCOW_TEST_MEMORY ) && defined( OPTIMIZATION_DISABLED ) */

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Tests the mount_fuse_filldir function with a file entry without a file system
 * Returns 1 if successful or 0 if not
 */
int qcow_test_tools_mount_fuse_filldir_missing_file_system(
     void )
{
	mount_fuse_stat_t stat_info;

	uint8_t buffer[ 1 ];

	libcerror_error_t *error         = NULL;
	mount_file_entry_t *file_entry   = NULL;
	mount_file_system_t *file_system = NULL;
	int result                       = 0;

	result = mount_file_system_initialize(
	          &file_system,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = mount_file_entry_initialize(
	          &file_entry,
	          file_system,
	          _SYSTEM_STRING( "" ),
	          0,
	          NULL,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	file_entry->file_system = NULL;

	result = mount_fuse_filldir(
	          buffer,
	          &qcow_test_tools_mount_fuse_filler,
	          ".",
	          &stat_info,
	          file_entry,
	          &error );

	file_entry->file_system = file_system;

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = mount_file_entry_free(
	          &file_entry,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = mount_file_system_free(
	          &file_system,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file_entry != NULL )
	{
		mount_file_entry_free(
		 &file_entry,
		 NULL );
	}
	if( file_system != NULL )
	{
		mount_file_system_free(
		 &file_system,
		 NULL );
	}
	return( 0 );
}

/* Tests the mount_fuse file and directory functions
 * Returns 1 if successful or 0 if not
 */
int qcow_test_tools_mount_fuse_operations(
     void )
{
	struct fuse_file_info file_info;
	mount_fuse_stat_t stat_info;

	char buffer[ 16 ];

	int result = 0;

	if( memory_set(
	     &file_info,
	     0,
	     sizeof( struct fuse_file_info ) ) == NULL )
	{
		goto on_error;
	}
	result = qcow_test_tools_mount_fuse_open_mount_handle(
	          512 );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test getattr
	 */
	result = qcow_test_tools_mount_fuse_call_getattr(
	          "/",
	          &stat_info );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "stat_info.st_nlink",
	 (int) stat_info.st_nlink,
	 2 );

	result = qcow_test_tools_mount_fuse_call_getattr(
	          "/qcow1",
	          &stat_info );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	QCOW_TEST_ASSERT_EQUAL_UINT64(
	 "stat_info.st_size",
	 (uint64_t) stat_info.st_size,
	 (uint64_t) 512 );

	result = qcow_test_tools_mount_fuse_call_getattr(
	          "/qcow9",
	          &stat_info );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -ENOENT );

	result = qcow_test_tools_mount_fuse_call_getattr(
	          "",
	          &stat_info );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -ENOENT );

	result = qcow_test_tools_mount_fuse_call_getattr(
	          NULL,
	          &stat_info );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	result = qcow_test_tools_mount_fuse_call_getattr(
	          "/",
	          NULL );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	/* Test open, read and release
	 */
	result = mount_fuse_open(
	          NULL,
	          &file_info );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	result = mount_fuse_open(
	          "/qcow1",
	          NULL );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	file_info.flags = O_WRONLY;

	result = mount_fuse_open(
	          "/qcow1",
	          &file_info );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EACCES );

	file_info.flags = O_RDONLY;

	result = mount_fuse_open(
	          "/qcow9",
	          &file_info );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -ENOENT );

	result = mount_fuse_read(
	          "/qcow1",
	          buffer,
	          16,
	          0,
	          &file_info );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	result = mount_fuse_open(
	          "/qcow1",
	          &file_info );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = mount_fuse_open(
	          "/qcow1",
	          &file_info );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	result = mount_fuse_read(
	          "/qcow1",
	          buffer,
	          16,
	          504,
	          &file_info );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 8 );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "buffer[ 7 ]",
	 (int) buffer[ 7 ],
	 (int) 'A' );

	result = mount_fuse_read(
	          NULL,
	          buffer,
	          16,
	          0,
	          &file_info );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	result = mount_fuse_read(
	          "/qcow1",
	          buffer,
	          (size_t) INT_MAX + 1,
	          0,
	          &file_info );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	result = mount_fuse_read(
	          "/qcow1",
	          buffer,
	          16,
	          0,
	          NULL );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	result = mount_fuse_read(
	          "/qcow1",
	          buffer,
	          16,
	          -1,
	          &file_info );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EIO );

	result = mount_fuse_release(
	          NULL,
	          &file_info );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	result = mount_fuse_release(
	          "/qcow1",
	          NULL );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	result = mount_fuse_release(
	          "/qcow1",
	          &file_info );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	QCOW_TEST_ASSERT_EQUAL_UINT64(
	 "file_info.fh",
	 (uint64_t) file_info.fh,
	 (uint64_t) 0 );

	/* Test opendir, readdir and releasedir
	 */
	result = mount_fuse_opendir(
	          NULL,
	          &file_info );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	result = mount_fuse_opendir(
	          "/",
	          NULL );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	result = mount_fuse_opendir(
	          "/qcow9",
	          &file_info );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -ENOENT );

	result = qcow_test_tools_mount_fuse_call_readdir(
	          "/",
	          &file_info );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	result = mount_fuse_opendir(
	          "/",
	          &file_info );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = mount_fuse_opendir(
	          "/",
	          &file_info );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	result = qcow_test_tools_mount_fuse_call_readdir(
	          "/",
	          &file_info );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = narrow_string_compare(
	          qcow_test_tools_mount_fuse_names,
	          ".;..;qcow1;",
	          12 );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = qcow_test_tools_mount_fuse_call_readdir(
	          NULL,
	          &file_info );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	result = qcow_test_tools_mount_fuse_call_readdir(
	          "/",
	          NULL );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	/* The filler fails for the self, parent and sub directory entry
	 */
	qcow_test_tools_mount_fuse_filler_attempts_before_fail = 0;

	result = qcow_test_tools_mount_fuse_call_readdir(
	          "/",
	          &file_info );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EIO );

	qcow_test_tools_mount_fuse_filler_attempts_before_fail = 1;

	result = qcow_test_tools_mount_fuse_call_readdir(
	          "/",
	          &file_info );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EIO );

	qcow_test_tools_mount_fuse_filler_attempts_before_fail = 2;

	result = qcow_test_tools_mount_fuse_call_readdir(
	          "/",
	          &file_info );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EIO );

	result = mount_fuse_releasedir(
	          NULL,
	          &file_info );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	result = mount_fuse_releasedir(
	          "/",
	          NULL );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	result = mount_fuse_releasedir(
	          "/",
	          &file_info );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	QCOW_TEST_ASSERT_EQUAL_UINT64(
	 "file_info.fh",
	 (uint64_t) file_info.fh,
	 (uint64_t) 0 );

	mount_fuse_destroy(
	 NULL );

	QCOW_TEST_ASSERT_IS_NULL(
	 "qcowmount_mount_handle",
	 qcowmount_mount_handle );

	/* A media size that does not fit in the stat info
	 */
	result = qcow_test_tools_mount_fuse_open_mount_handle(
	          (uint64_t) INT64_MAX + 1 );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = qcow_test_tools_mount_fuse_call_getattr(
	          "/qcow1",
	          &stat_info );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EIO );

	result = mount_fuse_opendir(
	          "/",
	          &file_info );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = qcow_test_tools_mount_fuse_call_readdir(
	          "/",
	          &file_info );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EIO );

	result = mount_fuse_releasedir(
	          "/",
	          &file_info );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	mount_fuse_destroy(
	 NULL );

	remove(
	 "qcow_test_tools_mount_fuse.qcow2" );

	return( 1 );

on_error:
	if( qcowmount_mount_handle != NULL )
	{
		mount_handle_close(
		 qcowmount_mount_handle,
		 NULL );
		mount_handle_free(
		 &qcowmount_mount_handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the mount_fuse functions with an invalid file system
 * Returns 1 if successful or 0 if not
 */
int qcow_test_tools_mount_fuse_invalid_file_system(
     void )
{
	struct fuse_file_info file_info;
	mount_fuse_stat_t stat_info;

	libcdata_array_t *files_array   = NULL;
	libcerror_error_t *error        = NULL;
	libqcow_file_t *mounted_file    = NULL;
	libqcow_file_t *qcow_file       = NULL;
	system_character_t *path_prefix = NULL;
	size_t path_prefix_size         = 0;
	int result                      = 0;

	if( memory_set(
	     &file_info,
	     0,
	     sizeof( struct fuse_file_info ) ) == NULL )
	{
		goto on_error;
	}
	result = qcow_test_tools_mount_fuse_open_mount_handle(
	          512 );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* A path that does not refer to a file
	 */
	result = qcow_test_tools_mount_fuse_call_getattr(
	          "/bogus",
	          &stat_info );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -ENOENT );

	result = mount_fuse_opendir(
	          "/",
	          &file_info );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* The number of sub file entries cannot be determined
	 */
	files_array                                      = qcowmount_mount_handle->file_system->files_array;
	qcowmount_mount_handle->file_system->files_array = NULL;

	result = qcow_test_tools_mount_fuse_call_readdir(
	          "/",
	          &file_info );

	qcowmount_mount_handle->file_system->files_array = files_array;

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EIO );

	/* A path prefix that is too long for the sub file entry path
	 */
	path_prefix                                      = qcowmount_mount_handle->file_system->path_prefix;
	path_prefix_size                                 = qcowmount_mount_handle->file_system->path_prefix_size;
	qcowmount_mount_handle->file_system->path_prefix = NULL;

	result = mount_file_system_set_path_prefix(
	          qcowmount_mount_handle->file_system,
	          _SYSTEM_STRING( "/a_path_prefix_that_is_too_long_for_a_path" ),
	          42,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = qcow_test_tools_mount_fuse_call_readdir(
	          "/",
	          &file_info );

	memory_free(
	 qcowmount_mount_handle->file_system->path_prefix );

	qcowmount_mount_handle->file_system->path_prefix      = path_prefix;
	qcowmount_mount_handle->file_system->path_prefix_size = path_prefix_size;

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EIO );

	/* A file that is not open has no size
	 */
	result = libqcow_file_initialize(
	          &qcow_file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = mount_file_system_append_file(
	          qcowmount_mount_handle->file_system,
	          qcow_file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	mounted_file = qcow_file;
	qcow_file    = NULL;

	result = qcow_test_tools_mount_fuse_call_getattr(
	          "/qcow2",
	          &stat_info );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EIO );

	result = qcow_test_tools_mount_fuse_call_readdir(
	          "/",
	          &file_info );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EIO );

	result = mount_fuse_releasedir(
	          "/",
	          &file_info );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = libqcow_file_open(
	          mounted_file,
	          "qcow_test_tools_mount_fuse.qcow2",
	          LIBQCOW_OPEN_READ,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test mount_fuse_destroy with a file system without a files array
	 */
	qcowmount_mount_handle->file_system->files_array = NULL;

	mount_fuse_destroy(
	 NULL );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "qcowmount_mount_handle",
	 qcowmount_mount_handle );

	qcowmount_mount_handle->file_system->files_array = files_array;

	mount_fuse_destroy(
	 NULL );

	QCOW_TEST_ASSERT_IS_NULL(
	 "qcowmount_mount_handle",
	 qcowmount_mount_handle );

	remove(
	 "qcow_test_tools_mount_fuse.qcow2" );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( qcow_file != NULL )
	{
		libqcow_file_free(
		 &qcow_file,
		 NULL );
	}
	if( qcowmount_mount_handle != NULL )
	{
		mount_handle_close(
		 qcowmount_mount_handle,
		 NULL );
		mount_handle_free(
		 &qcowmount_mount_handle,
		 NULL );
	}
	return( 0 );
}

#if defined( HAVE_QCOW_TEST_MEMORY ) && defined( OPTIMIZATION_DISABLED )

/* Tests the mount_fuse functions with failing memory functions
 * Returns 1 if successful or 0 if not
 */
int qcow_test_tools_mount_fuse_failing_memory_functions(
     void )
{
	struct fuse_file_info file_info;
	struct fuse_file_info sub_file_info;
	mount_fuse_stat_t stat_info;

	int *attempts_before_fail = NULL;
	int function_index        = 0;
	int operation_index       = 0;
	int result                = 0;
	int test_number           = 0;

	if( memory_set(
	     &file_info,
	     0,
	     sizeof( struct fuse_file_info ) ) == NULL )
	{
		goto on_error;
	}
	if( memory_set(
	     &sub_file_info,
	     0,
	     sizeof( struct fuse_file_info ) ) == NULL )
	{
		goto on_error;
	}
	result = qcow_test_tools_mount_fuse_open_mount_handle(
	          512 );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = mount_fuse_opendir(
	          "/",
	          &file_info );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = mount_fuse_opendir(
	          "/qcow1",
	          &sub_file_info );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	for( operation_index = 0;
	     operation_index < 3;
	     operation_index++ )
	{
		for( function_index = 0;
		     function_index < 3;
		     function_index++ )
		{
			if( function_index == 0 )
			{
				attempts_before_fail = &qcow_test_malloc_attempts_before_fail;
			}
			else if( function_index == 1 )
			{
				attempts_before_fail = &qcow_test_memset_attempts_before_fail;
			}
			else
			{
				attempts_before_fail = &qcow_test_memcpy_attempts_before_fail;
			}
			/* Fail every call of the memory function in turn until it is not called again
			 */
			for( test_number = 0;
			     test_number < 64;
			     test_number++ )
			{
				/* Some error values are taken from errno, which the C library sets
				 * when a memory allocation fails
				 */
				errno                 = ENOMEM;
				*attempts_before_fail = test_number;

				if( operation_index == 0 )
				{
					result = qcow_test_tools_mount_fuse_call_getattr(
					          "/qcow1",
					          &stat_info );
				}
				else if( operation_index == 1 )
				{
					result = qcow_test_tools_mount_fuse_call_readdir(
					          "/",
					          &file_info );
				}
				else
				{
					/* A directory handle of a file, which has a parent directory
					 */
					result = qcow_test_tools_mount_fuse_call_readdir(
					          "/qcow1",
					          &sub_file_info );
				}
				if( *attempts_before_fail != -1 )
				{
					*attempts_before_fail = -1;

					QCOW_TEST_ASSERT_EQUAL_INT(
					 "result",
					 result,
					 0 );

					test_number = 64;
				}
				else
				{
					QCOW_TEST_ASSERT_NOT_EQUAL_INT(
					 "result",
					 result,
					 0 );
				}
			}
		}
	}
	result = mount_fuse_releasedir(
	          "/qcow1",
	          &sub_file_info );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = mount_fuse_releasedir(
	          "/",
	          &file_info );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	mount_fuse_destroy(
	 NULL );

	remove(
	 "qcow_test_tools_mount_fuse.qcow2" );

	return( 1 );

on_error:
	qcow_test_malloc_attempts_before_fail = -1;
	qcow_test_memcpy_attempts_before_fail = -1;
	qcow_test_memset_attempts_before_fail = -1;

	if( qcowmount_mount_handle != NULL )
	{
		mount_handle_close(
		 qcowmount_mount_handle,
		 NULL );
		mount_handle_free(
		 &qcowmount_mount_handle,
		 NULL );
	}
	return( 0 );
}

#endif /* defined( HAVE_QCOW_TEST_MEMORY ) && defined( OPTIMIZATION_DISABLED ) */

#endif /* defined( HAVE_QCOW_TEST_MOUNT_FUSE ) */

/* The main program
 */
#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
int wmain(
     int argc QCOW_TEST_ATTRIBUTE_UNUSED,
     wchar_t * const argv[] QCOW_TEST_ATTRIBUTE_UNUSED )
#else
int main(
     int argc QCOW_TEST_ATTRIBUTE_UNUSED,
     char * const argv[] QCOW_TEST_ATTRIBUTE_UNUSED )
#endif
{
	QCOW_TEST_UNREFERENCED_PARAMETER( argc )
	QCOW_TEST_UNREFERENCED_PARAMETER( argv )

#if defined( HAVE_QCOW_TEST_MOUNT_FUSE )

	QCOW_TEST_RUN(
	 "mount_fuse_set_stat_info",
	 qcow_test_tools_mount_fuse_set_stat_info );

	QCOW_TEST_RUN(
	 "mount_fuse_filldir_missing_file_system",
	 qcow_test_tools_mount_fuse_filldir_missing_file_system );

	QCOW_TEST_RUN(
	 "mount_fuse_operations",
	 qcow_test_tools_mount_fuse_operations );

	QCOW_TEST_RUN(
	 "mount_fuse_invalid_file_system",
	 qcow_test_tools_mount_fuse_invalid_file_system );

#if defined( HAVE_QCOW_TEST_MEMORY ) && defined( OPTIMIZATION_DISABLED )

	QCOW_TEST_RUN(
	 "mount_fuse_failing_memory_functions",
	 qcow_test_tools_mount_fuse_failing_memory_functions );

#endif /* defined( HAVE_QCOW_TEST_MEMORY ) && defined( OPTIMIZATION_DISABLED ) */

#endif /* defined( HAVE_QCOW_TEST_MOUNT_FUSE ) */

	return( EXIT_SUCCESS );

#if defined( HAVE_QCOW_TEST_MOUNT_FUSE )

on_error:
	return( EXIT_FAILURE );

#endif
}

