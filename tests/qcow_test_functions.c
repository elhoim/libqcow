/*
 * Functions for testing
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

#if defined( HAVE_UNISTD_H )
#include <unistd.h>
#endif

#include "qcow_test_functions.h"
#include "qcow_test_libbfio.h"
#include "qcow_test_libcerror.h"
#include "qcow_test_libclocale.h"
#include "qcow_test_libuna.h"
#include "qcow_test_unused.h"

/* Retrieves source as a narrow string
 * Returns 1 if successful or -1 on error
 */
int qcow_test_get_narrow_source(
     const system_character_t *source,
     char *narrow_string,
     size_t narrow_string_size,
     libcerror_error_t **error )
{
	static char *function     = "qcow_test_get_narrow_source";
	size_t narrow_source_size = 0;
	size_t source_length      = 0;

#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
	int result                = 0;
#endif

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
	if( narrow_string == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid narrow string.",
		 function );

		return( -1 );
	}
	if( narrow_string_size > (size_t) SSIZE_MAX )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid narrow string size value exceeds maximum.",
		 function );

		return( -1 );
	}
	source_length = system_string_length(
	                 source );

	if( source_length > (size_t) ( SSIZE_MAX - 1 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid source length value out of bounds.",
		 function );

		return( -1 );
	}
#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
	if( libclocale_codepage == 0 )
	{
#if SIZEOF_WCHAR_T == 4
		result = libuna_utf8_string_size_from_utf32(
		          (libuna_utf32_character_t *) source,
		          source_length + 1,
		          &narrow_source_size,
		          error );
#elif SIZEOF_WCHAR_T == 2
		result = libuna_utf8_string_size_from_utf16(
		          (libuna_utf16_character_t *) source,
		          source_length + 1,
		          &narrow_source_size,
		          error );
#endif
	}
	else
	{
#if SIZEOF_WCHAR_T == 4
		result = libuna_byte_stream_size_from_utf32(
		          (libuna_utf32_character_t *) source,
		          source_length + 1,
		          libclocale_codepage,
		          &narrow_source_size,
		          error );
#elif SIZEOF_WCHAR_T == 2
		result = libuna_byte_stream_size_from_utf16(
		          (libuna_utf16_character_t *) source,
		          source_length + 1,
		          libclocale_codepage,
		          &narrow_source_size,
		          error );
#endif
	}
	if( result != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_CONVERSION,
		 LIBCERROR_CONVERSION_ERROR_GENERIC,
		 "%s: unable to determine narrow string size.",
		 function );

		return( -1 );
	}
#else
	narrow_source_size = source_length + 1;

#endif /* defined( HAVE_WIDE_SYSTEM_CHARACTER ) */

	if( narrow_string_size < narrow_source_size )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_TOO_SMALL,
		 "%s: narrow string too small.",
		 function );

		return( -1 );
	}
#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
	if( libclocale_codepage == 0 )
	{
#if SIZEOF_WCHAR_T == 4
		result = libuna_utf8_string_copy_from_utf32(
		          (libuna_utf8_character_t *) narrow_string,
		          narrow_string_size,
		          (libuna_utf32_character_t *) source,
		          source_length + 1,
		          error );
#elif SIZEOF_WCHAR_T == 2
		result = libuna_utf8_string_copy_from_utf16(
		          (libuna_utf8_character_t *) narrow_string,
		          narrow_string_size,
		          (libuna_utf16_character_t *) source,
		          source_length + 1,
		          error );
#endif
	}
	else
	{
#if SIZEOF_WCHAR_T == 4
		result = libuna_byte_stream_copy_from_utf32(
		          (uint8_t *) narrow_string,
		          narrow_string_size,
		          libclocale_codepage,
		          (libuna_utf32_character_t *) source,
		          source_length + 1,
		          error );
#elif SIZEOF_WCHAR_T == 2
		result = libuna_byte_stream_copy_from_utf16(
		          (uint8_t *) narrow_string,
		          narrow_string_size,
		          libclocale_codepage,
		          (libuna_utf16_character_t *) source,
		          source_length + 1,
		          error );
#endif
	}
	if( result != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_CONVERSION,
		 LIBCERROR_CONVERSION_ERROR_GENERIC,
		 "%s: unable to set narrow string.",
		 function );

		return( -1 );
	}
#else
	if( system_string_copy(
	     narrow_string,
	     source,
	     source_length ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
		 "%s: unable to set narrow string.",
		 function );

		return( -1 );
	}
	narrow_string[ source_length ] = 0;

#endif /* defined( HAVE_WIDE_SYSTEM_CHARACTER ) */

	return( 1 );
}

#if defined( HAVE_WIDE_CHARACTER_TYPE )

/* Retrieves source as a wide string
 * Returns 1 if successful or -1 on error
 */
int qcow_test_get_wide_source(
     const system_character_t *source,
     wchar_t *wide_string,
     size_t wide_string_size,
     libcerror_error_t **error )
{
	static char *function   = "qcow_test_get_wide_source";
	size_t wide_source_size = 0;
	size_t source_length    = 0;

#if !defined( HAVE_WIDE_SYSTEM_CHARACTER )
	int result              = 0;
#endif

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
	if( wide_string == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid wide string.",
		 function );

		return( -1 );
	}
	if( wide_string_size > (size_t) SSIZE_MAX )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid wide string size value exceeds maximum.",
		 function );

		return( -1 );
	}
	source_length = system_string_length(
	                 source );

	if( source_length > (size_t) ( SSIZE_MAX - 1 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid source length value out of bounds.",
		 function );

		return( -1 );
	}
#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
	wide_source_size = source_length + 1;
#else
	if( libclocale_codepage == 0 )
	{
#if SIZEOF_WCHAR_T == 4
		result = libuna_utf32_string_size_from_utf8(
		          (libuna_utf8_character_t *) source,
		          source_length + 1,
		          &wide_source_size,
		          error );
#elif SIZEOF_WCHAR_T == 2
		result = libuna_utf16_string_size_from_utf8(
		          (libuna_utf8_character_t *) source,
		          source_length + 1,
		          &wide_source_size,
		          error );
#endif
	}
	else
	{
#if SIZEOF_WCHAR_T == 4
		result = libuna_utf32_string_size_from_byte_stream(
		          (uint8_t *) source,
		          source_length + 1,
		          libclocale_codepage,
		          &wide_source_size,
		          error );
#elif SIZEOF_WCHAR_T == 2
		result = libuna_utf16_string_size_from_byte_stream(
		          (uint8_t *) source,
		          source_length + 1,
		          libclocale_codepage,
		          &wide_source_size,
		          error );
#endif
	}
	if( result != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_CONVERSION,
		 LIBCERROR_CONVERSION_ERROR_GENERIC,
		 "%s: unable to determine wide string size.",
		 function );

		return( -1 );
	}
#endif /* defined( HAVE_WIDE_SYSTEM_CHARACTER ) */

	if( wide_string_size < wide_source_size )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_TOO_SMALL,
		 "%s: wide string too small.",
		 function );

		return( -1 );
	}
#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
	if( system_string_copy(
	     wide_string,
	     source,
	     source_length ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
		 "%s: unable to set wide string.",
		 function );

		return( -1 );
	}
	wide_string[ source_length ] = 0;
#else
	if( libclocale_codepage == 0 )
	{
#if SIZEOF_WCHAR_T == 4
		result = libuna_utf32_string_copy_from_utf8(
		          (libuna_utf32_character_t *) wide_string,
		          wide_string_size,
		          (uint8_t *) source,
		          source_length + 1,
		          error );
#elif SIZEOF_WCHAR_T == 2
		result = libuna_utf16_string_copy_from_utf8(
		          (libuna_utf16_character_t *) wide_string,
		          wide_string_size,
		          (uint8_t *) source,
		          source_length + 1,
		          error );
#endif
	}
	else
	{
#if SIZEOF_WCHAR_T == 4
		result = libuna_utf32_string_copy_from_byte_stream(
		          (libuna_utf32_character_t *) wide_string,
		          wide_string_size,
		          (uint8_t *) source,
		          source_length + 1,
		          libclocale_codepage,
		          error );
#elif SIZEOF_WCHAR_T == 2
		result = libuna_utf16_string_copy_from_byte_stream(
		          (libuna_utf16_character_t *) wide_string,
		          wide_string_size,
		          (uint8_t *) source,
		          source_length + 1,
		          libclocale_codepage,
		          error );
#endif
	}
	if( result != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_CONVERSION,
		 LIBCERROR_CONVERSION_ERROR_GENERIC,
		 "%s: unable to set wide string.",
		 function );

		return( -1 );
	}

#endif /* defined( HAVE_WIDE_SYSTEM_CHARACTER ) */

	return( 1 );
}

#endif /* defined( HAVE_WIDE_CHARACTER_TYPE ) */

/* Creates a file IO handle for test data
 * Returns 1 if successful or -1 on error
 */
int qcow_test_open_file_io_handle(
     libbfio_handle_t **file_io_handle,
     uint8_t *data,
     size_t data_size,
     libcerror_error_t **error )
{
	static char *function = "qcow_test_open_file_io_handle";

	if( file_io_handle == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid file IO handle.",
		 function );

		return( -1 );
	}
	if( libbfio_memory_range_initialize(
	     file_io_handle,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create file IO handle.",
		 function );

		goto on_error;
	}
	if( libbfio_memory_range_set(
	     *file_io_handle,
	     data,
	     data_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set memory range of file IO handle.",
		 function );

		goto on_error;
	}
	if( libbfio_handle_open(
	     *file_io_handle,
	     LIBBFIO_OPEN_READ,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_OPEN_FAILED,
		 "%s: unable to open file IO handle.",
		 function );

		goto on_error;
	}
	return( 1 );

on_error:
	if( *file_io_handle != NULL )
	{
		libbfio_handle_free(
		 file_io_handle,
		 NULL );
	}
	return( -1 );
}

/* Closes a file IO handle for test data
 * Returns 0 if successful or -1 on error
 */
int qcow_test_close_file_io_handle(
     libbfio_handle_t **file_io_handle,
     libcerror_error_t **error )
{
	static char *function = "qcow_test_close_file_io_handle";
	int result            = 0;

	if( file_io_handle == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid file IO handle.",
		 function );

		return( -1 );
	}
	if( libbfio_handle_close(
	     *file_io_handle,
	     error ) != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_CLOSE_FAILED,
		 "%s: unable to close file IO handle.",
		 function );

		result = -1;
	}
	if( libbfio_handle_free(
	     file_io_handle,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
		 "%s: unable to free file IO handle.",
		 function );

		result = -1;
	}
	return( result );
}

/* Opens the IO handle
 * Returns 1 if successful
 */
int qcow_test_bfio_handle_open(
     qcow_test_bfio_handle_t *io_handle,
     int access_flags QCOW_TEST_ATTRIBUTE_UNUSED,
     libcerror_error_t **error QCOW_TEST_ATTRIBUTE_UNUSED )
{
	QCOW_TEST_UNREFERENCED_PARAMETER( access_flags )
	QCOW_TEST_UNREFERENCED_PARAMETER( error )

	io_handle->is_open = 1;

	return( 1 );
}

/* Closes the IO handle
 * Returns 0 if successful or -1 on error
 */
int qcow_test_bfio_handle_close(
     qcow_test_bfio_handle_t *io_handle,
     libcerror_error_t **error )
{
	io_handle->is_open = 0;

	if( io_handle->fail_close != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_CLOSE_FAILED,
		 "qcow_test_bfio_handle_close: unable to close." );

		return( -1 );
	}
	return( 0 );
}

/* Reads from the IO handle
 * Returns the number of bytes read
 */
ssize_t qcow_test_bfio_handle_read(
         qcow_test_bfio_handle_t *io_handle,
         uint8_t *buffer,
         size_t size,
         libcerror_error_t **error QCOW_TEST_ATTRIBUTE_UNUSED )
{
	size_t read_size = 0;

	QCOW_TEST_UNREFERENCED_PARAMETER( error )

	if( (size64_t) io_handle->offset < io_handle->data_size )
	{
		read_size = (size_t) ( io_handle->data_size - io_handle->offset );
	}
	if( read_size > size )
	{
		read_size = size;
	}
	if( read_size > 0 )
	{
		if( memory_copy(
		     buffer,
		     &( io_handle->data[ io_handle->offset ] ),
		     read_size ) == NULL )
		{
			return( -1 );
		}
		io_handle->offset += read_size;
	}
	return( (ssize_t) read_size );
}

/* Seeks an offset in the IO handle
 * Returns the offset
 */
off64_t qcow_test_bfio_handle_seek_offset(
         qcow_test_bfio_handle_t *io_handle,
         off64_t offset,
         int whence QCOW_TEST_ATTRIBUTE_UNUSED,
         libcerror_error_t **error QCOW_TEST_ATTRIBUTE_UNUSED )
{
	QCOW_TEST_UNREFERENCED_PARAMETER( whence )
	QCOW_TEST_UNREFERENCED_PARAMETER( error )

	io_handle->offset = offset;

	return( offset );
}

/* Determines if the IO handle is open
 * Returns 1 if open, 0 if not or -1 on error
 */
int qcow_test_bfio_handle_is_open(
     qcow_test_bfio_handle_t *io_handle,
     libcerror_error_t **error )
{
	if( io_handle->fail_is_open != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_GENERIC,
		 "qcow_test_bfio_handle_is_open: unable to determine if open." );

		return( -1 );
	}
	return( io_handle->is_open );
}

/* Retrieves the size of the IO handle
 * Returns 1 if successful or -1 on error
 */
int qcow_test_bfio_handle_get_size(
     qcow_test_bfio_handle_t *io_handle,
     size64_t *size,
     libcerror_error_t **error )
{
	if( io_handle->fail_get_size != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_GENERIC,
		 "qcow_test_bfio_handle_get_size: unable to retrieve size." );

		return( -1 );
	}
	*size = io_handle->data_size;

	return( 1 );
}

/* Creates a file IO handle that can fail
 * Returns 1 if successful or -1 on error
 */
int qcow_test_bfio_handle_initialize(
     libbfio_handle_t **file_io_handle,
     qcow_test_bfio_handle_t *io_handle,
     libcerror_error_t **error )
{
	return( libbfio_handle_initialize(
	         file_io_handle,
	         (intptr_t *) io_handle,
	         NULL,
	         NULL,
	         (int (*)(intptr_t *, int, libcerror_error_t **)) &qcow_test_bfio_handle_open,
	         (int (*)(intptr_t *, libcerror_error_t **)) &qcow_test_bfio_handle_close,
	         (ssize_t (*)(intptr_t *, uint8_t *, size_t, libcerror_error_t **)) &qcow_test_bfio_handle_read,
	         NULL,
	         (off64_t (*)(intptr_t *, off64_t, int, libcerror_error_t **)) &qcow_test_bfio_handle_seek_offset,
	         (int (*)(intptr_t *, libcerror_error_t **)) &qcow_test_bfio_handle_is_open,
	         (int (*)(intptr_t *, libcerror_error_t **)) &qcow_test_bfio_handle_is_open,
	         (int (*)(intptr_t *, size64_t *, libcerror_error_t **)) &qcow_test_bfio_handle_get_size,
	         LIBBFIO_FLAG_IO_HANDLE_NON_MANAGED,
	         error ) );
}

#if defined( HAVE_QCOW_TEST_RUN_MAIN )

/* Runs the main function of a tool with stdout and stderr redirected to a file
 * The output is returned in a string and the file is removed
 * Returns the exit status of the main function or -1 on error
 */
int qcow_test_run_main(
     int (*main_function)( int argc, char * const argv[] ),
     char * const argv[],
     const char *output_filename,
     char *output,
     size_t output_size )
{
	FILE *output_stream = NULL;
	size_t read_count   = 0;
	int argc            = 0;
	int result          = -1;
	int stderr_copy     = -1;
	int stdout_copy     = -1;

	while( argv[ argc ] != NULL )
	{
		argc++;
	}
	output_stream = file_stream_open(
	                 output_filename,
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

	if( ( stdout_copy != -1 )
	 && ( stderr_copy != -1 )
	 && ( dup2(
	       fileno(
	        output_stream ),
	       1 ) != -1 )
	 && ( dup2(
	       fileno(
	        output_stream ),
	       2 ) != -1 ) )
	{
		/* Make getopt parse the arguments from the start
		 */
		optind = 1;

		result = main_function(
		          argc,
		          argv );

		fflush(
		 stdout );
		fflush(
		 stderr );
	}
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
	rewind(
	 output_stream );

	read_count = file_stream_read(
	              output_stream,
	              output,
	              output_size - 1 );

	output[ read_count ] = 0;

	file_stream_close(
	 output_stream );

	remove(
	 output_filename );

	return( result );
}

/* Writes a QCOW version 2 image with a media size of 512 bytes, without data
 * Returns 1 if successful or -1 on error
 */
int qcow_test_write_tools_image(
     const char *filename,
     const char *backing_filename )
{
	uint8_t image_data[ 1536 ];

	FILE *file_stream              = NULL;
	size_t backing_filename_length = 0;
	size_t write_count             = 0;

	if( memory_set(
	     image_data,
	     0,
	     1536 ) == NULL )
	{
		return( -1 );
	}
	image_data[ 0 ]  = 'Q';
	image_data[ 1 ]  = 'F';
	image_data[ 2 ]  = 'I';
	image_data[ 3 ]  = 0xfb;
	image_data[ 7 ]  = 2;
	image_data[ 23 ] = 9;

	/* The media size, number of level 1 table references and level 1 table offset
	 */
	image_data[ 30 ] = 2;
	image_data[ 39 ] = 1;
	image_data[ 46 ] = 2;

	if( backing_filename != NULL )
	{
		backing_filename_length = narrow_string_length(
		                           backing_filename );

		image_data[ 15 ] = 128;
		image_data[ 19 ] = (uint8_t) backing_filename_length;

		if( memory_copy(
		     &( image_data[ 128 ] ),
		     backing_filename,
		     backing_filename_length ) == NULL )
		{
			return( -1 );
		}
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
	               1536 );

	if( file_stream_close(
	     file_stream ) != 0 )
	{
		return( -1 );
	}
	if( write_count != 1536 )
	{
		return( -1 );
	}
	return( 1 );
}

#endif /* defined( HAVE_QCOW_TEST_RUN_MAIN ) */

