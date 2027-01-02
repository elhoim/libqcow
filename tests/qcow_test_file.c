/*
 * Library file type test program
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
#include <wide_string.h>

#if defined( HAVE_STDLIB_H ) || defined( WINAPI )
#include <stdlib.h>
#endif

#if defined( HAVE_SYS_TIME_H )
#include <sys/time.h>
#endif

#include <time.h>

#include "qcow_test_function_hooks.h"
#include "qcow_test_functions.h"
#include "qcow_test_getopt.h"
#include "qcow_test_libbfio.h"
#include "qcow_test_libcerror.h"
#include "qcow_test_libcpath.h"
#include "qcow_test_libqcow.h"
#include "qcow_test_macros.h"
#include "qcow_test_memory.h"
#include "qcow_test_rwlock.h"
#include "qcow_test_unused.h"

#include "../libqcow/libqcow_file.h"

#if defined( HAVE_WIDE_SYSTEM_CHARACTER ) && SIZEOF_WCHAR_T != 2 && SIZEOF_WCHAR_T != 4
#error Unsupported size of wchar_t
#endif

/* Define to make qcow_test_file generate verbose output
#define QCOW_TEST_FILE_VERBOSE
 */

#define QCOW_TEST_FILE_READ_BUFFER_SIZE	4096

#if !defined( LIBQCOW_HAVE_BFIO )

LIBQCOW_EXTERN \
int libqcow_check_file_signature_file_io_handle(
     libbfio_handle_t *file_io_handle,
     libcerror_error_t **error );

LIBQCOW_EXTERN \
int libqcow_file_open_file_io_handle(
     libqcow_file_t *file,
     libbfio_handle_t *file_io_handle,
     int access_flags,
     libqcow_error_t **error );

#endif /* !defined( LIBQCOW_HAVE_BFIO ) */

/* Creates and opens a source file
 * Returns 1 if successful or -1 on error
 */
int qcow_test_file_open_source(
     libqcow_file_t **file,
     libbfio_handle_t *file_io_handle,
     const system_character_t *password,
     libcerror_error_t **error )
{
	static char *function = "qcow_test_file_open_source";
	size_t string_length  = 0;
	int result            = 0;

	if( file == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid file.",
		 function );

		return( -1 );
	}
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
	if( libqcow_file_initialize(
	     file,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to initialize file.",
		 function );

		goto on_error;
	}
	if( password != NULL )
	{
		string_length = system_string_length(
		                 password );

#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
		result = libqcow_file_set_utf16_password(
		          *file,
		          (uint16_t *) password,
		          string_length,
		          error );
#else
		result = libqcow_file_set_utf8_password(
		          *file,
		          (uint8_t *) password,
		          string_length,
		          error );
#endif
		if( result != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
			 "%s: unable to set password.",
			 function );

			goto on_error;
		}
	}
	result = libqcow_file_open_file_io_handle(
	          *file,
	          file_io_handle,
	          LIBQCOW_OPEN_READ,
	          error );

	if( result != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_OPEN_FAILED,
		 "%s: unable to open file.",
		 function );

		goto on_error;
	}
	return( 1 );

on_error:
	if( *file != NULL )
	{
		libqcow_file_free(
		 file,
		 NULL );
	}
	return( -1 );
}

/* Opens the parent input file
 * Returns 1 if successful, 0 if no parent file or -1 on error
 */
int qcow_test_file_open_parent_file(
     libqcow_file_t **parent_file,
     const system_character_t *source,
     libqcow_file_t *file,
     libcerror_error_t **error )
{
	system_character_t *backing_file_path  = NULL;
	system_character_t *backing_filename   = NULL;
	const system_character_t *basename_end = NULL;
	static char *function                  = "qcow_test_file_open_parent_file";
	size_t backing_basename_length         = 0;
	size_t backing_file_path_size          = 0;
	size_t backing_filename_size           = 0;
	size_t basename_length                 = 0;
	size_t source_length                   = 0;
	int result                             = 0;

	if( parent_file == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid parent file.",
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
	source_length = system_string_length(
	                 source );

	basename_end = system_string_search_character_reverse(
	                source,
	                (system_character_t) LIBCPATH_SEPARATOR,
	                source_length + 1 );

	if( basename_end != NULL )
	{
		basename_length = (size_t) ( basename_end - source );
	}
#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
	result = libqcow_file_get_utf16_backing_filename_size(
	          file,
	          &backing_filename_size,
	          error );
#else
	result = libqcow_file_get_utf8_backing_filename_size(
	          file,
	          &backing_filename_size,
	          error );
#endif
	if( result == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve backing filename size.",
		 function );

		goto on_error;
	}
	else if( result == 0 )
	{
		return( 0 );
	}
	if( backing_filename_size == 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: missing backing filename.",
		 function );

		goto on_error;
	}
	if( backing_filename_size > (size_t) ( SSIZE_MAX / sizeof( system_character_t ) ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid backing filename size value exceeds maximum.",
		 function );

		goto on_error;
	}
	backing_filename = system_string_allocate(
	                    backing_filename_size );

	if( backing_filename == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create backing filename string.",
		 function );

		goto on_error;
	}
#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
	result = libqcow_file_get_utf16_backing_filename(
	          file,
	          (uint16_t *) backing_filename,
	          backing_filename_size,
	          error );
#else
	result = libqcow_file_get_utf8_backing_filename(
	          file,
	          (uint8_t *) backing_filename,
	          backing_filename_size,
	          error );
#endif
	if( result != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve backing filename.",
		 function );

		goto on_error;
	}
	if( basename_length == 0 )
	{
		backing_file_path      = &( backing_filename[ backing_basename_length ] );
		backing_file_path_size = backing_filename_size - ( backing_basename_length + 1 );
	}
	else
	{
#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
		if( libcpath_path_join_wide(
		     &backing_file_path,
		     &backing_file_path_size,
		     source,
		     basename_length,
		     &( backing_filename[ backing_basename_length ] ),
		     backing_filename_size - ( backing_basename_length + 1 ),
		     error ) != 1 )
#else
		if( libcpath_path_join(
		     &backing_file_path,
		     &backing_file_path_size,
		     source,
		     basename_length,
		     &( backing_filename[ backing_basename_length ] ),
		     backing_filename_size - ( backing_basename_length + 1 ),
		     error ) != 1 )
#endif
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
			 "%s: unable to create backing file path.",
			 function );

			goto on_error;
		}
	}
	if( libqcow_file_initialize(
	     parent_file,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to initialize parent input file.",
		 function );

		goto on_error;
	}
#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
	if( libqcow_file_open_wide(
	     *parent_file,
	     backing_file_path,
	     LIBQCOW_OPEN_READ,
	     error ) != 1 )
#else
	if( libqcow_file_open(
	     *parent_file,
	     backing_file_path,
	     LIBQCOW_OPEN_READ,
	     error ) != 1 )
#endif
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_OPEN_FAILED,
		 "%s: unable to open parent input file: %" PRIs_SYSTEM ".",
		 function,
		 backing_file_path );

		goto on_error;
	}
	if( libqcow_file_set_parent_file(
	     file,
	     *parent_file,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set parent input file.",
		 function );

		goto on_error;
	}
	if( ( basename_length != 0 )
	 && ( backing_file_path != NULL ) )
	{
		memory_free(
		 backing_file_path );

		backing_file_path = NULL;
	}
	if( backing_filename != NULL )
	{
		memory_free(
		 backing_filename );

		backing_filename = NULL;
	}
	return( 1 );

on_error:
	if( *parent_file != NULL )
	{
		libqcow_file_free(
		 parent_file,
		 NULL );
	}
	if( ( basename_length != 0 )
	 && ( backing_file_path != NULL ) )
	{
		memory_free(
		 backing_file_path );
	}
	if( backing_filename != NULL )
	{
		memory_free(
		 backing_filename );
	}
	return( -1 );
}

/* Closes and frees a source file
 * Returns 1 if successful or -1 on error
 */
int qcow_test_file_close_source(
     libqcow_file_t **file,
     libcerror_error_t **error )
{
	static char *function = "qcow_test_file_close_source";
	int result            = 0;

	if( file == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid file.",
		 function );

		return( -1 );
	}
	if( libqcow_file_close(
	     *file,
	     error ) != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_CLOSE_FAILED,
		 "%s: unable to close file.",
		 function );

		result = -1;
	}
	if( libqcow_file_free(
	     file,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
		 "%s: unable to free file.",
		 function );

		result = -1;
	}
	return( result );
}

/* Tests the libqcow_file_initialize function
 * Returns 1 if successful or 0 if not
 */
int qcow_test_file_initialize(
     void )
{
	libcerror_error_t *error        = NULL;
	libqcow_file_t *file            = NULL;
	int result                      = 0;

#if defined( HAVE_QCOW_TEST_MEMORY )
	int number_of_malloc_fail_tests = 2;
	int number_of_memset_fail_tests = 1;
	int test_number                 = 0;
#endif

	/* Test regular cases
	 */
	result = libqcow_file_initialize(
	          &file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "file",
	 file );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libqcow_file_free(
	          &file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "file",
	 file );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libqcow_file_initialize(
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

	file = (libqcow_file_t *) 0x12345678UL;

	result = libqcow_file_initialize(
	          &file,
	          &error );

	file = NULL;

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

#if defined( HAVE_QCOW_TEST_MEMORY )

	for( test_number = 0;
	     test_number < number_of_malloc_fail_tests;
	     test_number++ )
	{
		/* Test libqcow_file_initialize with malloc failing
		 */
		qcow_test_malloc_attempts_before_fail = test_number;

		result = libqcow_file_initialize(
		          &file,
		          &error );

		if( qcow_test_malloc_attempts_before_fail != -1 )
		{
			qcow_test_malloc_attempts_before_fail = -1;

			if( file != NULL )
			{
				libqcow_file_free(
				 &file,
				 NULL );
			}
		}
		else
		{
			QCOW_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 -1 );

			QCOW_TEST_ASSERT_IS_NULL(
			 "file",
			 file );

			QCOW_TEST_ASSERT_IS_NOT_NULL(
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
		/* Test libqcow_file_initialize with memset failing
		 */
		qcow_test_memset_attempts_before_fail = test_number;

		result = libqcow_file_initialize(
		          &file,
		          &error );

		if( qcow_test_memset_attempts_before_fail != -1 )
		{
			qcow_test_memset_attempts_before_fail = -1;

			if( file != NULL )
			{
				libqcow_file_free(
				 &file,
				 NULL );
			}
		}
		else
		{
			QCOW_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 -1 );

			QCOW_TEST_ASSERT_IS_NULL(
			 "file",
			 file );

			QCOW_TEST_ASSERT_IS_NOT_NULL(
			 "error",
			 error );

			libcerror_error_free(
			 &error );
		}
	}
#endif /* defined( HAVE_QCOW_TEST_MEMORY ) */

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file != NULL )
	{
		libqcow_file_free(
		 &file,
		 NULL );
	}
	return( 0 );
}

/* Tests the libqcow_file_free function
 * Returns 1 if successful or 0 if not
 */
int qcow_test_file_free(
     void )
{
	libcerror_error_t *error        = NULL;
	libqcow_file_t *file            = NULL;
	int result                      = 0;

#if defined( HAVE_QCOW_TEST_MEMORY )
	int number_of_memset_fail_tests = 1;
	int test_number                 = 0;
#endif

	/* Test error cases
	 */
	result = libqcow_file_free(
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

#if defined( HAVE_QCOW_TEST_MEMORY )

	/* Initialize test
	 */
	result = libqcow_file_initialize(
	          &file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "file",
	 file );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	for( test_number = 0;
	     test_number < number_of_memset_fail_tests;
	     test_number++ )
	{
		/* Test libqcow_file_free with memset failing
		 */
		qcow_test_memset_attempts_before_fail = test_number;

		result = libqcow_file_free(
		          &file,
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

			QCOW_TEST_ASSERT_IS_NULL(
			 "file",
			 file );

			QCOW_TEST_ASSERT_IS_NOT_NULL(
			 "error",
			 error );

			libcerror_error_free(
			 &error );
		}
	}
#endif /* defined( HAVE_QCOW_TEST_MEMORY ) */

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file != NULL )
	{
		libqcow_file_free(
		 &file,
		 NULL );
	}
	return( 0 );
}

/* Tests the libqcow_file_open function
 * Returns 1 if successful or 0 if not
 */
int qcow_test_file_open(
     const system_character_t *source,
     const system_character_t *password )
{
	char narrow_source[ 256 ];

	libcerror_error_t *error = NULL;
	libqcow_file_t *file     = NULL;
	size_t string_length     = 0;
	int result               = 0;

	/* Initialize test
	 */
	result = qcow_test_get_narrow_source(
	          source,
	          narrow_source,
	          256,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libqcow_file_initialize(
	          &file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "file",
	 file );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	if( password != NULL )
	{
		string_length = system_string_length(
		                 password );

#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
		result = libqcow_file_set_utf16_password(
		          file,
		          (uint16_t *) password,
		          string_length,
		          &error );
#else
		result = libqcow_file_set_utf8_password(
		          file,
		          (uint8_t *) password,
		          string_length,
		          &error );
#endif
		QCOW_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		QCOW_TEST_ASSERT_IS_NULL(
	         "error",
		 error );
	}
	/* Test open
	 */
	result = libqcow_file_open(
	          file,
	          narrow_source,
	          LIBQCOW_OPEN_READ,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libqcow_file_open(
	          NULL,
	          narrow_source,
	          LIBQCOW_OPEN_READ,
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

	result = libqcow_file_open(
	          file,
	          NULL,
	          LIBQCOW_OPEN_READ,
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

	result = libqcow_file_open(
	          file,
	          narrow_source,
	          -1,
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

	result = libqcow_file_open(
	          file,
	          narrow_source,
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

	/* Test open when already opened
	 */
	result = libqcow_file_open(
	          file,
	          narrow_source,
	          LIBQCOW_OPEN_READ,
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

	/* Clean up
	 */
	result = libqcow_file_free(
	          &file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "file",
	 file );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file != NULL )
	{
		libqcow_file_free(
		 &file,
		 NULL );
	}
	return( 0 );
}

#if defined( HAVE_WIDE_CHARACTER_TYPE )

/* Tests the libqcow_file_open_wide function
 * Returns 1 if successful or 0 if not
 */
int qcow_test_file_open_wide(
     const system_character_t *source,
     const system_character_t *password )
{
	wchar_t wide_source[ 256 ];

	libcerror_error_t *error = NULL;
	libqcow_file_t *file     = NULL;
	size_t string_length     = 0;
	int result               = 0;

	/* Initialize test
	 */
	result = qcow_test_get_wide_source(
	          source,
	          wide_source,
	          256,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libqcow_file_initialize(
	          &file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "file",
	 file );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	if( password != NULL )
	{
		string_length = system_string_length(
		                 password );

#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
		result = libqcow_file_set_utf16_password(
		          file,
		          (uint16_t *) password,
		          string_length,
		          &error );
#else
		result = libqcow_file_set_utf8_password(
		          file,
		          (uint8_t *) password,
		          string_length,
		          &error );
#endif
		QCOW_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		QCOW_TEST_ASSERT_IS_NULL(
	         "error",
		 error );
	}
	/* Test open
	 */
	result = libqcow_file_open_wide(
	          file,
	          wide_source,
	          LIBQCOW_OPEN_READ,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libqcow_file_open_wide(
	          NULL,
	          wide_source,
	          LIBQCOW_OPEN_READ,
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

	result = libqcow_file_open_wide(
	          file,
	          NULL,
	          LIBQCOW_OPEN_READ,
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

	result = libqcow_file_open_wide(
	          file,
	          wide_source,
	          -1,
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

	/* Test open when already opened
	 */
	result = libqcow_file_open_wide(
	          file,
	          wide_source,
	          LIBQCOW_OPEN_READ,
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

	/* Clean up
	 */
	result = libqcow_file_free(
	          &file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "file",
	 file );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file != NULL )
	{
		libqcow_file_free(
		 &file,
		 NULL );
	}
	return( 0 );
}

#endif /* defined( HAVE_WIDE_CHARACTER_TYPE ) */

/* Tests the libqcow_file_open_file_io_handle function
 * Returns 1 if successful or 0 if not
 */
int qcow_test_file_open_file_io_handle(
     const system_character_t *source,
     const system_character_t *password )
{
	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libqcow_file_t *file             = NULL;
	size_t string_length             = 0;
	int result                       = 0;

	/* Initialize test
	 */
	result = libbfio_file_initialize(
	          &file_io_handle,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "file_io_handle",
	 file_io_handle );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	string_length = system_string_length(
	                 source );

#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
	result = libbfio_file_set_name_wide(
	          file_io_handle,
	          source,
	          string_length,
	          &error );
#else
	result = libbfio_file_set_name(
	          file_io_handle,
	          source,
	          string_length,
	          &error );
#endif
	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libqcow_file_initialize(
	          &file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "file",
	 file );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	if( password != NULL )
	{
		string_length = system_string_length(
		                 password );

#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
		result = libqcow_file_set_utf16_password(
		          file,
		          (uint16_t *) password,
		          string_length,
		          &error );
#else
		result = libqcow_file_set_utf8_password(
		          file,
		          (uint8_t *) password,
		          string_length,
		          &error );
#endif
		QCOW_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		QCOW_TEST_ASSERT_IS_NULL(
	         "error",
		 error );
	}
	/* Test open
	 */
	result = libqcow_file_open_file_io_handle(
	          file,
	          file_io_handle,
	          LIBQCOW_OPEN_READ,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libqcow_file_open_file_io_handle(
	          NULL,
	          file_io_handle,
	          LIBQCOW_OPEN_READ,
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

	result = libqcow_file_open_file_io_handle(
	          file,
	          NULL,
	          LIBQCOW_OPEN_READ,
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

	result = libqcow_file_open_file_io_handle(
	          file,
	          file_io_handle,
	          -1,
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

	/* Test open when already opened
	 */
	result = libqcow_file_open_file_io_handle(
	          file,
	          file_io_handle,
	          LIBQCOW_OPEN_READ,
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

	/* Clean up
	 */
	result = libqcow_file_free(
	          &file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "file",
	 file );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libbfio_handle_free(
	          &file_io_handle,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "file_io_handle",
	 file_io_handle );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file != NULL )
	{
		libqcow_file_free(
		 &file,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the libqcow_file_close function
 * Returns 1 if successful or 0 if not
 */
int qcow_test_file_close(
     void )
{
	libcerror_error_t *error = NULL;
	libqcow_file_t *file     = NULL;
	int result               = 0;

	/* Test error cases
	 */
	result = libqcow_file_close(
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

	/* Test closing a file that has not been opened
	 */
	result = libqcow_file_initialize(
	          &file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "file",
	 file );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libqcow_file_close(
	          file,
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

	result = libqcow_file_free(
	          &file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "file",
	 file );

	QCOW_TEST_ASSERT_IS_NULL(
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

/* Tests the libqcow_file_open and libqcow_file_close functions
 * Returns 1 if successful or 0 if not
 */
int qcow_test_file_open_close(
     const system_character_t *source,
     const system_character_t *password )
{
	libcerror_error_t *error = NULL;
	libqcow_file_t *file     = NULL;
	size_t string_length     = 0;
	int result               = 0;

	/* Initialize test
	 */
	result = libqcow_file_initialize(
	          &file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "file",
	 file );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	if( password != NULL )
	{
		string_length = system_string_length(
		                 password );

#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
		result = libqcow_file_set_utf16_password(
		          file,
		          (uint16_t *) password,
		          string_length,
		          &error );
#else
		result = libqcow_file_set_utf8_password(
		          file,
		          (uint8_t *) password,
		          string_length,
		          &error );
#endif
		QCOW_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		QCOW_TEST_ASSERT_IS_NULL(
	         "error",
		 error );
	}
	/* Test open and close
	 */
#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
	result = libqcow_file_open_wide(
	          file,
	          source,
	          LIBQCOW_OPEN_READ,
	          &error );
#else
	result = libqcow_file_open(
	          file,
	          source,
	          LIBQCOW_OPEN_READ,
	          &error );
#endif

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libqcow_file_close(
	          file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test open and close a second time to validate clean up on close
	 */
#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
	result = libqcow_file_open_wide(
	          file,
	          source,
	          LIBQCOW_OPEN_READ,
	          &error );
#else
	result = libqcow_file_open(
	          file,
	          source,
	          LIBQCOW_OPEN_READ,
	          &error );
#endif

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libqcow_file_close(
	          file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Clean up
	 */
	result = libqcow_file_free(
	          &file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "file",
	 file );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file != NULL )
	{
		libqcow_file_free(
		 &file,
		 NULL );
	}
	return( 0 );
}

/* Tests the libqcow_file_signal_abort function
 * Returns 1 if successful or 0 if not
 */
int qcow_test_file_signal_abort(
     libqcow_file_t *file )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	/* Test regular cases
	 */
	result = libqcow_file_signal_abort(
	          file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libqcow_file_signal_abort(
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

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Tests the libqcow_file_set_keys function
 * Returns 1 if successful or 0 if not
 */
int qcow_test_file_set_keys(
     libqcow_file_t *file )
{
	uint8_t key[ 16 ];

	libcerror_error_t *error      = NULL;
	libqcow_file_t *unopened_file = NULL;
	int key_index                 = 0;
	int result                    = 0;

	for( key_index = 0;
	     key_index < 16;
	     key_index++ )
	{
		key[ key_index ] = (uint8_t) key_index;
	}
	/* Test error cases
	 */
	result = libqcow_file_set_keys(
	          NULL,
	          key,
	          16,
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

	result = libqcow_file_set_keys(
	          file,
	          key,
	          1,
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

	result = libqcow_file_set_keys(
	          file,
	          key,
	          16,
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

	/* Test error cases with a file that has not been opened
	 */
	result = libqcow_file_initialize(
	          &unopened_file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "unopened_file",
	 unopened_file );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libqcow_file_set_keys(
	          unopened_file,
	          NULL,
	          16,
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

	result = libqcow_file_set_keys(
	          unopened_file,
	          key,
	          1,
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

	result = libqcow_file_free(
	          &unopened_file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "unopened_file",
	 unopened_file );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( unopened_file != NULL )
	{
		libqcow_file_free(
		 &unopened_file,
		 NULL );
	}
	return( 0 );
}

/* Tests the libqcow_file_is_locked function
 * Returns 1 if successful or 0 if not
 */
int qcow_test_file_is_locked(
     libqcow_file_t *file )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	/* Test regular cases
	 */
	result = libqcow_file_is_locked(
	          file,
	          &error );

	QCOW_TEST_ASSERT_NOT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libqcow_file_is_locked(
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

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

#if defined( __GNUC__ ) && !defined( LIBQCOW_DLL_IMPORT )

/* Tests the libqcow_internal_file_read_buffer_from_file_io_handle function
 * Returns 1 if successful or 0 if not
 */
int qcow_test_internal_file_read_buffer_from_file_io_handle(
     libqcow_file_t *file )
{
	uint8_t buffer[ QCOW_TEST_FILE_READ_BUFFER_SIZE ];

	libcerror_error_t *error      = NULL;
	time_t timestamp              = 0;
	size64_t media_size           = 0;
	size64_t remaining_media_size = 0;
	size_t read_size              = 0;
	ssize_t read_count            = 0;
	off64_t offset                = 0;
	off64_t read_offset           = 0;
	int number_of_tests           = 1024;
	int random_number             = 0;
	int result                    = 0;
	int test_number               = 0;

	/* Determine size
	 */
	result = libqcow_file_get_media_size(
	          file,
	          &media_size,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Reset offset to 0
	 */
	offset = libqcow_file_seek_offset(
	          file,
	          0,
	          SEEK_SET,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) 0 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test regular cases
	 */
	read_size = QCOW_TEST_FILE_READ_BUFFER_SIZE;

	if( media_size < QCOW_TEST_FILE_READ_BUFFER_SIZE )
	{
		read_size = (size_t) media_size;
	}
	read_count = libqcow_internal_file_read_buffer_from_file_io_handle(
	              (libqcow_internal_file_t *) file,
	              ( (libqcow_internal_file_t *) file )->file_io_handle,
	              buffer,
	              QCOW_TEST_FILE_READ_BUFFER_SIZE,
	              &error );

	QCOW_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) read_size );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	if( media_size > 8 )
	{
		/* Set offset to media_size - 8
		 */
		offset = libqcow_file_seek_offset(
		          file,
		          -8,
		          SEEK_END,
		          &error );

		QCOW_TEST_ASSERT_EQUAL_INT64(
		 "offset",
		 offset,
		 (int64_t) media_size - 8 );

		QCOW_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		/* Read buffer on media_size boundary
		 */
		read_count = libqcow_internal_file_read_buffer_from_file_io_handle(
		              (libqcow_internal_file_t *) file,
		              ( (libqcow_internal_file_t *) file )->file_io_handle,
		              buffer,
		              QCOW_TEST_FILE_READ_BUFFER_SIZE,
		              &error );

		QCOW_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) 8 );

		QCOW_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		/* Read buffer beyond media_size boundary
		 */
		read_count = libqcow_internal_file_read_buffer_from_file_io_handle(
		              (libqcow_internal_file_t *) file,
		              ( (libqcow_internal_file_t *) file )->file_io_handle,
		              buffer,
		              QCOW_TEST_FILE_READ_BUFFER_SIZE,
		              &error );

		QCOW_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) 0 );

		QCOW_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	/* Stress test read buffer
	 */
	timestamp = time(
	             NULL );

	srand(
	 (unsigned int) timestamp );

	offset = libqcow_file_seek_offset(
	          file,
	          0,
	          SEEK_SET,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) 0 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	remaining_media_size = media_size;

	for( test_number = 0;
	     test_number < number_of_tests;
	     test_number++ )
	{
		random_number = rand();

		QCOW_TEST_ASSERT_GREATER_THAN_INT(
		 "random_number",
		 random_number,
		 -1 );

		read_size = (size_t) random_number % QCOW_TEST_FILE_READ_BUFFER_SIZE;

#if defined( QCOW_TEST_FILE_VERBOSE )
		fprintf(
		 stdout,
		 "libqcow_file_read_buffer: at offset: %" PRIi64 " (0x%08" PRIx64 ") of size: %" PRIzd "\n",
		 read_offset,
		 read_offset,
		 read_size );
#endif
		read_count = libqcow_internal_file_read_buffer_from_file_io_handle(
		              (libqcow_internal_file_t *) file,
		              ( (libqcow_internal_file_t *) file )->file_io_handle,
		              buffer,
		              read_size,
		              &error );

		if( read_size > remaining_media_size )
		{
			read_size = (size_t) remaining_media_size;
		}
		QCOW_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) read_size );

		QCOW_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		read_offset += read_count;

		result = libqcow_file_get_offset(
		          file,
		          &offset,
		          &error );

		QCOW_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		QCOW_TEST_ASSERT_EQUAL_INT64(
		 "offset",
		 offset,
		 read_offset );

		QCOW_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		remaining_media_size -= read_count;

		if( remaining_media_size == 0 )
		{
			offset = libqcow_file_seek_offset(
			          file,
			          0,
			          SEEK_SET,
			          &error );

			QCOW_TEST_ASSERT_EQUAL_INT64(
			 "offset",
			 offset,
			 (int64_t) 0 );

			QCOW_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			read_offset = 0;

			remaining_media_size = media_size;
		}
	}
	/* Reset offset to 0
	 */
	offset = libqcow_file_seek_offset(
	          file,
	          0,
	          SEEK_SET,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) 0 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	read_count = libqcow_internal_file_read_buffer_from_file_io_handle(
	              NULL,
	              ( (libqcow_internal_file_t *) file )->file_io_handle,
	              buffer,
	              QCOW_TEST_FILE_READ_BUFFER_SIZE,
	              &error );

	QCOW_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	read_count = libqcow_internal_file_read_buffer_from_file_io_handle(
	              (libqcow_internal_file_t *) file,
	              ( (libqcow_internal_file_t *) file )->file_io_handle,
	              NULL,
	              QCOW_TEST_FILE_READ_BUFFER_SIZE,
	              &error );

	QCOW_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	read_count = libqcow_internal_file_read_buffer_from_file_io_handle(
	              (libqcow_internal_file_t *) file,
	              ( (libqcow_internal_file_t *) file )->file_io_handle,
	              buffer,
	              (size_t) SSIZE_MAX + 1,
	              &error );

	QCOW_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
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

#endif /* defined( __GNUC__ ) && !defined( LIBQCOW_DLL_IMPORT ) */

/* Tests the libqcow_file_read_buffer function
 * Returns 1 if successful or 0 if not
 */
int qcow_test_file_read_buffer(
     libqcow_file_t *file )
{
	uint8_t buffer[ QCOW_TEST_FILE_READ_BUFFER_SIZE ];

	libcerror_error_t *error      = NULL;
	time_t timestamp              = 0;
	size64_t media_size           = 0;
	size64_t remaining_media_size = 0;
	size_t read_size              = 0;
	ssize_t read_count            = 0;
	off64_t offset                = 0;
	off64_t read_offset           = 0;
	int number_of_tests           = 1024;
	int random_number             = 0;
	int result                    = 0;
	int test_number               = 0;

	/* Determine size
	 */
	result = libqcow_file_get_media_size(
	          file,
	          &media_size,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Reset offset to 0
	 */
	offset = libqcow_file_seek_offset(
	          file,
	          0,
	          SEEK_SET,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) 0 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test regular cases
	 */
	read_size = QCOW_TEST_FILE_READ_BUFFER_SIZE;

	if( media_size < QCOW_TEST_FILE_READ_BUFFER_SIZE )
	{
		read_size = (size_t) media_size;
	}
	read_count = libqcow_file_read_buffer(
	              file,
	              buffer,
	              QCOW_TEST_FILE_READ_BUFFER_SIZE,
	              &error );

	QCOW_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) read_size );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	if( media_size > 8 )
	{
		/* Set offset to media_size - 8
		 */
		offset = libqcow_file_seek_offset(
		          file,
		          -8,
		          SEEK_END,
		          &error );

		QCOW_TEST_ASSERT_EQUAL_INT64(
		 "offset",
		 offset,
		 (int64_t) media_size - 8 );

		QCOW_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		/* Read buffer on media_size boundary
		 */
		read_count = libqcow_file_read_buffer(
		              file,
		              buffer,
		              QCOW_TEST_FILE_READ_BUFFER_SIZE,
		              &error );

		QCOW_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) 8 );

		QCOW_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		/* Read buffer beyond media_size boundary
		 */
		read_count = libqcow_file_read_buffer(
		              file,
		              buffer,
		              QCOW_TEST_FILE_READ_BUFFER_SIZE,
		              &error );

		QCOW_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) 0 );

		QCOW_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		/* Set offset to the last byte of the media
		 */
		offset = libqcow_file_seek_offset(
		          file,
		          -1,
		          SEEK_END,
		          &error );

		QCOW_TEST_ASSERT_EQUAL_INT64(
		 "offset",
		 offset,
		 (int64_t) media_size - 1 );

		QCOW_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		/* Read the last byte of the media
		 */
		read_count = libqcow_file_read_buffer(
		              file,
		              buffer,
		              QCOW_TEST_FILE_READ_BUFFER_SIZE,
		              &error );

		QCOW_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) 1 );

		QCOW_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	/* Test a zero-sized read
	 */
	read_count = libqcow_file_read_buffer(
	              file,
	              buffer,
	              0,
	              &error );

	QCOW_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) 0 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Stress test read buffer
	 */
	timestamp = time(
	             NULL );

	srand(
	 (unsigned int) timestamp );

	offset = libqcow_file_seek_offset(
	          file,
	          0,
	          SEEK_SET,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) 0 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	remaining_media_size = media_size;

	for( test_number = 0;
	     test_number < number_of_tests;
	     test_number++ )
	{
		random_number = rand();

		QCOW_TEST_ASSERT_GREATER_THAN_INT(
		 "random_number",
		 random_number,
		 -1 );

		read_size = (size_t) random_number % QCOW_TEST_FILE_READ_BUFFER_SIZE;

#if defined( QCOW_TEST_FILE_VERBOSE )
		fprintf(
		 stdout,
		 "libqcow_file_read_buffer: at offset: %" PRIi64 " (0x%08" PRIx64 ") of size: %" PRIzd "\n",
		 read_offset,
		 read_offset,
		 read_size );
#endif
		read_count = libqcow_file_read_buffer(
		              file,
		              buffer,
		              read_size,
		              &error );

		if( read_size > remaining_media_size )
		{
			read_size = (size_t) remaining_media_size;
		}
		QCOW_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) read_size );

		QCOW_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		read_offset += read_count;

		result = libqcow_file_get_offset(
		          file,
		          &offset,
		          &error );

		QCOW_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		QCOW_TEST_ASSERT_EQUAL_INT64(
		 "offset",
		 offset,
		 read_offset );

		QCOW_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		remaining_media_size -= read_count;

		if( remaining_media_size == 0 )
		{
			offset = libqcow_file_seek_offset(
			          file,
			          0,
			          SEEK_SET,
			          &error );

			QCOW_TEST_ASSERT_EQUAL_INT64(
			 "offset",
			 offset,
			 (int64_t) 0 );

			QCOW_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			read_offset = 0;

			remaining_media_size = media_size;
		}
	}
	/* Reset offset to 0
	 */
	offset = libqcow_file_seek_offset(
	          file,
	          0,
	          SEEK_SET,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) 0 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	read_count = libqcow_file_read_buffer(
	              NULL,
	              buffer,
	              QCOW_TEST_FILE_READ_BUFFER_SIZE,
	              &error );

	QCOW_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	read_count = libqcow_file_read_buffer(
	              file,
	              NULL,
	              QCOW_TEST_FILE_READ_BUFFER_SIZE,
	              &error );

	QCOW_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	read_count = libqcow_file_read_buffer(
	              file,
	              buffer,
	              (size_t) SSIZE_MAX + 1,
	              &error );

	QCOW_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

#if defined( HAVE_QCOW_TEST_RWLOCK_HOOK )

	/* Test libqcow_file_read_buffer with pthread_rwlock_wrlock failing in libcthreads_read_write_lock_grab_for_write
	 */
	qcow_test_pthread_rwlock_wrlock_attempts_before_fail = 0;

	read_count = libqcow_file_read_buffer(
	              file,
	              buffer,
	              QCOW_TEST_FILE_READ_BUFFER_SIZE,
	              &error );

	if( qcow_test_pthread_rwlock_wrlock_attempts_before_fail != -1 )
	{
		qcow_test_pthread_rwlock_wrlock_attempts_before_fail = -1;
	}
	else
	{
		QCOW_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) -1 );

		QCOW_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );
	}
#if defined( HAVE_PTHREAD_RWLOCK_UNLOCK_HOOK )

	/* Test libqcow_file_read_buffer with pthread_rwlock_unlock failing in libcthreads_read_write_lock_release_for_write
	 */
	qcow_test_pthread_rwlock_unlock_attempts_before_fail = 0;

	read_count = libqcow_file_read_buffer(
	              file,
	              buffer,
	              QCOW_TEST_FILE_READ_BUFFER_SIZE,
	              &error );

	if( qcow_test_pthread_rwlock_unlock_attempts_before_fail != -1 )
	{
		qcow_test_pthread_rwlock_unlock_attempts_before_fail = -1;
	}
	else
	{
		QCOW_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) -1 );

		QCOW_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );
	}
#endif /* defined( HAVE_PTHREAD_RWLOCK_UNLOCK_HOOK ) */
#endif /* defined( HAVE_QCOW_TEST_RWLOCK_HOOK ) */

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Tests the libqcow_file_read_buffer_at_offset function
 * Returns 1 if successful or 0 if not
 */
int qcow_test_file_read_buffer_at_offset(
     libqcow_file_t *file )
{
	uint8_t buffer[ QCOW_TEST_FILE_READ_BUFFER_SIZE ];

	libcerror_error_t *error      = NULL;
	time_t timestamp              = 0;
	size64_t media_size           = 0;
	size64_t remaining_media_size = 0;
	size_t read_size              = 0;
	ssize_t read_count            = 0;
	off64_t offset                = 0;
	off64_t read_offset           = 0;
	int number_of_tests           = 1024;
	int random_number             = 0;
	int result                    = 0;
	int test_number               = 0;

	/* Determine size
	 */
	result = libqcow_file_get_media_size(
	          file,
	          &media_size,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test regular cases
	 */
	read_size = QCOW_TEST_FILE_READ_BUFFER_SIZE;

	if( media_size < QCOW_TEST_FILE_READ_BUFFER_SIZE )
	{
		read_size = (size_t) media_size;
	}
	read_count = libqcow_file_read_buffer_at_offset(
	              file,
	              buffer,
	              QCOW_TEST_FILE_READ_BUFFER_SIZE,
	              0,
	              &error );

	QCOW_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) read_size );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	if( media_size > 8 )
	{
		/* Read buffer on media_size boundary
		 */
		read_count = libqcow_file_read_buffer_at_offset(
		              file,
		              buffer,
		              QCOW_TEST_FILE_READ_BUFFER_SIZE,
		              media_size - 8,
		              &error );

		QCOW_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) 8 );

		QCOW_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		/* Read buffer beyond media_size boundary
		 */
		read_count = libqcow_file_read_buffer_at_offset(
		              file,
		              buffer,
		              QCOW_TEST_FILE_READ_BUFFER_SIZE,
		              media_size + 8,
		              &error );

		QCOW_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) 0 );

		QCOW_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		/* Read buffer at the last byte of the media
		 */
		read_count = libqcow_file_read_buffer_at_offset(
		              file,
		              buffer,
		              1,
		              media_size - 1,
		              &error );

		QCOW_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) 1 );

		QCOW_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		/* Read buffer at the end of the media
		 */
		read_count = libqcow_file_read_buffer_at_offset(
		              file,
		              buffer,
		              QCOW_TEST_FILE_READ_BUFFER_SIZE,
		              media_size,
		              &error );

		QCOW_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) 0 );

		QCOW_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	/* Stress test read buffer
	 */
	timestamp = time(
	             NULL );

	srand(
	 (unsigned int) timestamp );

	for( test_number = 0;
	     test_number < number_of_tests;
	     test_number++ )
	{
		random_number = rand();

		QCOW_TEST_ASSERT_GREATER_THAN_INT(
		 "random_number",
		 random_number,
		 -1 );

		if( media_size > 0 )
		{
			read_offset = (off64_t) random_number % media_size;
		}
		read_size = (size_t) random_number % QCOW_TEST_FILE_READ_BUFFER_SIZE;

#if defined( QCOW_TEST_FILE_VERBOSE )
		fprintf(
		 stdout,
		 "libqcow_file_read_buffer_at_offset: at offset: %" PRIi64 " (0x%08" PRIx64 ") of size: %" PRIzd "\n",
		 read_offset,
		 read_offset,
		 read_size );
#endif
		read_count = libqcow_file_read_buffer_at_offset(
		              file,
		              buffer,
		              read_size,
		              read_offset,
		              &error );

		remaining_media_size = media_size - read_offset;

		if( read_size > remaining_media_size )
		{
			read_size = (size_t) remaining_media_size;
		}
		QCOW_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) read_size );

		QCOW_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		read_offset += read_count;

		result = libqcow_file_get_offset(
		          file,
		          &offset,
		          &error );

		QCOW_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		QCOW_TEST_ASSERT_EQUAL_INT64(
		 "offset",
		 offset,
		 read_offset );

		QCOW_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	/* Test error cases
	 */
	read_count = libqcow_file_read_buffer_at_offset(
	              NULL,
	              buffer,
	              QCOW_TEST_FILE_READ_BUFFER_SIZE,
	              0,
	              &error );

	QCOW_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	read_count = libqcow_file_read_buffer_at_offset(
	              file,
	              NULL,
	              QCOW_TEST_FILE_READ_BUFFER_SIZE,
	              0,
	              &error );

	QCOW_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	read_count = libqcow_file_read_buffer_at_offset(
	              file,
	              buffer,
	              (size_t) SSIZE_MAX + 1,
	              0,
	              &error );

	QCOW_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	read_count = libqcow_file_read_buffer_at_offset(
	              file,
	              buffer,
	              QCOW_TEST_FILE_READ_BUFFER_SIZE,
	              -1,
	              &error );

	QCOW_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

#if defined( HAVE_QCOW_TEST_RWLOCK_HOOK )

	/* Test libqcow_file_read_buffer_at_offset with pthread_rwlock_wrlock failing in libcthreads_read_write_lock_grab_for_write
	 */
	qcow_test_pthread_rwlock_wrlock_attempts_before_fail = 0;

	read_count = libqcow_file_read_buffer_at_offset(
	              file,
	              buffer,
	              QCOW_TEST_FILE_READ_BUFFER_SIZE,
	              0,
	              &error );

	if( qcow_test_pthread_rwlock_wrlock_attempts_before_fail != -1 )
	{
		qcow_test_pthread_rwlock_wrlock_attempts_before_fail = -1;
	}
	else
	{
		QCOW_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) -1 );

		QCOW_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );
	}
#if defined( HAVE_PTHREAD_RWLOCK_UNLOCK_HOOK )

	/* Test libqcow_file_read_buffer_at_offset with pthread_rwlock_unlock failing in libcthreads_read_write_lock_release_for_write
	 */
/* TODO flaky test disabled for now
	qcow_test_pthread_rwlock_unlock_attempts_before_fail = 0;

	read_count = libqcow_file_read_buffer_at_offset(
	              file,
	              buffer,
	              QCOW_TEST_FILE_READ_BUFFER_SIZE,
	              0,
	              &error );

	if( qcow_test_pthread_rwlock_unlock_attempts_before_fail != -1 )
	{
		qcow_test_pthread_rwlock_unlock_attempts_before_fail = -1;
	}
	else
	{
		QCOW_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) -1 );

		QCOW_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );
	}
*/
#endif /* defined( HAVE_PTHREAD_RWLOCK_UNLOCK_HOOK ) */
#endif /* defined( HAVE_QCOW_TEST_RWLOCK_HOOK ) */

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Tests the libqcow_file_seek_offset function
 * Returns 1 if successful or 0 if not
 */
int qcow_test_file_seek_offset(
     libqcow_file_t *file )
{
	libcerror_error_t *error = NULL;
	size64_t size            = 0;
	off64_t offset           = 0;

	/* Test regular cases
	 */
	offset = libqcow_file_seek_offset(
	          file,
	          0,
	          SEEK_END,
	          &error );

	QCOW_TEST_ASSERT_NOT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) -1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	size = (size64_t) offset;

	offset = libqcow_file_seek_offset(
	          file,
	          1024,
	          SEEK_SET,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) 1024 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	offset = libqcow_file_seek_offset(
	          file,
	          -512,
	          SEEK_CUR,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) 512 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	offset = libqcow_file_seek_offset(
	          file,
	          (off64_t) ( size + 512 ),
	          SEEK_SET,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) ( size + 512 ) );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Reset offset to 0
	 */
	offset = libqcow_file_seek_offset(
	          file,
	          0,
	          SEEK_SET,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) 0 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	offset = libqcow_file_seek_offset(
	          NULL,
	          0,
	          SEEK_SET,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) -1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	offset = libqcow_file_seek_offset(
	          file,
	          -1,
	          SEEK_SET,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) -1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	offset = libqcow_file_seek_offset(
	          file,
	          -1,
	          SEEK_CUR,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) -1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	offset = libqcow_file_seek_offset(
	          file,
	          (off64_t) ( -1 * ( size + 1 ) ),
	          SEEK_END,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) -1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Test case for a seek offset that overflows when
	 * combined with the current offset (integer overflow regression)
	 */
	offset = libqcow_file_seek_offset(
	          file,
	          (off64_t) INT64_MAX,
	          SEEK_SET,
	          &error );

	QCOW_TEST_ASSERT_NOT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) -1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	offset = libqcow_file_seek_offset(
	          file,
	          1,
	          SEEK_CUR,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) -1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* The file handle must still be usable after a failed seek
	 */
	offset = libqcow_file_seek_offset(
	          file,
	          0,
	          SEEK_SET,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) 0 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

#if defined( HAVE_QCOW_TEST_RWLOCK_HOOK )

	/* Test libqcow_file_seek_offset with pthread_rwlock_wrlock failing in libcthreads_read_write_lock_grab_for_write
	 */
	qcow_test_pthread_rwlock_wrlock_attempts_before_fail = 0;

	offset = libqcow_file_seek_offset(
	          file,
	          0,
	          SEEK_SET,
	          &error );

	if( qcow_test_pthread_rwlock_wrlock_attempts_before_fail != -1 )
	{
		qcow_test_pthread_rwlock_wrlock_attempts_before_fail = -1;
	}
	else
	{
		QCOW_TEST_ASSERT_EQUAL_INT64(
		 "offset",
		 (int64_t) offset,
		 (int64_t) -1 );

		QCOW_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );
	}
#if defined( HAVE_PTHREAD_RWLOCK_UNLOCK_HOOK )

	/* Test libqcow_file_seek_offset with pthread_rwlock_unlock failing in libcthreads_read_write_lock_release_for_write
	 */
	qcow_test_pthread_rwlock_unlock_attempts_before_fail = 0;

	offset = libqcow_file_seek_offset(
	          file,
	          0,
	          SEEK_SET,
	          &error );

	if( qcow_test_pthread_rwlock_unlock_attempts_before_fail != -1 )
	{
		qcow_test_pthread_rwlock_unlock_attempts_before_fail = -1;
	}
	else
	{
		QCOW_TEST_ASSERT_EQUAL_INT64(
		 "offset",
		 (int64_t) offset,
		 (int64_t) -1 );

		QCOW_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );
	}
#endif /* defined( HAVE_PTHREAD_RWLOCK_UNLOCK_HOOK ) */
#endif /* defined( HAVE_QCOW_TEST_RWLOCK_HOOK ) */

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Tests the libqcow_file_get_offset function
 * Returns 1 if successful or 0 if not
 */
int qcow_test_file_get_offset(
     libqcow_file_t *file )
{
	libcerror_error_t *error = NULL;
	off64_t offset           = 0;
	int result               = 0;

	/* Test regular cases
	 */
	result = libqcow_file_get_offset(
	          file,
	          &offset,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libqcow_file_get_offset(
	          NULL,
	          &offset,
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

	result = libqcow_file_get_offset(
	          file,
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

#if defined( HAVE_QCOW_TEST_RWLOCK_HOOK )

	/* Test libqcow_file_get_offset with pthread_rwlock_rdlock failing in libcthreads_read_write_lock_grab_for_read
	 */
	qcow_test_pthread_rwlock_rdlock_attempts_before_fail = 0;

	result = libqcow_file_get_offset(
	          file,
	          &offset,
	          &error );

	if( qcow_test_pthread_rwlock_rdlock_attempts_before_fail != -1 )
	{
		qcow_test_pthread_rwlock_rdlock_attempts_before_fail = -1;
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
#if defined( HAVE_PTHREAD_RWLOCK_UNLOCK_HOOK )

	/* Test libqcow_file_get_offset with pthread_rwlock_unlock failing in libcthreads_read_write_lock_release_for_read
	 */
	qcow_test_pthread_rwlock_unlock_attempts_before_fail = 0;

	result = libqcow_file_get_offset(
	          file,
	          &offset,
	          &error );

	if( qcow_test_pthread_rwlock_unlock_attempts_before_fail != -1 )
	{
		qcow_test_pthread_rwlock_unlock_attempts_before_fail = -1;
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
#endif /* defined( HAVE_PTHREAD_RWLOCK_UNLOCK_HOOK ) */
#endif /* defined( HAVE_QCOW_TEST_RWLOCK_HOOK ) */

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Tests the libqcow_file_get_media_size function
 * Returns 1 if successful or 0 if not
 */
int qcow_test_file_get_media_size(
     libqcow_file_t *file )
{
	libcerror_error_t *error      = NULL;
	libqcow_file_t *unopened_file = NULL;
	size64_t media_size           = 0;
	int result                    = 0;

	/* Test regular cases
	 */
	result = libqcow_file_get_media_size(
	          file,
	          &media_size,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libqcow_file_get_media_size(
	          NULL,
	          &media_size,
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

	result = libqcow_file_get_media_size(
	          file,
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

#if defined( HAVE_QCOW_TEST_RWLOCK_HOOK )

	/* Test libqcow_file_get_media_size with pthread_rwlock_rdlock failing in libcthreads_read_write_lock_grab_for_read
	 */
	qcow_test_pthread_rwlock_rdlock_attempts_before_fail = 0;

	result = libqcow_file_get_media_size(
	          file,
	          &media_size,
	          &error );

	if( qcow_test_pthread_rwlock_rdlock_attempts_before_fail != -1 )
	{
		qcow_test_pthread_rwlock_rdlock_attempts_before_fail = -1;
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
#if defined( HAVE_PTHREAD_RWLOCK_UNLOCK_HOOK )

	/* Test libqcow_file_get_media_size with pthread_rwlock_unlock failing in libcthreads_read_write_lock_release_for_read
	 */
	qcow_test_pthread_rwlock_unlock_attempts_before_fail = 0;

	result = libqcow_file_get_media_size(
	          file,
	          &media_size,
	          &error );

	if( qcow_test_pthread_rwlock_unlock_attempts_before_fail != -1 )
	{
		qcow_test_pthread_rwlock_unlock_attempts_before_fail = -1;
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
#endif /* defined( HAVE_PTHREAD_RWLOCK_UNLOCK_HOOK ) */
#endif /* defined( HAVE_QCOW_TEST_RWLOCK_HOOK ) */

	/* Test error cases with a file that has not been opened
	 */
	result = libqcow_file_initialize(
	          &unopened_file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "unopened_file",
	 unopened_file );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libqcow_file_get_media_size(
	          unopened_file,
	          &media_size,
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

	result = libqcow_file_free(
	          &unopened_file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "unopened_file",
	 unopened_file );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( unopened_file != NULL )
	{
		libqcow_file_free(
		 &unopened_file,
		 NULL );
	}
	return( 0 );
}

/* Tests the libqcow_file_get_format_version function
 * Returns 1 if successful or 0 if not
 */
int qcow_test_file_get_format_version(
     libqcow_file_t *file )
{
	libcerror_error_t *error      = NULL;
	libqcow_file_t *unopened_file = NULL;
	uint32_t format_version       = 0;
	int result                    = 0;

	/* Test regular cases
	 */
	result = libqcow_file_get_format_version(
	          file,
	          &format_version,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libqcow_file_get_format_version(
	          NULL,
	          &format_version,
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

	result = libqcow_file_get_format_version(
	          file,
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

	/* Test error cases with a file that has not been opened
	 */
	result = libqcow_file_initialize(
	          &unopened_file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "unopened_file",
	 unopened_file );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libqcow_file_get_format_version(
	          unopened_file,
	          &format_version,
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

	result = libqcow_file_free(
	          &unopened_file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "unopened_file",
	 unopened_file );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( unopened_file != NULL )
	{
		libqcow_file_free(
		 &unopened_file,
		 NULL );
	}
	return( 0 );
}

/* Tests the libqcow_file_get_encryption_method function
 * Returns 1 if successful or 0 if not
 */
int qcow_test_file_get_encryption_method(
     libqcow_file_t *file )
{
	libcerror_error_t *error      = NULL;
	libqcow_file_t *unopened_file = NULL;
	uint32_t encryption_method    = 0;
	int result                    = 0;

	/* Test regular cases
	 */
	result = libqcow_file_get_encryption_method(
	          file,
	          &encryption_method,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libqcow_file_get_encryption_method(
	          NULL,
	          &encryption_method,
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

	result = libqcow_file_get_encryption_method(
	          file,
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

	/* Test error cases with a file that has not been opened
	 */
	result = libqcow_file_initialize(
	          &unopened_file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "unopened_file",
	 unopened_file );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libqcow_file_get_encryption_method(
	          unopened_file,
	          &encryption_method,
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

	result = libqcow_file_free(
	          &unopened_file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "unopened_file",
	 unopened_file );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( unopened_file != NULL )
	{
		libqcow_file_free(
		 &unopened_file,
		 NULL );
	}
	return( 0 );
}

/* Tests the libqcow_file_set_utf8_password function
 * Returns 1 if successful or 0 if not
 */
int qcow_test_file_set_utf8_password(
     libqcow_file_t *opened_file )
{
	uint8_t password[ 16 ]   = "0123456789abcdef";

	libcerror_error_t *error = NULL;
	libqcow_file_t *file     = NULL;
	int result               = 0;

#if defined( HAVE_QCOW_TEST_MEMORY )
	int number_of_memset_fail_tests = 1;
	int test_number                 = 0;
#endif

	/* Initialize test
	 */
	result = libqcow_file_initialize(
	          &file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "file",
	 file );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test regular cases
	 */
	result = libqcow_file_set_utf8_password(
	          file,
	          password,
	          16,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libqcow_file_set_utf8_password(
	          NULL,
	          password,
	          16,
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

	result = libqcow_file_set_utf8_password(
	          file,
	          NULL,
	          16,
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

	if( opened_file != NULL )
	{
		result = libqcow_file_set_utf8_password(
		          opened_file,
		          password,
		          16,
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
	}
#if defined( HAVE_QCOW_TEST_MEMORY )

	for( test_number = 0;
	     test_number < number_of_memset_fail_tests;
	     test_number++ )
	{
		/* Test libqcow_file_set_utf8_password with memset failing
		 */
		qcow_test_memset_attempts_before_fail = test_number;

		result = libqcow_file_set_utf8_password(
		          file,
		          password,
		          16,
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
	}
#endif /* defined( HAVE_QCOW_TEST_MEMORY ) */

	/* Clean up
	 */
	result = libqcow_file_free(
	          &file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "file",
	 file );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file != NULL )
	{
		libqcow_file_free(
		 &file,
		 NULL );
	}
	return( 0 );
}

/* Tests the libqcow_file_set_utf16_password function
 * Returns 1 if successful or 0 if not
 */
int qcow_test_file_set_utf16_password(
     libqcow_file_t *opened_file )
{
	uint16_t password[ 16 ]  = {
		'0', '1', '2', '3', '4', '5', '6', '7',
		'8', '9', 'a', 'b', 'c', 'd', 'e', 'f' };

	libcerror_error_t *error = NULL;
	libqcow_file_t *file     = NULL;
	int result               = 0;

#if defined( HAVE_QCOW_TEST_MEMORY )
	int number_of_memset_fail_tests = 1;
	int test_number                 = 0;
#endif

	/* Initialize test
	 */
	result = libqcow_file_initialize(
	          &file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "file",
	 file );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test regular cases
	 */
	result = libqcow_file_set_utf16_password(
	          file,
	          password,
	          16,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libqcow_file_set_utf16_password(
	          NULL,
	          password,
	          16,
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

	result = libqcow_file_set_utf16_password(
	          file,
	          NULL,
	          16,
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

	if( opened_file != NULL )
	{
		result = libqcow_file_set_utf16_password(
		          opened_file,
		          password,
		          16,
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
	}
#if defined( HAVE_QCOW_TEST_MEMORY )

	for( test_number = 0;
	     test_number < number_of_memset_fail_tests;
	     test_number++ )
	{
		/* Test libqcow_file_set_utf16_password with memset failing
		 */
		qcow_test_memset_attempts_before_fail = test_number;

		result = libqcow_file_set_utf16_password(
		          file,
		          password,
		          16,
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
	}
#endif /* defined( HAVE_QCOW_TEST_MEMORY ) */

	/* Clean up
	 */
	result = libqcow_file_free(
	          &file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "file",
	 file );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file != NULL )
	{
		libqcow_file_free(
		 &file,
		 NULL );
	}
	return( 0 );
}

/* Tests the libqcow_file_get_number_of_snapshots function
 * Returns 1 if successful or 0 if not
 */
int qcow_test_file_get_number_of_snapshots(
     libqcow_file_t *file )
{
	libcerror_error_t *error  = NULL;
	libqcow_file_t *temp_file = NULL;
	int number_of_snapshots   = 0;
	int result                = 0;

	/* Test regular cases
	 */
	result = libqcow_file_get_number_of_snapshots(
	          file,
	          &number_of_snapshots,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libqcow_file_get_number_of_snapshots(
	          NULL,
	          &number_of_snapshots,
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

	result = libqcow_file_get_number_of_snapshots(
	          file,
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

	result = libqcow_file_initialize(
	          &temp_file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libqcow_file_get_number_of_snapshots(
	          temp_file,
	          &number_of_snapshots,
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

	result = libqcow_file_free(
	          &temp_file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( temp_file != NULL )
	{
		libqcow_file_free(
		 &temp_file,
		 NULL );
	}
	return( 0 );
}

/* Tests synthetic in-memory QCOW v1, v2, v3, compressed, encrypted, and backing images
 * Returns 1 if successful or 0 if not
 */
int qcow_test_file_synthetic_images(
     void )
{
	uint8_t compressed_data[ 31 ]    = {
		0x73, 0x74, 0x72, 0x76, 0x71, 0x75, 0x73, 0xf7,
		0xf0, 0xf4, 0xf2, 0xf6, 0xf1, 0xf5, 0xf3, 0x0f,
		0x08, 0x0c, 0x0a, 0x0e, 0x09, 0x0d, 0x0b, 0x8f,
		0x88, 0x8c, 0x72, 0x1c, 0x11, 0x32, 0x00 };
	uint8_t encrypted_block[ 16 ]    = {
		0x64, 0xd8, 0x75, 0x47, 0xcf, 0x78, 0x1a, 0x84,
		0x5a, 0xa4, 0xb1, 0xe9, 0x07, 0xe8, 0x20, 0x51 };
	uint8_t key_data[ 16 ]           = "0123456789abcdef";
	uint16_t utf16_password[ 16 ]    = {
		'0', '1', '2', '3', '4', '5', '6', '7',
		'8', '9', 'a', 'b', 'c', 'd', 'e', 'f' };
	uint8_t image_data[ 2560 ];
	uint8_t parent_image_data[ 2048 ];
	uint8_t read_buffer[ 512 ];
	uint8_t utf8_filename[ 32 ];
	uint16_t utf16_filename[ 32 ];

	libbfio_handle_t *file_io_handle        = NULL;
	libbfio_handle_t *parent_file_io_handle = NULL;
	libcerror_error_t *error                = NULL;
	libqcow_file_t *file                    = NULL;
	libqcow_file_t *parent_file             = NULL;
	void *memcpy_result                     = NULL;
	void *memset_result                     = NULL;
	off64_t offset                          = 0;
	size64_t media_size                     = 0;
	size_t string_size                      = 0;
	ssize_t read_count                      = 0;
	uint32_t encryption_method              = 0;
	uint32_t format_version                 = 0;
	int data_index                          = 0;
	int number_of_snapshots                 = 0;
	int result                              = 0;

#if defined( HAVE_QCOW_TEST_MEMORY )
	int number_of_malloc_fail_tests         = 14;
	int test_number                         = 0;
#endif

	/* -------------------------------------------------------------------------
	 * Test 1: Synthetic QCOW v2 with backing filename, uncompressed cluster,
	 * compressed cluster, sparse cluster, and parent file fallback
	 * ------------------------------------------------------------------------- */
	memset_result = memory_set(
	                 image_data,
	                 0,
	                 sizeof( image_data ) );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "memset_result",
	 memset_result );

	byte_stream_copy_from_uint32_big_endian(
	 &( image_data[ 0 ] ),
	 0x514649fbUL );
	byte_stream_copy_from_uint32_big_endian(
	 &( image_data[ 4 ] ),
	 2 );
	byte_stream_copy_from_uint64_big_endian(
	 &( image_data[ 8 ] ),
	 (uint64_t) 128 );
	byte_stream_copy_from_uint32_big_endian(
	 &( image_data[ 16 ] ),
	 12 );
	byte_stream_copy_from_uint32_big_endian(
	 &( image_data[ 20 ] ),
	 9 );
	byte_stream_copy_from_uint64_big_endian(
	 &( image_data[ 24 ] ),
	 (uint64_t) 2048 );
	byte_stream_copy_from_uint32_big_endian(
	 &( image_data[ 36 ] ),
	 1 );
	byte_stream_copy_from_uint64_big_endian(
	 &( image_data[ 40 ] ),
	 (uint64_t) 512 );

	memcpy_result = memory_copy(
	                 &( image_data[ 128 ] ),
	                 "parent.qcow2",
	                 12 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "memcpy_result",
	 memcpy_result );

	/* L1[ 0 ] -> L2 table at offset 1024
	 */
	byte_stream_copy_from_uint64_big_endian(
	 &( image_data[ 512 ] ),
	 (uint64_t) 1024 );

	/* L2[ 0 ] -> uncompressed cluster at offset 1536
	 */
	byte_stream_copy_from_uint64_big_endian(
	 &( image_data[ 1024 ] ),
	 (uint64_t) 1536 );

	/* L2[ 1 ] -> compressed cluster at offset 2048 (1 sector)
	 */
	byte_stream_copy_from_uint64_big_endian(
	 &( image_data[ 1032 ] ),
	 ( (uint64_t) 1ULL << 62 ) | 2048 );

	memset_result = memory_set(
	                 &( image_data[ 1536 ] ),
	                 0x41,
	                 512 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "memset_result",
	 memset_result );

	memcpy_result = memory_copy(
	                 &( image_data[ 2048 ] ),
	                 compressed_data,
	                 sizeof( compressed_data ) );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "memcpy_result",
	 memcpy_result );
	result = qcow_test_open_file_io_handle(
	          &file_io_handle,
	          image_data,
	          sizeof( image_data ),
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libqcow_file_initialize(
	          &file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases on unopened file for backing filename and parent file
	 */
	result = libqcow_file_get_utf8_backing_filename_size(
	          NULL,
	          &string_size,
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

	result = libqcow_file_get_utf8_backing_filename_size(
	          file,
	          &string_size,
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

	result = libqcow_file_get_utf8_backing_filename(
	          NULL,
	          utf8_filename,
	          sizeof( utf8_filename ),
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

	result = libqcow_file_get_utf8_backing_filename(
	          file,
	          utf8_filename,
	          sizeof( utf8_filename ),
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

	result = libqcow_file_get_utf16_backing_filename_size(
	          NULL,
	          &string_size,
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

	result = libqcow_file_get_utf16_backing_filename_size(
	          file,
	          &string_size,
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

	result = libqcow_file_get_utf16_backing_filename(
	          NULL,
	          utf16_filename,
	          32,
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

	result = libqcow_file_get_utf16_backing_filename(
	          file,
	          utf16_filename,
	          32,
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

	/* Open synthetic QCOW v2 image
	 */
	result = libqcow_file_open_file_io_handle(
	          file,
	          file_io_handle,
	          LIBQCOW_OPEN_READ,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libqcow_file_get_format_version(
	          file,
	          &format_version,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_EQUAL_UINT32(
	 "format_version",
	 format_version,
	 2 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libqcow_file_get_media_size(
	          file,
	          &media_size,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_EQUAL_UINT64(
	 "media_size",
	 media_size,
	 (uint64_t) 2048 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libqcow_file_get_number_of_snapshots(
	          file,
	          &number_of_snapshots,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "number_of_snapshots",
	 number_of_snapshots,
	 0 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test UTF-8 and UTF-16 backing filename getters
	 */
	result = libqcow_file_get_utf8_backing_filename_size(
	          file,
	          &string_size,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_EQUAL_SIZE(
	 "string_size",
	 string_size,
	 (size_t) 13 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libqcow_file_get_utf8_backing_filename_size(
	          file,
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

	result = libqcow_file_get_utf8_backing_filename(
	          file,
	          utf8_filename,
	          sizeof( utf8_filename ),
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = memory_compare(
	          utf8_filename,
	          "parent.qcow2",
	          13 );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = libqcow_file_get_utf8_backing_filename(
	          file,
	          utf8_filename,
	          4,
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

	result = libqcow_file_get_utf16_backing_filename_size(
	          file,
	          &string_size,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_EQUAL_SIZE(
	 "string_size",
	 string_size,
	 (size_t) 13 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libqcow_file_get_utf16_backing_filename_size(
	          file,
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

	result = libqcow_file_get_utf16_backing_filename(
	          file,
	          utf16_filename,
	          32,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	QCOW_TEST_ASSERT_EQUAL_UINT16(
	 "utf16_filename[ 0 ]",
	 utf16_filename[ 0 ],
	 (uint16_t) 'p' );

	result = libqcow_file_get_utf16_backing_filename(
	          file,
	          utf16_filename,
	          4,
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

	/* Reading a file with a backing filename before setting parent_file fails
	 */
	read_count = libqcow_file_read_buffer_at_offset(
	              file,
	              read_buffer,
	              512,
	              0,
	              &error );

	QCOW_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Seeking a file with a backing filename before setting parent_file fails
	 */
	offset = libqcow_file_seek_offset(
	          file,
	          0,
	          SEEK_SET,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) -1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Build synthetic parent QCOW v2 image with cluster 2 = 0x55
	 */
	memset_result = memory_set(
	                 parent_image_data,
	                 0,
	                 sizeof( parent_image_data ) );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "memset_result",
	 memset_result );

	byte_stream_copy_from_uint32_big_endian(
	 &( parent_image_data[ 0 ] ),
	 0x514649fbUL );
	byte_stream_copy_from_uint32_big_endian(
	 &( parent_image_data[ 4 ] ),
	 2 );
	byte_stream_copy_from_uint32_big_endian(
	 &( parent_image_data[ 20 ] ),
	 9 );
	byte_stream_copy_from_uint64_big_endian(
	 &( parent_image_data[ 24 ] ),
	 (uint64_t) 2048 );
	byte_stream_copy_from_uint32_big_endian(
	 &( parent_image_data[ 36 ] ),
	 1 );
	byte_stream_copy_from_uint64_big_endian(
	 &( parent_image_data[ 40 ] ),
	 (uint64_t) 512 );
	byte_stream_copy_from_uint64_big_endian(
	 &( parent_image_data[ 512 ] ),
	 (uint64_t) 1024 );
	byte_stream_copy_from_uint64_big_endian(
	 &( parent_image_data[ 1040 ] ),
	 (uint64_t) 1536 );

	memset_result = memory_set(
	                 &( parent_image_data[ 1536 ] ),
	                 0x55,
	                 512 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "memset_result",
	 memset_result );
	result = qcow_test_open_file_io_handle(
	          &parent_file_io_handle,
	          parent_image_data,
	          sizeof( parent_image_data ),
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libqcow_file_initialize(
	          &parent_file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libqcow_file_open_file_io_handle(
	          parent_file,
	          parent_file_io_handle,
	          LIBQCOW_OPEN_READ,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test backing filename getters on file WITHOUT backing filename -> 0
	 */
	result = libqcow_file_get_utf8_backing_filename_size(
	          parent_file,
	          &string_size,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libqcow_file_get_utf8_backing_filename(
	          parent_file,
	          utf8_filename,
	          sizeof( utf8_filename ),
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libqcow_file_get_utf16_backing_filename_size(
	          parent_file,
	          &string_size,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libqcow_file_get_utf16_backing_filename(
	          parent_file,
	          utf16_filename,
	          32,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test libqcow_file_set_parent_file error cases and regular case
	 */
	result = libqcow_file_set_parent_file(
	          NULL,
	          parent_file,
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

	result = libqcow_file_set_parent_file(
	          file,
	          NULL,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libqcow_file_set_parent_file(
	          file,
	          parent_file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Read uncompressed cluster 0
	 */
	read_count = libqcow_file_read_buffer_at_offset(
	              file,
	              read_buffer,
	              512,
	              0,
	              &error );

	QCOW_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) 512 );

	QCOW_TEST_ASSERT_EQUAL_UINT8(
	 "read_buffer[ 0 ]",
	 read_buffer[ 0 ],
	 0x41 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Read compressed cluster 1 (256 bytes 'A'..'Z' + 256 zero-padded bytes)
	 */
	read_count = libqcow_file_read_buffer_at_offset(
	              file,
	              read_buffer,
	              512,
	              512,
	              &error );

	QCOW_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) 512 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	for( data_index = 0;
	     data_index < 256;
	     data_index++ )
	{
		QCOW_TEST_ASSERT_EQUAL_UINT8(
		 "read_buffer[ data_index ]",
		 read_buffer[ data_index ],
		 (uint8_t) ( ( data_index % 26 ) + 'A' ) );
	}
	QCOW_TEST_ASSERT_EQUAL_UINT8(
	 "read_buffer[ 256 ]",
	 read_buffer[ 256 ],
	 0x00 );

	/* Read unallocated cluster 2 WITH parent -> reads 0x55 from parent
	 */
	read_count = libqcow_file_read_buffer_at_offset(
	              file,
	              read_buffer,
	              512,
	              1024,
	              &error );

	QCOW_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) 512 );

	QCOW_TEST_ASSERT_EQUAL_UINT8(
	 "read_buffer[ 0 ]",
	 read_buffer[ 0 ],
	 0x55 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Read unallocated cluster 3 (unallocated in both child and parent) -> zeroes
	 */
	read_count = libqcow_file_read_buffer_at_offset(
	              file,
	              read_buffer,
	              512,
	              1536,
	              &error );

	QCOW_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) 512 );

	QCOW_TEST_ASSERT_EQUAL_UINT8(
	 "read_buffer[ 0 ]",
	 read_buffer[ 0 ],
	 0x00 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test SEEK_END and overflow error case in seek_offset
	 */
	offset = libqcow_file_seek_offset(
	          file,
	          -512,
	          SEEK_END,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) 1536 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	offset = libqcow_file_seek_offset(
	          file,
	          (off64_t) INT64_MAX,
	          SEEK_END,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 offset,
	 (int64_t) -1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libqcow_file_close(
	          file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libqcow_file_close(
	          parent_file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libqcow_file_free(
	          &file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libqcow_file_free(
	          &parent_file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = qcow_test_close_file_io_handle(
	          &file_io_handle,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = qcow_test_close_file_io_handle(
	          &parent_file_io_handle,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* -------------------------------------------------------------------------
	 * Test 2: Synthetic AES-128-CBC encrypted QCOW v2 image
	 * ------------------------------------------------------------------------- */
	memset_result = memory_set(
	                 image_data,
	                 0,
	                 2048 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "memset_result",
	 memset_result );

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
	 (uint64_t) 512 );
	byte_stream_copy_from_uint32_big_endian(
	 &( image_data[ 32 ] ),
	 LIBQCOW_ENCRYPTION_METHOD_AES_128_CBC );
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

	memcpy_result = memory_copy(
	                 &( image_data[ 1536 ] ),
	                 encrypted_block,
	                 sizeof( encrypted_block ) );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "memcpy_result",
	 memcpy_result );
	result = qcow_test_open_file_io_handle(
	          &file_io_handle,
	          image_data,
	          2048,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Check locked before opening, unlocked after opening
	 */
	result = libqcow_file_initialize(
	          &file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libqcow_file_is_locked(
	          file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libqcow_file_open_file_io_handle(
	          file,
	          file_io_handle,
	          LIBQCOW_OPEN_READ,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libqcow_file_is_locked(
	          file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = libqcow_file_get_encryption_method(
	          file,
	          &encryption_method,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_EQUAL_UINT32(
	 "encryption_method",
	 encryption_method,
	 LIBQCOW_ENCRYPTION_METHOD_AES_128_CBC );

	result = libqcow_file_close(
	          file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* Open with libqcow_file_set_keys -> unlocked and decrypts to 0x42
	 */
	result = libqcow_file_set_keys(
	          file,
	          key_data,
	          16,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libqcow_file_open_file_io_handle(
	          file,
	          file_io_handle,
	          LIBQCOW_OPEN_READ,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libqcow_file_is_locked(
	          file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	read_count = libqcow_file_read_buffer_at_offset(
	              file,
	              read_buffer,
	              512,
	              0,
	              &error );

	QCOW_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) 512 );

	for( data_index = 0;
	     data_index < 16;
	     data_index++ )
	{
		QCOW_TEST_ASSERT_EQUAL_UINT8(
		 "read_buffer[ data_index ]",
		 read_buffer[ data_index ],
		 0x42 );
	}
	result = libqcow_file_close(
	          file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* Open with libqcow_file_set_utf8_password
	 */
	result = libqcow_file_set_utf8_password(
	          file,
	          key_data,
	          16,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libqcow_file_open_file_io_handle(
	          file,
	          file_io_handle,
	          LIBQCOW_OPEN_READ,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	read_count = libqcow_file_read_buffer_at_offset(
	              file,
	              read_buffer,
	              16,
	              0,
	              &error );

	QCOW_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) 16 );

	QCOW_TEST_ASSERT_EQUAL_UINT8(
	 "read_buffer[ 0 ]",
	 read_buffer[ 0 ],
	 0x42 );

	result = libqcow_file_close(
	          file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* Open with libqcow_file_set_utf16_password
	 */
	result = libqcow_file_set_utf16_password(
	          file,
	          utf16_password,
	          16,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libqcow_file_open_file_io_handle(
	          file,
	          file_io_handle,
	          LIBQCOW_OPEN_READ,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	read_count = libqcow_file_read_buffer_at_offset(
	              file,
	              read_buffer,
	              16,
	              0,
	              &error );

	QCOW_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) 16 );

	QCOW_TEST_ASSERT_EQUAL_UINT8(
	 "read_buffer[ 0 ]",
	 read_buffer[ 0 ],
	 0x42 );

	result = libqcow_file_close(
	          file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = libqcow_file_free(
	          &file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = qcow_test_close_file_io_handle(
	          &file_io_handle,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* -------------------------------------------------------------------------
	 * Test 3: Synthetic QCOW v1 image (uncompressed + compressed clusters)
	 * ------------------------------------------------------------------------- */
	memset_result = memory_set(
	                 image_data,
	                 0,
	                 sizeof( image_data ) );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "memset_result",
	 memset_result );

	byte_stream_copy_from_uint32_big_endian(
	 &( image_data[ 0 ] ),
	 0x514649fbUL );
	byte_stream_copy_from_uint32_big_endian(
	 &( image_data[ 4 ] ),
	 1 );
	byte_stream_copy_from_uint64_big_endian(
	 &( image_data[ 24 ] ),
	 (uint64_t) 1024 );
	image_data[ 32 ] = 9;
	image_data[ 33 ] = 6;
	byte_stream_copy_from_uint64_big_endian(
	 &( image_data[ 40 ] ),
	 (uint64_t) 512 );
	byte_stream_copy_from_uint64_big_endian(
	 &( image_data[ 512 ] ),
	 (uint64_t) 1024 );
	byte_stream_copy_from_uint64_big_endian(
	 &( image_data[ 1024 ] ),
	 (uint64_t) 1536 );
	byte_stream_copy_from_uint64_big_endian(
	 &( image_data[ 1032 ] ),
	 ( (uint64_t) 1ULL << 63 ) | ( (uint64_t) sizeof( compressed_data ) << 54 ) | 2048 );

	memset_result = memory_set(
	                 &( image_data[ 1536 ] ),
	                 0x43,
	                 512 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "memset_result",
	 memset_result );

	memcpy_result = memory_copy(
	                 &( image_data[ 2048 ] ),
	                 compressed_data,
	                 sizeof( compressed_data ) );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "memcpy_result",
	 memcpy_result );
	result = qcow_test_open_file_io_handle(
	          &file_io_handle,
	          image_data,
	          sizeof( image_data ),
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libqcow_file_initialize(
	          &file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libqcow_file_open_file_io_handle(
	          file,
	          file_io_handle,
	          LIBQCOW_OPEN_READ,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libqcow_file_get_format_version(
	          file,
	          &format_version,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_EQUAL_UINT32(
	 "format_version",
	 format_version,
	 1 );

	read_count = libqcow_file_read_buffer_at_offset(
	              file,
	              read_buffer,
	              512,
	              0,
	              &error );

	QCOW_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) 512 );

	QCOW_TEST_ASSERT_EQUAL_UINT8(
	 "read_buffer[ 0 ]",
	 read_buffer[ 0 ],
	 0x43 );

	read_count = libqcow_file_read_buffer_at_offset(
	              file,
	              read_buffer,
	              512,
	              512,
	              &error );

	QCOW_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) 512 );

	QCOW_TEST_ASSERT_EQUAL_UINT8(
	 "read_buffer[ 0 ]",
	 read_buffer[ 0 ],
	 'A' );

	result = libqcow_file_close(
	          file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = libqcow_file_free(
	          &file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = qcow_test_close_file_io_handle(
	          &file_io_handle,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* -------------------------------------------------------------------------
	 * Test 4: Synthetic QCOW v3 image (with sparse flag bit) + error cases
	 * ------------------------------------------------------------------------- */
	memset_result = memory_set(
	                 image_data,
	                 0,
	                 2048 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "memset_result",
	 memset_result );

	byte_stream_copy_from_uint32_big_endian(
	 &( image_data[ 0 ] ),
	 0x514649fbUL );
	byte_stream_copy_from_uint32_big_endian(
	 &( image_data[ 4 ] ),
	 3 );
	byte_stream_copy_from_uint32_big_endian(
	 &( image_data[ 20 ] ),
	 9 );
	byte_stream_copy_from_uint64_big_endian(
	 &( image_data[ 24 ] ),
	 (uint64_t) 1024 );
	byte_stream_copy_from_uint32_big_endian(
	 &( image_data[ 36 ] ),
	 1 );
	byte_stream_copy_from_uint64_big_endian(
	 &( image_data[ 40 ] ),
	 (uint64_t) 512 );
	byte_stream_copy_from_uint32_big_endian(
	 &( image_data[ 100 ] ),
	 104 );
	byte_stream_copy_from_uint64_big_endian(
	 &( image_data[ 512 ] ),
	 (uint64_t) 1024 );
	byte_stream_copy_from_uint64_big_endian(
	 &( image_data[ 1024 ] ),
	 (uint64_t) 1536 );
	byte_stream_copy_from_uint64_big_endian(
	 &( image_data[ 1032 ] ),
	 (uint64_t) 1 );

	memset_result = memory_set(
	                 &( image_data[ 1536 ] ),
	                 0x44,
	                 512 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "memset_result",
	 memset_result );
	result = qcow_test_open_file_io_handle(
	          &file_io_handle,
	          image_data,
	          2048,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libqcow_file_initialize(
	          &file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libqcow_file_open_file_io_handle(
	          file,
	          file_io_handle,
	          LIBQCOW_OPEN_READ,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	read_count = libqcow_file_read_buffer_at_offset(
	              file,
	              read_buffer,
	              512,
	              0,
	              &error );

	QCOW_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) 512 );

	QCOW_TEST_ASSERT_EQUAL_UINT8(
	 "read_buffer[ 0 ]",
	 read_buffer[ 0 ],
	 0x44 );

	read_count = libqcow_file_read_buffer_at_offset(
	              file,
	              read_buffer,
	              512,
	              512,
	              &error );

	QCOW_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) 512 );

	QCOW_TEST_ASSERT_EQUAL_UINT8(
	 "read_buffer[ 0 ]",
	 read_buffer[ 0 ],
	 0x00 );

	result = libqcow_file_close(
	          file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* Test invalid cluster block bits in v3 header
	 */
	byte_stream_copy_from_uint32_big_endian(
	 &( image_data[ 20 ] ),
	 8 );

	result = libqcow_file_open_file_io_handle(
	          file,
	          file_io_handle,
	          LIBQCOW_OPEN_READ,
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

	/* Test invalid level1 index bit shift (cluster_bits = 34 -> shift = 65 > 63)
	 */
	byte_stream_copy_from_uint32_big_endian(
	 &( image_data[ 20 ] ),
	 34 );

	result = libqcow_file_open_file_io_handle(
	          file,
	          file_io_handle,
	          LIBQCOW_OPEN_READ,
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

	/* Test invalid level1 table size (0 references)
	 */
	byte_stream_copy_from_uint32_big_endian(
	 &( image_data[ 20 ] ),
	 9 );
	byte_stream_copy_from_uint32_big_endian(
	 &( image_data[ 36 ] ),
	 0 );

	result = libqcow_file_open_file_io_handle(
	          file,
	          file_io_handle,
	          LIBQCOW_OPEN_READ,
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

	/* Test out-of-bounds backing filename read
	 */
	byte_stream_copy_from_uint32_big_endian(
	 &( image_data[ 36 ] ),
	 1 );
	byte_stream_copy_from_uint64_big_endian(
	 &( image_data[ 8 ] ),
	 (uint64_t) 4096 );
	byte_stream_copy_from_uint32_big_endian(
	 &( image_data[ 16 ] ),
	 16 );

	result = libqcow_file_open_file_io_handle(
	          file,
	          file_io_handle,
	          LIBQCOW_OPEN_READ,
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

	/* Test invalid cluster bits in QCOW v2 header
	 */
	byte_stream_copy_from_uint32_big_endian(
	 &( image_data[ 4 ] ),
	 2 );
	byte_stream_copy_from_uint64_big_endian(
	 &( image_data[ 8 ] ),
	 (uint64_t) 0 );
	byte_stream_copy_from_uint32_big_endian(
	 &( image_data[ 16 ] ),
	 0 );
	byte_stream_copy_from_uint32_big_endian(
	 &( image_data[ 20 ] ),
	 8 );

	result = libqcow_file_open_file_io_handle(
	          file,
	          file_io_handle,
	          LIBQCOW_OPEN_READ,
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

	/* Test invalid cluster bits and L2 bits in QCOW v1 header
	 */
	byte_stream_copy_from_uint32_big_endian(
	 &( image_data[ 4 ] ),
	 1 );
	image_data[ 32 ] = 64;
	image_data[ 33 ] = 6;

	result = libqcow_file_open_file_io_handle(
	          file,
	          file_io_handle,
	          LIBQCOW_OPEN_READ,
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

	image_data[ 32 ] = 9;
	image_data[ 33 ] = 64;

	result = libqcow_file_open_file_io_handle(
	          file,
	          file_io_handle,
	          LIBQCOW_OPEN_READ,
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

	/* Test simultaneous encryption and compression error
	 */
	byte_stream_copy_from_uint32_big_endian(
	 &( image_data[ 4 ] ),
	 2 );
	byte_stream_copy_from_uint32_big_endian(
	 &( image_data[ 20 ] ),
	 9 );
	byte_stream_copy_from_uint32_big_endian(
	 &( image_data[ 32 ] ),
	 LIBQCOW_ENCRYPTION_METHOD_AES_128_CBC );
	byte_stream_copy_from_uint32_big_endian(
	 &( image_data[ 36 ] ),
	 1 );
	byte_stream_copy_from_uint64_big_endian(
	 &( image_data[ 40 ] ),
	 (uint64_t) 512 );
	byte_stream_copy_from_uint64_big_endian(
	 &( image_data[ 1024 ] ),
	 ( (uint64_t) 1ULL << 62 ) | 1536 );

	result = libqcow_file_open_file_io_handle(
	          file,
	          file_io_handle,
	          LIBQCOW_OPEN_READ,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	read_count = libqcow_file_read_buffer_at_offset(
	              file,
	              read_buffer,
	              512,
	              0,
	              &error );

	QCOW_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libqcow_file_close(
	          file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* Test compressed cluster out-of-bounds offset and corrupt compressed data
	 */
	byte_stream_copy_from_uint32_big_endian(
	 &( image_data[ 32 ] ),
	 LIBQCOW_ENCRYPTION_METHOD_NONE );
	byte_stream_copy_from_uint64_big_endian(
	 &( image_data[ 1024 ] ),
	 ( (uint64_t) 1ULL << 62 ) | 4096 );
	byte_stream_copy_from_uint64_big_endian(
	 &( image_data[ 1032 ] ),
	 ( (uint64_t) 1ULL << 62 ) | 1536 );

	result = libqcow_file_open_file_io_handle(
	          file,
	          file_io_handle,
	          LIBQCOW_OPEN_READ,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	read_count = libqcow_file_read_buffer_at_offset(
	              file,
	              read_buffer,
	              512,
	              0,
	              &error );

	QCOW_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	read_count = libqcow_file_read_buffer_at_offset(
	              file,
	              read_buffer,
	              512,
	              512,
	              &error );

	QCOW_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libqcow_file_close(
	          file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

#if defined( HAVE_QCOW_TEST_MEMORY )
	/* Test libqcow_file_open_file_io_handle with malloc failing
	 */
	byte_stream_copy_from_uint64_big_endian(
	 &( image_data[ 8 ] ),
	 (uint64_t) 128 );
	byte_stream_copy_from_uint32_big_endian(
	 &( image_data[ 16 ] ),
	 12 );
	byte_stream_copy_from_uint32_big_endian(
	 &( image_data[ 32 ] ),
	 LIBQCOW_ENCRYPTION_METHOD_AES_128_CBC );

	for( test_number = 0;
	     test_number < number_of_malloc_fail_tests;
	     test_number++ )
	{
		qcow_test_malloc_attempts_before_fail = test_number;

		result = libqcow_file_open_file_io_handle(
		          file,
		          file_io_handle,
		          LIBQCOW_OPEN_READ,
		          &error );

		if( qcow_test_malloc_attempts_before_fail != -1 )
		{
			qcow_test_malloc_attempts_before_fail = -1;

			libqcow_file_close(
			 file,
			 NULL );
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
	}
#endif /* defined( HAVE_QCOW_TEST_MEMORY ) */

	result = libqcow_file_free(
	          &file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = qcow_test_close_file_io_handle(
	          &file_io_handle,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file != NULL )
	{
		libqcow_file_free(
		 &file,
		 NULL );
	}
	if( parent_file != NULL )
	{
		libqcow_file_free(
		 &parent_file,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	if( parent_file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &parent_file_io_handle,
		 NULL );
	}
	return( 0 );
}

/* Sets the data of a synthetic image
 * The image contains a level 1 table at offset 512, a level 2 table at offset 1024,
 * an uncompressed cluster at offset 1536, a compressed cluster at offset 2048, only
 * when not encrypted, and a sparse cluster
 * Returns 1 if successful or 0 if not
 */
int qcow_test_file_set_synthetic_image(
     uint8_t *data,
     size_t data_size,
     uint32_t format_version,
     uint32_t number_of_cluster_block_bits,
     uint64_t media_size,
     uint32_t encryption_method )
{
	/* Raw deflate compressed data of the string "a"
	 */
	uint8_t compressed_data[ 3 ] = {
		0x4b, 0x04, 0x00 };

	if( memory_set(
	     data,
	     0,
	     data_size ) == NULL )
	{
		return( 0 );
	}
	data[ 0 ] = 0x51;
	data[ 1 ] = 0x46;
	data[ 2 ] = 0x49;
	data[ 3 ] = 0xfb;

	byte_stream_copy_from_uint32_big_endian(
	 &( data[ 4 ] ),
	 format_version );
	byte_stream_copy_from_uint64_big_endian(
	 &( data[ 24 ] ),
	 media_size );
	byte_stream_copy_from_uint64_big_endian(
	 &( data[ 40 ] ),
	 (uint64_t) 512 );

	if( format_version == 1 )
	{
		data[ 32 ] = (uint8_t) number_of_cluster_block_bits;
		data[ 33 ] = 6;

		byte_stream_copy_from_uint32_big_endian(
		 &( data[ 36 ] ),
		 encryption_method );
	}
	else
	{
		byte_stream_copy_from_uint32_big_endian(
		 &( data[ 20 ] ),
		 number_of_cluster_block_bits );
		byte_stream_copy_from_uint32_big_endian(
		 &( data[ 32 ] ),
		 encryption_method );
		byte_stream_copy_from_uint32_big_endian(
		 &( data[ 36 ] ),
		 1 );
	}
	byte_stream_copy_from_uint64_big_endian(
	 &( data[ 512 ] ),
	 (uint64_t) 1024 );
	byte_stream_copy_from_uint64_big_endian(
	 &( data[ 1024 ] ),
	 (uint64_t) 1536 );

	if( encryption_method == LIBQCOW_ENCRYPTION_METHOD_NONE )
	{
		byte_stream_copy_from_uint64_big_endian(
		 &( data[ 1032 ] ),
		 ( (uint64_t) 1ULL << 62 ) | 2048 );
	}
	if( memory_set(
	     &( data[ 1536 ] ),
	     0x41,
	     512 ) == NULL )
	{
		return( 0 );
	}
	if( memory_copy(
	     &( data[ 2048 ] ),
	     compressed_data,
	     3 ) == NULL )
	{
		return( 0 );
	}
	return( 1 );
}

/* Creates a file and opens it on data
 * Returns 1 if successful or 0 if not
 */
int qcow_test_file_open_data(
     libqcow_file_t **file,
     libbfio_handle_t **file_io_handle,
     uint8_t *data,
     size_t data_size )
{
	libcerror_error_t *error = NULL;

	if( qcow_test_open_file_io_handle(
	     file_io_handle,
	     data,
	     data_size,
	     &error ) != 1 )
	{
		goto on_error;
	}
	if( libqcow_file_initialize(
	     file,
	     &error ) != 1 )
	{
		goto on_error;
	}
	if( libqcow_file_open_file_io_handle(
	     *file,
	     *file_io_handle,
	     LIBQCOW_OPEN_READ,
	     &error ) != 1 )
	{
		goto on_error;
	}
	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_backtrace_fprint(
		 error,
		 stderr );
		libcerror_error_free(
		 &error );
	}
	if( *file != NULL )
	{
		libqcow_file_free(
		 file,
		 NULL );
	}
	if( *file_io_handle != NULL )
	{
		libbfio_handle_free(
		 file_io_handle,
		 NULL );
	}
	return( 0 );
}

/* Frees a file and its file IO handle
 * Returns 1 if successful or 0 if not
 */
int qcow_test_file_close_data(
     libqcow_file_t **file,
     libbfio_handle_t **file_io_handle )
{
	int result = 1;

	if( libqcow_file_free(
	     file,
	     NULL ) != 1 )
	{
		result = 0;
	}
	if( libbfio_handle_free(
	     file_io_handle,
	     NULL ) != 1 )
	{
		result = 0;
	}
	return( result );
}

/* Tests opening images with unsupported header values
 * Returns 1 if successful or 0 if not
 */
int qcow_test_file_open_header_values(
     void )
{
	/* format version, number of cluster block bits, number of level 2 table bits,
	 * number of level 1 table references and media size
	 */
	uint64_t test_values[ 11 ][ 5 ] = {
		{ 1, 64, 6, 0, 2048 },
		{ 1, 9, 64, 0, 2048 },
		{ 1, 20, 10, 0, 2048 },
		{ 1, 41, 23, 0, 2048 },
		{ 1, 0, 1, 0, ( (uint64_t) 1 << 63 ) + 2 },
		{ 1, 0, 25, 0, 2048 },
		{ 2, 28, 0, 1, 2048 },
		{ 3, 28, 0, 1, 2048 },
		{ 3, 8, 0, 1, 2048 },
		{ 3, 64, 0, 1, 2048 },
		{ 2, 9, 0, 0x01000001UL, 2048 } };

	uint8_t image_data[ 2560 ];

	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libqcow_file_t *file             = NULL;
	int result                       = 0;
	int test_number                  = 0;

	result = libqcow_file_initialize(
	          &file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	for( test_number = 0;
	     test_number < 11;
	     test_number++ )
	{
		result = qcow_test_file_set_synthetic_image(
		          image_data,
		          sizeof( image_data ),
		          (uint32_t) test_values[ test_number ][ 0 ],
		          (uint32_t) test_values[ test_number ][ 1 ],
		          test_values[ test_number ][ 4 ],
		          LIBQCOW_ENCRYPTION_METHOD_NONE );

		QCOW_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		if( test_values[ test_number ][ 0 ] == 1 )
		{
			image_data[ 33 ] = (uint8_t) test_values[ test_number ][ 2 ];
		}
		else
		{
			byte_stream_copy_from_uint32_big_endian(
			 &( image_data[ 36 ] ),
			 (uint32_t) test_values[ test_number ][ 3 ] );

			if( test_values[ test_number ][ 0 ] == 3 )
			{
				byte_stream_copy_from_uint32_big_endian(
				 &( image_data[ 100 ] ),
				 104 );
			}
		}
		result = qcow_test_open_file_io_handle(
		          &file_io_handle,
		          image_data,
		          sizeof( image_data ),
		          &error );

		QCOW_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = libqcow_file_open_file_io_handle(
		          file,
		          file_io_handle,
		          LIBQCOW_OPEN_READ,
		          &error );

		QCOW_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		QCOW_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		QCOW_TEST_ASSERT_EQUAL_INT(
		 "error_matches",
		 libcerror_error_matches(
		  error,
		  LIBCERROR_ERROR_DOMAIN_RUNTIME,
		  LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS ),
		 1 );

		libcerror_error_free(
		 &error );

		QCOW_TEST_ASSERT_IS_NULL(
		 "file_header",
		 ( (libqcow_internal_file_t *) file )->file_header );

		QCOW_TEST_ASSERT_IS_NULL(
		 "file_io_handle",
		 ( (libqcow_internal_file_t *) file )->file_io_handle );

		result = libbfio_handle_free(
		          &file_io_handle,
		          &error );

		QCOW_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );
	}
	result = libqcow_file_free(
	          &file,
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
	if( file != NULL )
	{
		libqcow_file_free(
		 &file,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	return( 0 );
}

/* Tests reading the data of synthetic images
 * Returns 1 if successful or 0 if not
 */
int qcow_test_file_read_data_values(
     void )
{
	uint8_t image_data[ 2560 ];
	uint8_t buffer[ 512 ];

	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libqcow_file_t *file             = NULL;
	ssize_t read_count               = 0;
	int result                       = 0;

	/* The compressed data is smaller than the cluster block
	 * and the remainder of the cluster block is filled with 0-byte values
	 */
	result = qcow_test_file_set_synthetic_image(
	          image_data,
	          sizeof( image_data ),
	          2,
	          9,
	          2048,
	          LIBQCOW_ENCRYPTION_METHOD_NONE );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = qcow_test_file_open_data(
	          &file,
	          &file_io_handle,
	          image_data,
	          sizeof( image_data ) );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	read_count = libqcow_file_read_buffer_at_offset(
	              file,
	              buffer,
	              512,
	              512,
	              &error );

	QCOW_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) 512 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	QCOW_TEST_ASSERT_EQUAL_UINT8(
	 "buffer[ 0 ]",
	 buffer[ 0 ],
	 (uint8_t) 'a' );

	QCOW_TEST_ASSERT_EQUAL_UINT8(
	 "buffer[ 1 ]",
	 buffer[ 1 ],
	 0 );

	QCOW_TEST_ASSERT_EQUAL_UINT8(
	 "buffer[ 511 ]",
	 buffer[ 511 ],
	 0 );

	result = qcow_test_file_close_data(
	          &file,
	          &file_io_handle );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Compressed cluster at an odd offset, that is limited by the size of the file
	 */
	result = qcow_test_file_set_synthetic_image(
	          image_data,
	          sizeof( image_data ),
	          2,
	          9,
	          2048,
	          LIBQCOW_ENCRYPTION_METHOD_NONE );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	byte_stream_copy_from_uint64_big_endian(
	 &( image_data[ 1032 ] ),
	 ( (uint64_t) 3ULL << 61 ) | 2049 );

	image_data[ 2049 ] = 0x4b;
	image_data[ 2050 ] = 0x04;
	image_data[ 2051 ] = 0x00;

	result = qcow_test_file_open_data(
	          &file,
	          &file_io_handle,
	          image_data,
	          2052 );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	read_count = libqcow_file_read_buffer_at_offset(
	              file,
	              buffer,
	              512,
	              512,
	              &error );

	QCOW_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) 512 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	QCOW_TEST_ASSERT_EQUAL_UINT8(
	 "buffer[ 0 ]",
	 buffer[ 0 ],
	 (uint8_t) 'a' );

	result = qcow_test_file_close_data(
	          &file,
	          &file_io_handle );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* The file is cut in the middle of the last cluster
	 */
	result = qcow_test_file_set_synthetic_image(
	          image_data,
	          sizeof( image_data ),
	          2,
	          9,
	          2048,
	          LIBQCOW_ENCRYPTION_METHOD_NONE );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = qcow_test_file_open_data(
	          &file,
	          &file_io_handle,
	          image_data,
	          1636 );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	read_count = libqcow_file_read_buffer_at_offset(
	              file,
	              buffer,
	              512,
	              0,
	              &error );

	QCOW_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) 100 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	QCOW_TEST_ASSERT_EQUAL_UINT8(
	 "buffer[ 99 ]",
	 buffer[ 99 ],
	 0x41 );

	read_count = libqcow_file_read_buffer_at_offset(
	              file,
	              buffer,
	              512,
	              200,
	              &error );

	QCOW_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = qcow_test_file_close_data(
	          &file,
	          &file_io_handle );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* A compressed cluster in a version 1 image that exceeds the size of the file
	 */
	result = qcow_test_file_set_synthetic_image(
	          image_data,
	          sizeof( image_data ),
	          1,
	          9,
	          2048,
	          LIBQCOW_ENCRYPTION_METHOD_NONE );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	byte_stream_copy_from_uint64_big_endian(
	 &( image_data[ 1032 ] ),
	 ( (uint64_t) 1ULL << 63 ) | ( (uint64_t) 100 << 54 ) | 2048 );

	result = qcow_test_file_open_data(
	          &file,
	          &file_io_handle,
	          image_data,
	          2051 );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	read_count = libqcow_file_read_buffer_at_offset(
	              file,
	              buffer,
	              512,
	              512,
	              &error );

	QCOW_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = qcow_test_file_close_data(
	          &file,
	          &file_io_handle );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* A level 2 table offset that exceeds the size of the file
	 */
	result = qcow_test_file_set_synthetic_image(
	          image_data,
	          sizeof( image_data ),
	          2,
	          9,
	          2048,
	          LIBQCOW_ENCRYPTION_METHOD_NONE );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	byte_stream_copy_from_uint64_big_endian(
	 &( image_data[ 512 ] ),
	 (uint64_t) 0x40000000UL );

	result = qcow_test_file_open_data(
	          &file,
	          &file_io_handle,
	          image_data,
	          sizeof( image_data ) );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	read_count = libqcow_file_read_buffer_at_offset(
	              file,
	              buffer,
	              16,
	              0,
	              &error );

	QCOW_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = qcow_test_file_close_data(
	          &file,
	          &file_io_handle );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* An encrypted cluster that is not a multitude of the AES block size
	 */
	result = qcow_test_file_set_synthetic_image(
	          image_data,
	          sizeof( image_data ),
	          2,
	          9,
	          2048,
	          LIBQCOW_ENCRYPTION_METHOD_AES_128_CBC );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = qcow_test_file_open_data(
	          &file,
	          &file_io_handle,
	          image_data,
	          1636 );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	read_count = libqcow_file_read_buffer_at_offset(
	              file,
	              buffer,
	              16,
	              0,
	              &error );

	QCOW_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = qcow_test_file_close_data(
	          &file,
	          &file_io_handle );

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
	if( file != NULL )
	{
		libqcow_file_free(
		 &file,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	return( 0 );
}

/* Tests opening and closing a file with a failing file IO handle
 * Returns 1 if successful or 0 if not
 */
int qcow_test_file_failing_file_io_handle(
     void )
{
	qcow_test_bfio_handle_t io_handle;

	uint8_t image_data[ 2560 ];

	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libqcow_file_t *file             = NULL;
	int result                       = 0;
	int test_number                  = 0;

	result = qcow_test_file_set_synthetic_image(
	          image_data,
	          sizeof( image_data ),
	          2,
	          9,
	          2048,
	          LIBQCOW_ENCRYPTION_METHOD_NONE );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test libqcow_file_open_file_io_handle with failing is open, get size
	 * and an empty file
	 */
	for( test_number = 0;
	     test_number < 3;
	     test_number++ )
	{
		io_handle.data          = image_data;
		io_handle.data_size     = ( test_number == 2 ) ? 0 : (size64_t) sizeof( image_data );
		io_handle.offset        = 0;
		io_handle.is_open       = 0;
		io_handle.fail_is_open  = ( test_number == 0 ) ? 1 : 0;
		io_handle.fail_close    = 0;
		io_handle.fail_get_size = ( test_number == 1 ) ? 1 : 0;

		result = qcow_test_bfio_handle_initialize(
		          &file_io_handle,
		          &io_handle,
		          &error );

		QCOW_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = libqcow_file_initialize(
		          &file,
		          &error );

		QCOW_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = libqcow_file_open_file_io_handle(
		          file,
		          file_io_handle,
		          LIBQCOW_OPEN_READ,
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

		result = libqcow_file_free(
		          &file,
		          &error );

		QCOW_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		/* libbfio_handle_free determines if the handle is open
		 */
		io_handle.fail_is_open = 0;

		result = libbfio_handle_free(
		          &file_io_handle,
		          &error );

		QCOW_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );
	}
	/* Test libqcow_file_close and libqcow_file_free with a failing close
	 */
	for( test_number = 0;
	     test_number < 2;
	     test_number++ )
	{
		io_handle.data_size     = sizeof( image_data );
		io_handle.is_open       = 0;
		io_handle.fail_is_open  = 0;
		io_handle.fail_close    = 1;
		io_handle.fail_get_size = 0;

		result = qcow_test_bfio_handle_initialize(
		          &file_io_handle,
		          &io_handle,
		          &error );

		QCOW_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = libqcow_file_initialize(
		          &file,
		          &error );

		QCOW_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = libqcow_file_open_file_io_handle(
		          file,
		          file_io_handle,
		          LIBQCOW_OPEN_READ,
		          &error );

		QCOW_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		if( test_number == 0 )
		{
			result = libqcow_file_close(
			          file,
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
		}
		result = libqcow_file_free(
		          &file,
		          &error );

		QCOW_TEST_ASSERT_IS_NULL(
		 "file",
		 file );

		if( test_number == 0 )
		{
			QCOW_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );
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
		result = libbfio_handle_free(
		          &file_io_handle,
		          &error );

		QCOW_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );
	}
	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file != NULL )
	{
		libqcow_file_free(
		 &file,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	return( 0 );
}

/* Checks that a function failed with an error and frees the error
 * Returns 1 if successful or 0 if not
 */
int qcow_test_file_check_error(
     int result,
     libcerror_error_t **error )
{
	if( ( result != -1 )
	 || ( *error == NULL ) )
	{
		return( 0 );
	}
	libcerror_error_free(
	 error );

	return( 1 );
}

#define QCOW_TEST_FILE_ASSERT_FAILS( function_call ) \
	result = (int) function_call; \
\
	QCOW_TEST_ASSERT_EQUAL_INT( \
	 "check_error", \
	 qcow_test_file_check_error( result, &error ), \
	 1 );

/* Tests the public functions on files in the wrong state
 * Returns 1 if successful or 0 if not
 */
int qcow_test_file_invalid_state(
     void )
{
	uint8_t image_data[ 2560 ];
	uint8_t buffer[ 16 ];

	libbfio_handle_t *file_io_handle        = NULL;
	libcerror_error_t *error                = NULL;
	libqcow_file_t *file                    = NULL;
	libqcow_file_t *parent_file             = NULL;
	off64_t offset                          = 0;
	ssize_t read_count                      = 0;
	int result                              = 0;

	result = libqcow_file_initialize(
	          &parent_file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test functions on a file that is not open
	 */
	QCOW_TEST_FILE_ASSERT_FAILS(
	 libqcow_file_read_buffer(
	  parent_file,
	  buffer,
	  16,
	  &error ) )

	QCOW_TEST_FILE_ASSERT_FAILS(
	 libqcow_file_read_buffer_at_offset(
	  parent_file,
	  buffer,
	  16,
	  0,
	  &error ) )

	QCOW_TEST_FILE_ASSERT_FAILS(
	 libqcow_file_seek_offset(
	  parent_file,
	  0,
	  SEEK_SET,
	  &error ) )

	QCOW_TEST_FILE_ASSERT_FAILS(
	 libqcow_file_get_offset(
	  parent_file,
	  &offset,
	  &error ) )

	result = qcow_test_file_set_synthetic_image(
	          image_data,
	          sizeof( image_data ),
	          2,
	          9,
	          2048,
	          LIBQCOW_ENCRYPTION_METHOD_NONE );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* The file has a backing filename
	 */
	byte_stream_copy_from_uint64_big_endian(
	 &( image_data[ 8 ] ),
	 (uint64_t) 128 );
	byte_stream_copy_from_uint32_big_endian(
	 &( image_data[ 16 ] ),
	 4 );

	result = qcow_test_file_open_data(
	          &file,
	          &file_io_handle,
	          image_data,
	          sizeof( image_data ) );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test libqcow_file_open_file_io_handle with invalid values
	 */
	QCOW_TEST_FILE_ASSERT_FAILS(
	 libqcow_file_open_file_io_handle(
	  parent_file,
	  NULL,
	  LIBQCOW_OPEN_READ,
	  &error ) )

	QCOW_TEST_FILE_ASSERT_FAILS(
	 libqcow_file_open_file_io_handle(
	  parent_file,
	  file_io_handle,
	  0,
	  &error ) )

	QCOW_TEST_FILE_ASSERT_FAILS(
	 libqcow_file_open_file_io_handle(
	  parent_file,
	  file_io_handle,
	  LIBQCOW_ACCESS_FLAG_WRITE,
	  &error ) )

	/* Reading and seeking require a parent file
	 */
	QCOW_TEST_FILE_ASSERT_FAILS(
	 libqcow_file_read_buffer(
	  file,
	  buffer,
	  16,
	  &error ) )

	QCOW_TEST_FILE_ASSERT_FAILS(
	 libqcow_file_seek_offset(
	  file,
	  0,
	  SEEK_SET,
	  &error ) )

	/* A parent file that is not open cannot be read
	 */
	result = libqcow_file_set_parent_file(
	          file,
	          parent_file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_FILE_ASSERT_FAILS(
	 libqcow_file_set_parent_file(
	  file,
	  parent_file,
	  &error ) )

	/* Sparse cluster block that is read from the parent file
	 */
	read_count = libqcow_file_read_buffer_at_offset(
	              file,
	              buffer,
	              16,
	              1024,
	              &error );

	QCOW_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) -1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = qcow_test_file_close_data(
	          &file,
	          &file_io_handle );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* A file without a backing filename cannot have a parent file
	 */
	byte_stream_copy_from_uint64_big_endian(
	 &( image_data[ 8 ] ),
	 (uint64_t) 0 );

	result = qcow_test_file_open_data(
	          &file,
	          &file_io_handle,
	          image_data,
	          sizeof( image_data ) );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_FILE_ASSERT_FAILS(
	 libqcow_file_set_parent_file(
	  file,
	  parent_file,
	  &error ) )

	result = qcow_test_file_close_data(
	          &file,
	          &file_io_handle );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libqcow_file_free(
	          &parent_file,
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
	if( file != NULL )
	{
		libqcow_file_free(
		 &file,
		 NULL );
	}
	if( parent_file != NULL )
	{
		libqcow_file_free(
		 &parent_file,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	return( 0 );
}

#if defined( HAVE_QCOW_TEST_MEMORY ) && defined( OPTIMIZATION_DISABLED )

/* Tests opening, reading and closing with failing memory functions
 * Returns 1 if successful or 0 if not
 */
int qcow_test_file_failing_memory_functions(
     void )
{
	uint8_t image_data[ 2560 ];
	uint8_t key_data[ 16 ]           = "0123456789abcdef";
	uint8_t buffer[ 2048 ];

	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libqcow_file_t *file             = NULL;
	int *attempts_before_fail        = NULL;
	ssize_t read_count               = 0;
	off64_t offset                   = 0;
	int encryption_index             = 0;
	int function_index               = 0;
	int number_of_functions          = 0;
	int result                       = 0;
	int test_number                  = 0;

	for( encryption_index = 0;
	     encryption_index < 2;
	     encryption_index++ )
	{
		result = qcow_test_file_set_synthetic_image(
		          image_data,
		          sizeof( image_data ),
		          2,
		          9,
		          2048,
		          ( encryption_index == 0 ) ? LIBQCOW_ENCRYPTION_METHOD_NONE : LIBQCOW_ENCRYPTION_METHOD_AES_128_CBC );

		QCOW_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		number_of_functions = ( encryption_index == 0 ) ? 3 : 2;

		/* Add a backing filename
		 */
		byte_stream_copy_from_uint64_big_endian(
		 &( image_data[ 8 ] ),
		 (uint64_t) 128 );
		byte_stream_copy_from_uint32_big_endian(
		 &( image_data[ 16 ] ),
		 4 );

		for( function_index = 0;
		     function_index < number_of_functions;
		     function_index++ )
		{
			if( function_index == 0 )
			{
				attempts_before_fail = &qcow_test_malloc_attempts_before_fail;
			}
			else if( function_index == 1 )
			{
				attempts_before_fail = &qcow_test_memcpy_attempts_before_fail;
			}
			else
			{
				attempts_before_fail = &qcow_test_memset_attempts_before_fail;
			}
			/* Fail every call of the memory function in turn until open succeeds
			 */
			for( test_number = 0;
			     test_number < 256;
			     test_number++ )
			{
				result = qcow_test_open_file_io_handle(
				          &file_io_handle,
				          image_data,
				          sizeof( image_data ),
				          &error );

				QCOW_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 1 );

				result = libqcow_file_initialize(
				          &file,
				          &error );

				QCOW_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 1 );

				result = libqcow_file_set_keys(
				          file,
				          key_data,
				          16,
				          &error );

				QCOW_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 1 );

				*attempts_before_fail = test_number;

				result = libqcow_file_open_file_io_handle(
				          file,
				          file_io_handle,
				          LIBQCOW_OPEN_READ,
				          &error );

				if( *attempts_before_fail != -1 )
				{
					*attempts_before_fail = -1;

					QCOW_TEST_ASSERT_EQUAL_INT(
					 "result",
					 result,
					 1 );

					test_number = 256;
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

					QCOW_TEST_ASSERT_IS_NULL(
					 "file_header",
					 ( (libqcow_internal_file_t *) file )->file_header );
				}
				result = qcow_test_file_close_data(
				          &file,
				          &file_io_handle );

				QCOW_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 1 );
			}
			/* Reading is only tested with an image that is not encrypted
			 */
			if( encryption_index != 0 )
			{
				continue;
			}
			/* Fail every call of the memory function in turn while reading
			 */
			for( test_number = 0;
			     test_number < 256;
			     test_number++ )
			{
				result = qcow_test_open_file_io_handle(
				          &file_io_handle,
				          image_data,
				          sizeof( image_data ),
				          &error );

				QCOW_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 1 );

				/* Without a backing filename the sparse cluster blocks are set with 0-byte values
				 */
				byte_stream_copy_from_uint64_big_endian(
				 &( image_data[ 8 ] ),
				 (uint64_t) 0 );

				result = libqcow_file_initialize(
				          &file,
				          &error );

				QCOW_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 1 );

				result = libqcow_file_open_file_io_handle(
				          file,
				          file_io_handle,
				          LIBQCOW_OPEN_READ,
				          &error );

				QCOW_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 1 );

				/* Read the sparse cluster block first so that the level 2 table is cached
				 */
				read_count = libqcow_file_read_buffer_at_offset(
				              file,
				              buffer,
				              16,
				              1024,
				              &error );

				QCOW_TEST_ASSERT_EQUAL_SSIZE(
				 "read_count",
				 read_count,
				 (ssize_t) 16 );

				offset = libqcow_file_seek_offset(
				          file,
				          0,
				          SEEK_SET,
				          &error );

				QCOW_TEST_ASSERT_EQUAL_INT64(
				 "offset",
				 offset,
				 (int64_t) 0 );

				*attempts_before_fail = test_number;

				read_count = libqcow_file_read_buffer(
				              file,
				              buffer,
				              2048,
				              &error );

				if( *attempts_before_fail != -1 )
				{
					*attempts_before_fail = -1;

					QCOW_TEST_ASSERT_EQUAL_SSIZE(
					 "read_count",
					 read_count,
					 (ssize_t) 2048 );

					test_number = 256;
				}
				else
				{
					QCOW_TEST_ASSERT_EQUAL_SSIZE(
					 "read_count",
					 read_count,
					 (ssize_t) -1 );

					QCOW_TEST_ASSERT_IS_NOT_NULL(
					 "error",
					 error );

					libcerror_error_free(
					 &error );
				}
				result = qcow_test_file_close_data(
				          &file,
				          &file_io_handle );

				QCOW_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 1 );
			}
			byte_stream_copy_from_uint64_big_endian(
			 &( image_data[ 8 ] ),
			 (uint64_t) 128 );
		}
	}
	/* Test libqcow_file_close with memset failing
	 */
	for( test_number = 0;
	     test_number < 16;
	     test_number++ )
	{
		result = qcow_test_file_open_data(
		          &file,
		          &file_io_handle,
		          image_data,
		          sizeof( image_data ) );

		QCOW_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		qcow_test_memset_attempts_before_fail = test_number;

		result = libqcow_file_close(
		          file,
		          &error );

		if( qcow_test_memset_attempts_before_fail != -1 )
		{
			qcow_test_memset_attempts_before_fail = -1;

			test_number = 16;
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
		result = qcow_test_file_close_data(
		          &file,
		          &file_io_handle );

		QCOW_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );
	}
	/* Test libqcow_file_set_keys with memcpy failing
	 */
	result = libqcow_file_initialize(
	          &file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	qcow_test_memcpy_attempts_before_fail = 0;

	result = libqcow_file_set_keys(
	          file,
	          key_data,
	          16,
	          &error );

	if( qcow_test_memcpy_attempts_before_fail != -1 )
	{
		qcow_test_memcpy_attempts_before_fail = -1;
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
	result = libqcow_file_free(
	          &file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test libqcow_file_free with every memset failing in turn
	 */
	for( test_number = 0;
	     test_number < 8;
	     test_number++ )
	{
		result = libqcow_file_initialize(
		          &file,
		          &error );

		QCOW_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		qcow_test_memset_attempts_before_fail = test_number;

		result = libqcow_file_free(
		          &file,
		          &error );

		QCOW_TEST_ASSERT_IS_NULL(
		 "file",
		 file );

		if( qcow_test_memset_attempts_before_fail != -1 )
		{
			qcow_test_memset_attempts_before_fail = -1;

			test_number = 8;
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
	}
	return( 1 );

on_error:
	qcow_test_malloc_attempts_before_fail = -1;
	qcow_test_memcpy_attempts_before_fail = -1;
	qcow_test_memset_attempts_before_fail = -1;

	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file != NULL )
	{
		libqcow_file_free(
		 &file,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	return( 0 );
}

#endif /* defined( HAVE_QCOW_TEST_MEMORY ) && defined( OPTIMIZATION_DISABLED ) */

#if defined( HAVE_QCOW_TEST_RWLOCK_HOOK )

/* Calls one of the functions that use the read/write lock
 * Returns the result of the function or -2 if the function index is out of bounds
 */
int qcow_test_file_call_locking_function(
     libqcow_file_t *file,
     libqcow_file_t *parent_file,
     libbfio_handle_t *file_io_handle,
     const char *filename,
     int function_index,
     libcerror_error_t **error )
{
	uint8_t key_data[ 16 ]        = "0123456789abcdef";
	uint16_t utf16_password[ 8 ]  = { 'p', 'a', 's', 's', 'w', 'o', 'r', 'd' };
	uint16_t utf16_string[ 32 ];
	uint8_t utf8_string[ 32 ];

	size64_t media_size           = 0;
	size_t string_size            = 0;
	off64_t offset                = 0;
	uint32_t value_32bit          = 0;
	int value_integer             = 0;

	switch( function_index )
	{
		case 0:
			return( libqcow_file_is_locked(
			         file,
			         error ) );

		case 1:
			return( libqcow_file_read_buffer_at_offset(
			         file,
			         utf8_string,
			         16,
			         0,
			         error ) == -1 ? -1 : 1 );

		case 2:
			return( libqcow_file_seek_offset(
			         file,
			         0,
			         SEEK_SET,
			         error ) == -1 ? -1 : 1 );

		case 3:
			return( libqcow_file_get_offset(
			         file,
			         &offset,
			         error ) );

		case 4:
			return( libqcow_file_set_keys(
			         file,
			         key_data,
			         16,
			         error ) );

		case 5:
			return( libqcow_file_set_utf8_password(
			         file,
			         (uint8_t *) "password",
			         8,
			         error ) );

		case 6:
			return( libqcow_file_set_utf16_password(
			         file,
			         utf16_password,
			         8,
			         error ) );

		case 7:
			return( libqcow_file_get_media_size(
			         file,
			         &media_size,
			         error ) );

		case 8:
			return( libqcow_file_get_format_version(
			         file,
			         &value_32bit,
			         error ) );

		case 9:
			return( libqcow_file_get_encryption_method(
			         file,
			         &value_32bit,
			         error ) );

		case 10:
			return( libqcow_file_get_utf8_backing_filename_size(
			         file,
			         &string_size,
			         error ) );

		case 11:
			return( libqcow_file_get_utf8_backing_filename(
			         file,
			         utf8_string,
			         32,
			         error ) );

		case 12:
			return( libqcow_file_get_utf16_backing_filename_size(
			         file,
			         &string_size,
			         error ) );

		case 13:
			return( libqcow_file_get_utf16_backing_filename(
			         file,
			         utf16_string,
			         32,
			         error ) );

		case 14:
			return( libqcow_file_get_number_of_snapshots(
			         file,
			         &value_integer,
			         error ) );

		case 15:
			( (libqcow_internal_file_t *) file )->parent_file = NULL;

			return( libqcow_file_set_parent_file(
			         file,
			         parent_file,
			         error ) );

		case 16:
			return( libqcow_file_close(
			         file,
			         error ) == 0 ? 1 : -1 );

		case 17:
			return( libqcow_file_open_file_io_handle(
			         file,
			         file_io_handle,
			         LIBQCOW_OPEN_READ,
			         error ) );

		case 18:
			return( libqcow_file_open(
			         file,
			         filename,
			         LIBQCOW_OPEN_READ,
			         error ) );

#if defined( HAVE_WIDE_CHARACTER_TYPE )
		case 19:
			return( libqcow_file_open_wide(
			         file,
			         L"qcow_test_file_lock.qcow2",
			         LIBQCOW_OPEN_READ,
			         error ) );
#endif
	}
	return( -2 );
}

/* Tests the functions with a failing read/write lock
 * Returns 1 if successful or 0 if not
 */
int qcow_test_file_failing_read_write_lock(
     void )
{
	uint8_t image_data[ 2560 ];

	const char *filename                    = "qcow_test_file_lock.qcow2";
	FILE *file_stream                       = NULL;
	libbfio_handle_t *file_io_handle        = NULL;
	libbfio_handle_t *parent_file_io_handle = NULL;
	libcerror_error_t *error                = NULL;
	libqcow_file_t *file                    = NULL;
	libqcow_file_t *parent_file             = NULL;
	int *attempts_before_fail               = NULL;
	int function_index                      = 0;
	int lock_index                          = 0;
	int result                              = 0;
	int test_number                         = 0;

	result = qcow_test_file_set_synthetic_image(
	          image_data,
	          sizeof( image_data ),
	          2,
	          9,
	          2048,
	          LIBQCOW_ENCRYPTION_METHOD_NONE );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Add a backing filename
	 */
	byte_stream_copy_from_uint64_big_endian(
	 &( image_data[ 8 ] ),
	 (uint64_t) 128 );
	byte_stream_copy_from_uint32_big_endian(
	 &( image_data[ 16 ] ),
	 4 );

	image_data[ 128 ] = 'b';

	file_stream = file_stream_open(
	               filename,
	               FILE_STREAM_BINARY_OPEN_WRITE );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "file_stream",
	 file_stream );

	result = (int) file_stream_write(
	                file_stream,
	                image_data,
	                sizeof( image_data ) );

	file_stream_close(
	 file_stream );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 (int) sizeof( image_data ) );

	result = qcow_test_file_open_data(
	          &parent_file,
	          &parent_file_io_handle,
	          image_data,
	          sizeof( image_data ) );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	for( function_index = 0;
	     function_index < 20;
	     function_index++ )
	{
#if !defined( HAVE_WIDE_CHARACTER_TYPE )
		if( function_index == 19 )
		{
			break;
		}
#endif
		for( lock_index = 0;
		     lock_index < 3;
		     lock_index++ )
		{
			if( lock_index == 0 )
			{
				attempts_before_fail = &qcow_test_pthread_rwlock_rdlock_attempts_before_fail;
			}
			else if( lock_index == 1 )
			{
				attempts_before_fail = &qcow_test_pthread_rwlock_wrlock_attempts_before_fail;
			}
			else
			{
#if defined( HAVE_PTHREAD_RWLOCK_UNLOCK_HOOK )
				attempts_before_fail = &qcow_test_pthread_rwlock_unlock_attempts_before_fail;
#else
				break;
#endif
			}
			/* The open functions are tested with a failing read lock only
			 */
			if( ( lock_index != 0 )
			 && ( function_index >= 17 ) )
			{
				continue;
			}
			/* Fail every call of the lock function in turn until it is not called again
			 */
			for( test_number = 0;
			     test_number < 64;
			     test_number++ )
			{
				result = qcow_test_open_file_io_handle(
				          &file_io_handle,
				          image_data,
				          sizeof( image_data ),
				          &error );

				QCOW_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 1 );

				result = libqcow_file_initialize(
				          &file,
				          &error );

				QCOW_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 1 );

				/* The functions that set keys or a password require a file that is not open
				 */
				if( ( function_index < 17 )
				 && ( ( function_index < 4 )
				  || ( function_index > 6 ) ) )
				{
					result = libqcow_file_open_file_io_handle(
					          file,
					          file_io_handle,
					          LIBQCOW_OPEN_READ,
					          &error );

					QCOW_TEST_ASSERT_EQUAL_INT(
					 "result",
					 result,
					 1 );

					( (libqcow_internal_file_t *) file )->parent_file = parent_file;
				}
				*attempts_before_fail = test_number;

				result = qcow_test_file_call_locking_function(
				          file,
				          parent_file,
				          file_io_handle,
				          filename,
				          function_index,
				          &error );

				if( *attempts_before_fail != -1 )
				{
					*attempts_before_fail = -1;

					QCOW_TEST_ASSERT_NOT_EQUAL_INT(
					 "result",
					 result,
					 -1 );

					QCOW_TEST_ASSERT_IS_NULL(
					 "error",
					 error );

					test_number = 64;
				}
				/* The functions up to set parent file only use the lock of the file,
				 * a failing lock in libbfio or libfcache can be ignored by the caller
				 */
				else if( ( function_index <= 15 )
				      || ( result == -1 ) )
				{
					QCOW_TEST_ASSERT_EQUAL_INT(
					 "result",
					 result,
					 -1 );

					QCOW_TEST_ASSERT_IS_NOT_NULL(
					 "error",
					 error );
				}
				if( error != NULL )
				{
					libcerror_error_free(
					 &error );
				}
				result = qcow_test_file_close_data(
				          &file,
				          &file_io_handle );

				QCOW_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 1 );
			}
		}
	}
	/* Test libqcow_file_close and libqcow_file_free with pthread_rwlock_destroy failing
	 */
	for( test_number = 0;
	     test_number < 16;
	     test_number++ )
	{
		result = libqcow_file_initialize(
		          &file,
		          &error );

		QCOW_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = libqcow_file_open(
		          file,
		          filename,
		          LIBQCOW_OPEN_READ,
		          &error );

		QCOW_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		qcow_test_pthread_rwlock_destroy_attempts_before_fail = test_number;

		result = libqcow_file_free(
		          &file,
		          &error );

		QCOW_TEST_ASSERT_IS_NULL(
		 "file",
		 file );

		if( qcow_test_pthread_rwlock_destroy_attempts_before_fail != -1 )
		{
			qcow_test_pthread_rwlock_destroy_attempts_before_fail = -1;

			QCOW_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			test_number = 16;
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
	}
	result = qcow_test_file_close_data(
	          &parent_file,
	          &parent_file_io_handle );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	remove(
	 filename );

	return( 1 );

on_error:
	qcow_test_pthread_rwlock_destroy_attempts_before_fail = -1;
	qcow_test_pthread_rwlock_rdlock_attempts_before_fail  = -1;
	qcow_test_pthread_rwlock_wrlock_attempts_before_fail  = -1;
#if defined( HAVE_PTHREAD_RWLOCK_UNLOCK_HOOK )
	qcow_test_pthread_rwlock_unlock_attempts_before_fail  = -1;
#endif
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file != NULL )
	{
		libqcow_file_free(
		 &file,
		 NULL );
	}
	if( parent_file != NULL )
	{
		libqcow_file_free(
		 &parent_file,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	if( parent_file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &parent_file_io_handle,
		 NULL );
	}
	remove(
	 filename );

	return( 0 );
}

#endif /* defined( HAVE_QCOW_TEST_RWLOCK_HOOK ) */

#if defined( __GNUC__ ) && !defined( LIBQCOW_DLL_IMPORT )

/* Tests the internal file functions with invalid values
 * Returns 1 if successful or 0 if not
 */
int qcow_test_internal_file_invalid_values(
     void )
{
	uint8_t image_data[ 2560 ];
	uint8_t buffer[ 16 ];

	libbfio_handle_t *file_io_handle        = NULL;
	libcerror_error_t *error                = NULL;
	libqcow_cluster_block_t *cluster_block  = NULL;
	libqcow_file_t *file                    = NULL;
	libqcow_internal_file_t *internal_file  = NULL;
	void **values[ 8 ];
	void *value                             = NULL;
	off64_t offset                          = 0;
	size64_t cluster_block_size             = 0;
	size64_t media_size                     = 0;
	uint64_t cluster_block_data_offset      = 0;
	uint64_t cluster_block_offset           = 0;
	uint32_t cluster_block_flags            = 0;
	int result                              = 0;
	int value_index                         = 0;

	result = qcow_test_file_set_synthetic_image(
	          image_data,
	          sizeof( image_data ),
	          2,
	          9,
	          2048,
	          LIBQCOW_ENCRYPTION_METHOD_NONE );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = qcow_test_open_file_io_handle(
	          &file_io_handle,
	          image_data,
	          sizeof( image_data ),
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libqcow_file_initialize(
	          &file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	internal_file = (libqcow_internal_file_t *) file;

	/* Test libqcow_internal_file_open_read with values that are already set
	 */
	values[ 0 ] = (void **) &( internal_file->file_header );
	values[ 1 ] = (void **) &( internal_file->backing_filename );
	values[ 2 ] = (void **) &( internal_file->level1_table );
	values[ 3 ] = (void **) &( internal_file->level2_table_vector );
	values[ 4 ] = (void **) &( internal_file->level2_table_cache );
	values[ 5 ] = (void **) &( internal_file->cluster_block_vector );
	values[ 6 ] = (void **) &( internal_file->cluster_block_cache );
	values[ 7 ] = (void **) &( internal_file->compressed_cluster_block_cache );

	for( value_index = 0;
	     value_index < 8;
	     value_index++ )
	{
		*( values[ value_index ] ) = (void *) image_data;

		result = libqcow_internal_file_open_read(
		          internal_file,
		          file_io_handle,
		          &error );

		*( values[ value_index ] ) = NULL;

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
	value                    = (void *) internal_file->io_handle;
	internal_file->io_handle = NULL;

	result = libqcow_internal_file_open_read(
	          internal_file,
	          file_io_handle,
	          &error );

	internal_file->io_handle = (libqcow_io_handle_t *) value;

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libqcow_internal_file_open_read(
	          NULL,
	          file_io_handle,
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

	result = libqcow_internal_file_open_read(
	          internal_file,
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

	/* Test the internal functions without a file
	 */
	QCOW_TEST_FILE_ASSERT_FAILS(
	 libqcow_internal_file_open_read_backing_filename(
	  NULL,
	  file_io_handle,
	  128,
	  4,
	  &error ) )

	internal_file->backing_filename = image_data;

	result = libqcow_internal_file_open_read_backing_filename(
	          internal_file,
	          file_io_handle,
	          128,
	          4,
	          &error );

	internal_file->backing_filename = NULL;

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "check_error",
	 qcow_test_file_check_error( result, &error ),
	 1 );

	QCOW_TEST_FILE_ASSERT_FAILS(
	 libqcow_internal_file_open_read_backing_filename(
	  internal_file,
	  file_io_handle,
	  128,
	  0,
	  &error ) )

	QCOW_TEST_FILE_ASSERT_FAILS(
	 libqcow_internal_file_get_cluster_block_offset(
	  NULL,
	  file_io_handle,
	  0,
	  &cluster_block_offset,
	  &cluster_block_data_offset,
	  &cluster_block_flags,
	  &error ) )

	QCOW_TEST_FILE_ASSERT_FAILS(
	 libqcow_internal_file_read_cluster_block(
	  NULL,
	  file_io_handle,
	  1536,
	  0,
	  0,
	  &cluster_block,
	  &error ) )

	QCOW_TEST_FILE_ASSERT_FAILS(
	 libqcow_internal_file_read_buffer_from_file_io_handle(
	  NULL,
	  file_io_handle,
	  buffer,
	  16,
	  &error ) )

	QCOW_TEST_FILE_ASSERT_FAILS(
	 libqcow_internal_file_seek_offset(
	  NULL,
	  0,
	  SEEK_SET,
	  &error ) )

	/* The file is not open and therefore has no file header
	 */
	QCOW_TEST_FILE_ASSERT_FAILS(
	 libqcow_internal_file_get_cluster_block_offset(
	  internal_file,
	  file_io_handle,
	  0,
	  &cluster_block_offset,
	  &cluster_block_data_offset,
	  &cluster_block_flags,
	  &error ) )

	QCOW_TEST_FILE_ASSERT_FAILS(
	 libqcow_internal_file_read_cluster_block(
	  internal_file,
	  file_io_handle,
	  1536,
	  0,
	  0,
	  &cluster_block,
	  &error ) )

	QCOW_TEST_FILE_ASSERT_FAILS(
	 libqcow_internal_file_read_buffer_from_file_io_handle(
	  internal_file,
	  file_io_handle,
	  buffer,
	  16,
	  &error ) )

	QCOW_TEST_FILE_ASSERT_FAILS(
	 libqcow_internal_file_seek_offset(
	  internal_file,
	  0,
	  SEEK_SET,
	  &error ) )

	value                    = (void *) internal_file->io_handle;
	internal_file->io_handle = NULL;

	result = libqcow_file_signal_abort(
	          file,
	          &error );

	internal_file->io_handle = (libqcow_io_handle_t *) value;

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "check_error",
	 qcow_test_file_check_error( result, &error ),
	 1 );

	/* Open the file for the other tests
	 */
	result = libqcow_file_open_file_io_handle(
	          file,
	          file_io_handle,
	          LIBQCOW_OPEN_READ,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test libqcow_internal_file_get_cluster_block_offset
	 */
	result = libqcow_internal_file_get_cluster_block_offset(
	          internal_file,
	          file_io_handle,
	          0,
	          NULL,
	          &cluster_block_data_offset,
	          &cluster_block_flags,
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

	result = libqcow_internal_file_get_cluster_block_offset(
	          internal_file,
	          file_io_handle,
	          0,
	          &cluster_block_offset,
	          NULL,
	          &cluster_block_flags,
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

	result = libqcow_internal_file_get_cluster_block_offset(
	          internal_file,
	          file_io_handle,
	          0,
	          &cluster_block_offset,
	          &cluster_block_data_offset,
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

	/* Test libqcow_internal_file_get_cluster_block_offset with offsets out of bounds
	 */
	QCOW_TEST_FILE_ASSERT_FAILS(
	 libqcow_internal_file_get_cluster_block_offset(
	  internal_file,
	  file_io_handle,
	  -1,
	  &cluster_block_offset,
	  &cluster_block_data_offset,
	  &cluster_block_flags,
	  &error ) )

	QCOW_TEST_FILE_ASSERT_FAILS(
	 libqcow_internal_file_get_cluster_block_offset(
	  internal_file,
	  file_io_handle,
	  (off64_t) INT64_MAX,
	  &cluster_block_offset,
	  &cluster_block_data_offset,
	  &cluster_block_flags,
	  &error ) )

	/* The level 1 table has a single reference that covers 32768 bytes
	 */
	QCOW_TEST_FILE_ASSERT_FAILS(
	 libqcow_internal_file_get_cluster_block_offset(
	  internal_file,
	  file_io_handle,
	  32768,
	  &cluster_block_offset,
	  &cluster_block_data_offset,
	  &cluster_block_flags,
	  &error ) )

	QCOW_TEST_FILE_ASSERT_FAILS(
	 libqcow_file_seek_offset(
	  file,
	  0,
	  88,
	  &error ) )

	QCOW_TEST_FILE_ASSERT_FAILS(
	 libqcow_internal_file_seek_offset(
	  internal_file,
	  0,
	  88,
	  &error ) )

	media_size                              = internal_file->file_header->media_size;
	internal_file->file_header->media_size = (size64_t) INT64_MAX + 1;

	result = (int) libqcow_internal_file_seek_offset(
	                internal_file,
	                0,
	                SEEK_END,
	                &error );

	internal_file->file_header->media_size = media_size;

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "check_error",
	 qcow_test_file_check_error( result, &error ),
	 1 );

	/* The read is limited by a media size that is not a multitude of the cluster block size
	 */
	internal_file->file_header->media_size = 10;

	result = (int) libqcow_file_read_buffer_at_offset(
	                file,
	                buffer,
	                16,
	                0,
	                &error );

	internal_file->file_header->media_size = media_size;

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 10 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test libqcow_internal_file_read_cluster_block
	 */
	result = libqcow_internal_file_read_cluster_block(
	          internal_file,
	          file_io_handle,
	          1536,
	          0,
	          0,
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

	cluster_block_size                = internal_file->cluster_block_size;
	internal_file->cluster_block_size = 0;

	result = libqcow_internal_file_read_cluster_block(
	          internal_file,
	          file_io_handle,
	          1536,
	          0,
	          0,
	          &cluster_block,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "cluster_block",
	 cluster_block );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Test libqcow_internal_file_read_buffer_from_file_io_handle
	 */
	result = (int) libqcow_internal_file_read_buffer_from_file_io_handle(
	                internal_file,
	                file_io_handle,
	                buffer,
	                16,
	                &error );

	internal_file->cluster_block_size = cluster_block_size;

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	offset                        = internal_file->current_offset;
	internal_file->current_offset = -1;

	result = (int) libqcow_internal_file_read_buffer_from_file_io_handle(
	                internal_file,
	                file_io_handle,
	                buffer,
	                16,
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

	/* Test libqcow_internal_file_seek_offset with a negative current offset
	 */
	result = (int) libqcow_internal_file_seek_offset(
	                internal_file,
	                (off64_t) INT64_MIN,
	                SEEK_CUR,
	                &error );

	internal_file->current_offset = offset;

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = qcow_test_file_close_data(
	          &file,
	          &file_io_handle );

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
	if( file != NULL )
	{
		libqcow_file_free(
		 &file,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	return( 0 );
}

#if defined( QCOW_TEST_FUNCTION_HOOKS ) && defined( ENABLE_NLS ) && defined( HAVE_BINDTEXTDOMAIN )

/* Tests libqcow_file_initialize with a failing initialization of the internationalization functions
 * This test must be the first that initializes a file
 * Returns 1 if successful or 0 if not
 */
int qcow_test_file_initialize_failing_i18n(
     void )
{
	libcerror_error_t *error = NULL;
	libqcow_file_t *file     = NULL;
	int result               = 0;

	qcow_test_bindtextdomain_attempts_before_fail = 0;

	result = libqcow_file_initialize(
	          &file,
	          &error );

	/* The text domain is only bound when the library is built with NLS support
	 */
	if( qcow_test_bindtextdomain_attempts_before_fail != -1 )
	{
		qcow_test_bindtextdomain_attempts_before_fail = -1;

		QCOW_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = libqcow_file_free(
		          &file,
		          &error );

		QCOW_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );
	}
	else
	{
		QCOW_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		QCOW_TEST_ASSERT_IS_NULL(
		 "file",
		 file );

		QCOW_TEST_ASSERT_IS_NOT_NULL(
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
	if( file != NULL )
	{
		libqcow_file_free(
		 &file,
		 NULL );
	}
	return( 0 );
}

#endif /* defined( QCOW_TEST_FUNCTION_HOOKS ) && defined( ENABLE_NLS ) && defined( HAVE_BINDTEXTDOMAIN ) */

/* Tests libqcow_file_close with a file IO handle, owned by the file, that cannot be freed
 * Returns 1 if successful or 0 if not
 */
int qcow_test_file_close_failing_free(
     void )
{
	qcow_test_bfio_handle_t io_handle;

	uint8_t image_data[ 2560 ];

	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libqcow_file_t *file             = NULL;
	int result                       = 0;

	result = qcow_test_file_set_synthetic_image(
	          image_data,
	          sizeof( image_data ),
	          2,
	          9,
	          2048,
	          LIBQCOW_ENCRYPTION_METHOD_NONE );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	io_handle.data          = image_data;
	io_handle.data_size     = sizeof( image_data );
	io_handle.offset        = 0;
	io_handle.is_open       = 0;
	io_handle.fail_is_open  = 0;
	io_handle.fail_close    = 0;
	io_handle.fail_get_size = 0;

	result = qcow_test_bfio_handle_initialize(
	          &file_io_handle,
	          &io_handle,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libqcow_file_initialize(
	          &file,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libqcow_file_open_file_io_handle(
	          file,
	          file_io_handle,
	          LIBQCOW_OPEN_READ,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Let the file own the file IO handle, as for a file that was opened by name,
	 * and let the handle remain open so that freeing it closes it again
	 */
	( (libqcow_internal_file_t *) file )->file_io_handle_created_in_library = 1;
	( (libqcow_internal_file_t *) file )->file_io_handle_opened_in_library  = 0;

	io_handle.fail_close = 1;
	file_io_handle       = NULL;

	result = libqcow_file_close(
	          file,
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

	result = libqcow_file_free(
	          &file,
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
	if( file != NULL )
	{
		libqcow_file_free(
		 &file,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	return( 0 );
}

/* Tests libqcow_internal_file_get_cluster_block_offset with a level 2 table index out of bounds
 * Returns 1 if successful or 0 if not
 */
int qcow_test_internal_file_level2_table_index_out_of_bounds(
     void )
{
	uint8_t image_data[ 2560 ];

	libbfio_handle_t *file_io_handle       = NULL;
	libcerror_error_t *error               = NULL;
	libqcow_file_t *file                   = NULL;
	libqcow_internal_file_t *internal_file = NULL;
	uint64_t cluster_block_data_offset     = 0;
	uint64_t cluster_block_offset          = 0;
	uint64_t level2_index_bit_mask         = 0;
	uint32_t cluster_block_flags           = 0;
	int result                             = 0;
	int test_number                        = 0;

	result = qcow_test_file_set_synthetic_image(
	          image_data,
	          sizeof( image_data ),
	          2,
	          9,
	          2048,
	          LIBQCOW_ENCRYPTION_METHOD_NONE );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = qcow_test_file_open_data(
	          &file,
	          &file_io_handle,
	          image_data,
	          sizeof( image_data ) );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	internal_file         = (libqcow_internal_file_t *) file;
	level2_index_bit_mask = internal_file->level2_index_bit_mask;

	/* The level 2 table index is determined by the current offset, without
	 * the bit mask it exceeds the level 2 table and the maximum of an int
	 */
	internal_file->level2_index_bit_mask = (uint64_t) -1;

	for( test_number = 0;
	     test_number < 2;
	     test_number++ )
	{
		internal_file->current_offset = (off64_t) 1 << ( ( test_number == 0 ) ? 20 : 45 );

		result = libqcow_internal_file_get_cluster_block_offset(
		          internal_file,
		          file_io_handle,
		          0,
		          &cluster_block_offset,
		          &cluster_block_data_offset,
		          &cluster_block_flags,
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
	}
	internal_file->level2_index_bit_mask = level2_index_bit_mask;
	internal_file->current_offset        = 0;

	result = qcow_test_file_close_data(
	          &file,
	          &file_io_handle );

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
	if( file != NULL )
	{
		libqcow_file_free(
		 &file,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	return( 0 );
}

#endif /* defined( __GNUC__ ) && !defined( LIBQCOW_DLL_IMPORT ) */

/* The main program
 */
#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
int wmain(
     int argc,
     wchar_t * const argv[] )
#else
int main(
     int argc,
     char * const argv[] )
#endif
{
	libbfio_handle_t *file_io_handle    = NULL;
	libcerror_error_t *error            = NULL;
	libqcow_file_t *parent_file         = NULL;
	libqcow_file_t *file                = NULL;
	system_character_t *option_password = NULL;
	system_character_t *source          = NULL;
	system_integer_t option             = 0;
	size_t string_length                = 0;
	int result                          = 0;

	while( ( option = qcow_test_getopt(
	                   argc,
	                   argv,
	                   _SYSTEM_STRING( "p:" ) ) ) != (system_integer_t) -1 )
	{
		switch( option )
		{
			case (system_integer_t) '?':
			default:
				fprintf(
				 stderr,
				 "Invalid argument: %" PRIs_SYSTEM ".\n",
				 argv[ optind - 1 ] );

				return( EXIT_FAILURE );

			case (system_integer_t) 'p':
				option_password = optarg;

				break;
		}
	}
	if( optind < argc )
	{
		source = argv[ optind ];
	}
#if defined( HAVE_DEBUG_OUTPUT ) && defined( QCOW_TEST_FILE_VERBOSE )
	libqcow_notify_set_verbose(
	 1 );
	libqcow_notify_set_stream(
	 stderr,
	 NULL );
#endif

#if defined( QCOW_TEST_FUNCTION_HOOKS ) && defined( ENABLE_NLS ) && defined( HAVE_BINDTEXTDOMAIN )

	QCOW_TEST_RUN(
	 "libqcow_file_initialize_failing_i18n",
	 qcow_test_file_initialize_failing_i18n );

#endif /* defined( QCOW_TEST_FUNCTION_HOOKS ) && defined( ENABLE_NLS ) && defined( HAVE_BINDTEXTDOMAIN ) */

	QCOW_TEST_RUN(
	 "libqcow_file_initialize",
	 qcow_test_file_initialize );

	QCOW_TEST_RUN(
	 "libqcow_file_free",
	 qcow_test_file_free );

	QCOW_TEST_RUN(
	 "libqcow_file_synthetic_images",
	 qcow_test_file_synthetic_images );

	QCOW_TEST_RUN(
	 "libqcow_file_open_header_values",
	 qcow_test_file_open_header_values );

	QCOW_TEST_RUN(
	 "libqcow_file_read_data_values",
	 qcow_test_file_read_data_values );

	QCOW_TEST_RUN(
	 "libqcow_file_failing_file_io_handle",
	 qcow_test_file_failing_file_io_handle );

	QCOW_TEST_RUN(
	 "libqcow_file_invalid_state",
	 qcow_test_file_invalid_state );

#if defined( HAVE_QCOW_TEST_MEMORY ) && defined( OPTIMIZATION_DISABLED )

	QCOW_TEST_RUN(
	 "libqcow_file_failing_memory_functions",
	 qcow_test_file_failing_memory_functions );

#endif /* defined( HAVE_QCOW_TEST_MEMORY ) && defined( OPTIMIZATION_DISABLED ) */

#if defined( HAVE_QCOW_TEST_RWLOCK_HOOK )

	QCOW_TEST_RUN(
	 "libqcow_file_failing_read_write_lock",
	 qcow_test_file_failing_read_write_lock );

#endif /* defined( HAVE_QCOW_TEST_RWLOCK_HOOK ) */

#if defined( __GNUC__ ) && !defined( LIBQCOW_DLL_IMPORT )

	QCOW_TEST_RUN(
	 "libqcow_internal_file_invalid_values",
	 qcow_test_internal_file_invalid_values );

#endif /* defined( __GNUC__ ) && !defined( LIBQCOW_DLL_IMPORT ) */

#if !defined( __BORLANDC__ ) || ( __BORLANDC__ >= 0x0560 )
	if( source != NULL )
	{
		result = libbfio_file_initialize(
		          &file_io_handle,
		          &error );

		QCOW_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		QCOW_TEST_ASSERT_IS_NOT_NULL(
	         "file_io_handle",
	         file_io_handle );

		QCOW_TEST_ASSERT_IS_NULL(
	         "error",
	         error );

		string_length = system_string_length(
		                 source );

#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
		result = libbfio_file_set_name_wide(
		          file_io_handle,
		          source,
		          string_length,
		          &error );
#else
		result = libbfio_file_set_name(
		          file_io_handle,
		          source,
		          string_length,
		          &error );
#endif
		QCOW_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		QCOW_TEST_ASSERT_IS_NULL(
	         "error",
	         error );

		result = libqcow_check_file_signature_file_io_handle(
		          file_io_handle,
		          &error );

		QCOW_TEST_ASSERT_NOT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		QCOW_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	if( result != 0 )
	{
		QCOW_TEST_RUN_WITH_ARGS(
		 "libqcow_file_open",
		 qcow_test_file_open,
		 source,
		 option_password );

#if defined( HAVE_WIDE_CHARACTER_TYPE )

		QCOW_TEST_RUN_WITH_ARGS(
		 "libqcow_file_open_wide",
		 qcow_test_file_open_wide,
		 source,
		 option_password );

#endif /* defined( HAVE_WIDE_CHARACTER_TYPE ) */

		QCOW_TEST_RUN_WITH_ARGS(
		 "libqcow_file_open_file_io_handle",
		 qcow_test_file_open_file_io_handle,
		 source,
		 option_password );

		QCOW_TEST_RUN(
		 "libqcow_file_close",
		 qcow_test_file_close );

		QCOW_TEST_RUN_WITH_ARGS(
		 "libqcow_file_open_close",
		 qcow_test_file_open_close,
		 source,
		 option_password );

		/* Initialize file for tests
		 */
		result = qcow_test_file_open_source(
		          &file,
		          file_io_handle,
		          option_password,
		          &error );

		QCOW_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		QCOW_TEST_ASSERT_IS_NOT_NULL(
		 "file",
		 file );

		QCOW_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = qcow_test_file_open_parent_file(
		          &parent_file,
		          source,
		          file,
		          &error );

		QCOW_TEST_ASSERT_NOT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		QCOW_TEST_ASSERT_IS_NULL(
	         "error",
	         error );

		QCOW_TEST_RUN_WITH_ARGS(
		 "libqcow_file_signal_abort",
		 qcow_test_file_signal_abort,
		 file );

#if defined( __GNUC__ ) && !defined( LIBQCOW_DLL_IMPORT )

		/* TODO: add tests for libqcow_internal_file_open_read
		 */

#endif /* defined( __GNUC__ ) && !defined( LIBQCOW_DLL_IMPORT ) */

		QCOW_TEST_RUN_WITH_ARGS(
		 "libqcow_file_is_locked",
		 qcow_test_file_is_locked,
		 file );

#if defined( __GNUC__ ) && !defined( LIBQCOW_DLL_IMPORT )

		QCOW_TEST_RUN_WITH_ARGS(
		 "libqcow_internal_file_read_buffer_from_file_io_handle",
		 qcow_test_internal_file_read_buffer_from_file_io_handle,
		 file );

#endif /* defined( __GNUC__ ) && !defined( LIBQCOW_DLL_IMPORT ) */

		QCOW_TEST_RUN_WITH_ARGS(
		 "libqcow_file_read_buffer",
		 qcow_test_file_read_buffer,
		 file );

		QCOW_TEST_RUN_WITH_ARGS(
		 "libqcow_file_read_buffer_at_offset",
		 qcow_test_file_read_buffer_at_offset,
		 file );

#if defined( __GNUC__ ) && !defined( LIBQCOW_DLL_IMPORT )

		/* TODO: add tests for libqcow_internal_file_write_buffer_to_file_io_handle
		 */

#endif /* defined( __GNUC__ ) && !defined( LIBQCOW_DLL_IMPORT ) */

		/* TODO: add tests for libqcow_file_write_buffer
		 */

		/* TODO: add tests for libqcow_file_write_buffer_at_offset
		 */

#if defined( __GNUC__ ) && !defined( LIBQCOW_DLL_IMPORT )

		/* TODO: add tests for libqcow_internal_file_seek_offset
		 */

#endif /* defined( __GNUC__ ) && !defined( LIBQCOW_DLL_IMPORT ) */

		QCOW_TEST_RUN_WITH_ARGS(
		 "libqcow_file_seek_offset",
		 qcow_test_file_seek_offset,
		 file );

		QCOW_TEST_RUN_WITH_ARGS(
		 "libqcow_file_get_offset",
		 qcow_test_file_get_offset,
		 file );

		QCOW_TEST_RUN_WITH_ARGS(
		 "libqcow_file_set_keys",
		 qcow_test_file_set_keys,
		 file );

		QCOW_TEST_RUN_WITH_ARGS(
		 "libqcow_file_set_utf8_password",
		 qcow_test_file_set_utf8_password,
		 file );

		QCOW_TEST_RUN_WITH_ARGS(
		 "libqcow_file_set_utf16_password",
		 qcow_test_file_set_utf16_password,
		 file );

		QCOW_TEST_RUN_WITH_ARGS(
		 "libqcow_file_get_number_of_snapshots",
		 qcow_test_file_get_number_of_snapshots,
		 file );

		QCOW_TEST_RUN_WITH_ARGS(
		 "libqcow_file_get_media_size",
		 qcow_test_file_get_media_size,
		 file );

		QCOW_TEST_RUN_WITH_ARGS(
		 "libqcow_file_get_format_version",
		 qcow_test_file_get_format_version,
		 file );

		QCOW_TEST_RUN_WITH_ARGS(
		 "libqcow_file_get_encryption_method",
		 qcow_test_file_get_encryption_method,
		 file );

		/* Clean up
		 */
		result = qcow_test_file_close_source(
		          &file,
		          &error );

		QCOW_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		QCOW_TEST_ASSERT_IS_NULL(
		 "file",
		 file );

		QCOW_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		if( parent_file != NULL )
		{
			result = qcow_test_file_close_source(
			          &parent_file,
			          &error );

			QCOW_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 0 );

			QCOW_TEST_ASSERT_IS_NULL(
		         "error",
		         error );
		}
	}
	if( file_io_handle != NULL )
	{
		result = libbfio_handle_free(
		          &file_io_handle,
		          &error );

		QCOW_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		QCOW_TEST_ASSERT_IS_NULL(
	         "file_io_handle",
	         file_io_handle );

		QCOW_TEST_ASSERT_IS_NULL(
	         "error",
	         error );
	}
#if defined( __GNUC__ ) && !defined( LIBQCOW_DLL_IMPORT )

	QCOW_TEST_RUN(
	 "libqcow_file_close_failing_free",
	 qcow_test_file_close_failing_free );

	QCOW_TEST_RUN(
	 "libqcow_internal_file_level2_table_index_out_of_bounds",
	 qcow_test_internal_file_level2_table_index_out_of_bounds );

#endif /* defined( __GNUC__ ) && !defined( LIBQCOW_DLL_IMPORT ) */

#endif /* !defined( __BORLANDC__ ) || ( __BORLANDC__ >= 0x0560 ) */

	return( EXIT_SUCCESS );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file != NULL )
	{
		libqcow_file_free(
		 &file,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	if( parent_file != NULL )
	{
		qcow_test_file_close_source(
		 &parent_file,
		 NULL );
	}
	return( EXIT_FAILURE );
}

