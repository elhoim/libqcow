/*
 * Compression testing program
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
#include <types.h>

#if defined( HAVE_STDLIB_H ) || defined( WINAPI )
#include <stdlib.h>
#endif

#include "qcow_test_function_hooks.h"
#include "qcow_test_libcerror.h"
#include "qcow_test_libcnotify.h"
#include "qcow_test_libqcow.h"
#include "qcow_test_macros.h"
#include "qcow_test_memory.h"
#include "qcow_test_unused.h"

#include "../libqcow/libqcow_compression.h"
#include "../libqcow/libqcow_deflate.h"
#include "../libqcow/libqcow_definitions.h"

/* The compressed data: a raw deflate stream
 * of 256 bytes of the repeating "A" to "Z" pattern
 */
uint8_t qcow_test_compression_compressed_data[ 31 ] = {
	0x73, 0x74, 0x72, 0x76, 0x71, 0x75, 0x73, 0xf7,
	0xf0, 0xf4, 0xf2, 0xf6, 0xf1, 0xf5, 0xf3, 0x0f,
	0x08, 0x0c, 0x0a, 0x0e, 0x09, 0x0d, 0x0b, 0x8f,
	0x88, 0x8c, 0x72, 0x1c, 0x11, 0x32, 0x00
};

/* The uncompressed data:
 * 256 bytes of the repeating "A" to "Z" pattern
 */
uint8_t qcow_test_compression_uncompressed_data[ 256 ] = {
	0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48,
	0x49, 0x4a, 0x4b, 0x4c, 0x4d, 0x4e, 0x4f, 0x50,
	0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58,
	0x59, 0x5a, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46,
	0x47, 0x48, 0x49, 0x4a, 0x4b, 0x4c, 0x4d, 0x4e,
	0x4f, 0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56,
	0x57, 0x58, 0x59, 0x5a, 0x41, 0x42, 0x43, 0x44,
	0x45, 0x46, 0x47, 0x48, 0x49, 0x4a, 0x4b, 0x4c,
	0x4d, 0x4e, 0x4f, 0x50, 0x51, 0x52, 0x53, 0x54,
	0x55, 0x56, 0x57, 0x58, 0x59, 0x5a, 0x41, 0x42,
	0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4a,
	0x4b, 0x4c, 0x4d, 0x4e, 0x4f, 0x50, 0x51, 0x52,
	0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5a,
	0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48,
	0x49, 0x4a, 0x4b, 0x4c, 0x4d, 0x4e, 0x4f, 0x50,
	0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58,
	0x59, 0x5a, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46,
	0x47, 0x48, 0x49, 0x4a, 0x4b, 0x4c, 0x4d, 0x4e,
	0x4f, 0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56,
	0x57, 0x58, 0x59, 0x5a, 0x41, 0x42, 0x43, 0x44,
	0x45, 0x46, 0x47, 0x48, 0x49, 0x4a, 0x4b, 0x4c,
	0x4d, 0x4e, 0x4f, 0x50, 0x51, 0x52, 0x53, 0x54,
	0x55, 0x56, 0x57, 0x58, 0x59, 0x5a, 0x41, 0x42,
	0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4a,
	0x4b, 0x4c, 0x4d, 0x4e, 0x4f, 0x50, 0x51, 0x52,
	0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5a,
	0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48,
	0x49, 0x4a, 0x4b, 0x4c, 0x4d, 0x4e, 0x4f, 0x50,
	0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58,
	0x59, 0x5a, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46,
	0x47, 0x48, 0x49, 0x4a, 0x4b, 0x4c, 0x4d, 0x4e,
	0x4f, 0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56
};

#if defined( __GNUC__ ) && !defined( LIBQCOW_DLL_IMPORT )

/* Tests the libqcow_decompress_data function
 * Returns 1 if successful or 0 if not
 */
int qcow_test_compression_decompress_data(
     void )
{
	uint8_t corrupt_data[ 16 ];

	libcerror_error_t *error        = NULL;
	size_t uncompressed_data_size   = 0;
	int data_index                  = 0;
	int result                      = 0;

#if defined( HAVE_QCOW_TEST_MEMORY ) && ( ( defined( HAVE_ZLIB ) && defined( HAVE_ZLIB_INFLATE ) ) || defined( ZLIB_DLL ) )
	int number_of_malloc_fail_tests = 2;
	int number_of_memset_fail_tests = 1;
	int test_number                 = 0;
#endif

	for( data_index = 0;
	     data_index < 16;
	     data_index++ )
	{
		corrupt_data[ data_index ]       = 0xff;
	}

	/* Test regular cases
	 */
	uncompressed_data_size = sizeof( qcow_test_compression_uncompressed_data );

	result = libqcow_decompress_data(
	          qcow_test_compression_compressed_data,
	          sizeof( qcow_test_compression_compressed_data ),
	          LIBQCOW_COMPRESSION_METHOD_DEFLATE,
	          qcow_test_compression_uncompressed_data,
	          &uncompressed_data_size,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	QCOW_TEST_ASSERT_EQUAL_SIZE(
	 "uncompressed_data_size",
	 uncompressed_data_size,
	 (size_t) 256 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	for( data_index = 0;
	     data_index < 256;
	     data_index++ )
	{
		if( qcow_test_compression_uncompressed_data[ data_index ] != ( (uint8_t) ( data_index % 26 ) + (uint8_t) 'A' ) )
		{
			fprintf(
			 stdout,
			 "Invalid uncompressed data value at index: %d\n",
			 data_index );

			goto on_error;
		}
	}

	/* Test case for an insufficiently sized target buffer
	 */
	uncompressed_data_size = 16;

	result = libqcow_decompress_data(
	          qcow_test_compression_compressed_data,
	          sizeof( qcow_test_compression_compressed_data ),
	          LIBQCOW_COMPRESSION_METHOD_DEFLATE,
	          qcow_test_compression_uncompressed_data,
	          &uncompressed_data_size,
	          &error );

#if ( defined( HAVE_ZLIB ) && defined( HAVE_ZLIB_INFLATE ) ) || defined( ZLIB_DLL )

	/* With zlib, an insufficiently sized target buffer is reported
	 * with a result value of 0 and a suggested (doubled) size
	 */
	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	QCOW_TEST_ASSERT_EQUAL_SIZE(
	 "uncompressed_data_size",
	 uncompressed_data_size,
	 (size_t) 32 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );
#else

	/* Without zlib, decompressing a stream into an insufficiently
	 * sized target buffer is reported as an error
	 */
	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );
#endif /* ( defined( HAVE_ZLIB ) && defined( HAVE_ZLIB_INFLATE ) ) || defined( ZLIB_DLL ) */

	/* Test case for corrupt compressed data
	 */
	uncompressed_data_size = sizeof( qcow_test_compression_uncompressed_data );

	result = libqcow_decompress_data(
	          corrupt_data,
	          sizeof( corrupt_data ),
	          LIBQCOW_COMPRESSION_METHOD_DEFLATE,
	          qcow_test_compression_uncompressed_data,
	          &uncompressed_data_size,
	          &error );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

#if ( defined( HAVE_ZLIB ) && defined( HAVE_ZLIB_INFLATE ) ) || defined( ZLIB_DLL )

	QCOW_TEST_ASSERT_EQUAL_SIZE(
	 "uncompressed_data_size",
	 uncompressed_data_size,
	 (size_t) 0 );

	/* A data error is not an error
	 */
	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );
#else

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );
#endif /* ( defined( HAVE_ZLIB ) && defined( HAVE_ZLIB_INFLATE ) ) || defined( ZLIB_DLL ) */

	/* Test error cases
	 */
	result = libqcow_decompress_data(
	          NULL,
	          sizeof( qcow_test_compression_compressed_data ),
	          LIBQCOW_COMPRESSION_METHOD_DEFLATE,
	          qcow_test_compression_uncompressed_data,
	          &uncompressed_data_size,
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

	result = libqcow_decompress_data(
	          qcow_test_compression_compressed_data,
	          sizeof( qcow_test_compression_compressed_data ),
	          LIBQCOW_COMPRESSION_METHOD_DEFLATE,
	          NULL,
	          &uncompressed_data_size,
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

	result = libqcow_decompress_data(
	          qcow_test_compression_compressed_data,
	          sizeof( qcow_test_compression_compressed_data ),
	          LIBQCOW_COMPRESSION_METHOD_DEFLATE,
	          qcow_test_compression_compressed_data,
	          &uncompressed_data_size,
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

	result = libqcow_decompress_data(
	          qcow_test_compression_compressed_data,
	          sizeof( qcow_test_compression_compressed_data ),
	          LIBQCOW_COMPRESSION_METHOD_DEFLATE,
	          qcow_test_compression_uncompressed_data,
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

	result = libqcow_decompress_data(
	          qcow_test_compression_compressed_data,
	          sizeof( qcow_test_compression_compressed_data ),
	          LIBQCOW_COMPRESSION_METHOD_NONE,
	          qcow_test_compression_uncompressed_data,
	          &uncompressed_data_size,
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

	/* Test error case where uncompressed data buffer is too small
	 */
	uncompressed_data_size = 4;

	result = libqcow_decompress_data(
	          qcow_test_compression_compressed_data,
	          sizeof( qcow_test_compression_compressed_data ),
	          LIBQCOW_COMPRESSION_METHOD_DEFLATE,
	          qcow_test_compression_uncompressed_data,
	          &uncompressed_data_size,
	          &error );

#if ( defined( HAVE_ZLIB ) && defined( HAVE_ZLIB_INFLATE ) ) || defined( ZLIB_DLL )
	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	QCOW_TEST_ASSERT_EQUAL_SIZE(
	 "uncompressed_data_size",
	 uncompressed_data_size,
	 (size_t) 8 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "error",
	 error );
#else
	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );
#endif /* ( defined( HAVE_ZLIB ) && defined( HAVE_ZLIB_INFLATE ) ) || defined( ZLIB_DLL ) */

#if defined( HAVE_QCOW_TEST_MEMORY ) && ( ( defined( HAVE_ZLIB ) && defined( HAVE_ZLIB_INFLATE ) ) || defined( ZLIB_DLL ) )

	for( test_number = 0;
	     test_number < number_of_malloc_fail_tests;
	     test_number++ )
	{
		/* Test libqcow_decompress_data with malloc failing
		 */
		qcow_test_malloc_attempts_before_fail = test_number;
		uncompressed_data_size                = sizeof( qcow_test_compression_uncompressed_data );

		result = libqcow_decompress_data(
		          qcow_test_compression_compressed_data,
		          sizeof( qcow_test_compression_compressed_data ),
		          LIBQCOW_COMPRESSION_METHOD_DEFLATE,
		          qcow_test_compression_uncompressed_data,
		          &uncompressed_data_size,
		          &error );

		if( qcow_test_malloc_attempts_before_fail != -1 )
		{
			qcow_test_malloc_attempts_before_fail = -1;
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
	for( test_number = 0;
	     test_number < number_of_memset_fail_tests;
	     test_number++ )
	{
		/* Test libqcow_decompress_data with memset failing
		 */
		qcow_test_memset_attempts_before_fail = test_number;
		uncompressed_data_size                = sizeof( qcow_test_compression_uncompressed_data );

		result = libqcow_decompress_data(
		          qcow_test_compression_compressed_data,
		          sizeof( qcow_test_compression_compressed_data ),
		          LIBQCOW_COMPRESSION_METHOD_DEFLATE,
		          qcow_test_compression_uncompressed_data,
		          &uncompressed_data_size,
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
	/* Test libqcow_decompress_data with malloc failing in inflate, which
	 * allocates a window when the uncompressed data does not fit in the buffer
	 */
	qcow_test_malloc_attempts_before_fail = 1;
	uncompressed_data_size                = 16;

	result = libqcow_decompress_data(
	          qcow_test_compression_compressed_data,
	          sizeof( qcow_test_compression_compressed_data ),
	          LIBQCOW_COMPRESSION_METHOD_DEFLATE,
	          qcow_test_compression_uncompressed_data,
	          &uncompressed_data_size,
	          &error );

	if( qcow_test_malloc_attempts_before_fail != -1 )
	{
		qcow_test_malloc_attempts_before_fail = -1;
	}
	else
	{
		QCOW_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		QCOW_TEST_ASSERT_EQUAL_SIZE(
		 "uncompressed_data_size",
		 uncompressed_data_size,
		 (size_t) 0 );

		QCOW_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		QCOW_TEST_ASSERT_EQUAL_INT(
		 "error_matches",
		 libcerror_error_matches(
		  error,
		  LIBCERROR_ERROR_DOMAIN_MEMORY,
		  LIBCERROR_MEMORY_ERROR_INSUFFICIENT ),
		 1 );

		libcerror_error_free(
		 &error );
	}
#endif /* defined( HAVE_QCOW_TEST_MEMORY ) && ( ( defined( HAVE_ZLIB ) && defined( HAVE_ZLIB_INFLATE ) ) || defined( ZLIB_DLL ) ) */

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

#if defined( HAVE_QCOW_TEST_MEMORY ) && defined( OPTIMIZATION_DISABLED )

/* Tests the deflate decompression functions with failing memory functions
 * Returns 1 if successful or 0 if not
 */
int qcow_test_compression_deflate_failing_memory_functions(
     void )
{
	uint8_t uncompressed_data[ 8192 ];

	/* zlib data with a stored, a fixed Huffman and a dynamic Huffman block
	 */
	uint8_t stored_data[ 15 ]        = {
		0x78, 0x01, 0x01, 0x04, 0x00, 0xfb, 0xff, 0x41, 0x42, 0x43, 0x44, 0x02, 0x98, 0x01, 0x0b };
	uint8_t fixed_data[ 9 ]          = {
		0x78, 0x9c, 0x4b, 0x04, 0x00, 0x00, 0x62, 0x00, 0x62 };
	uint8_t dynamic_data[ 35 ]       = {
		0x78, 0xda, 0x1d, 0x88, 0xc1, 0x11, 0x00, 0x30, 0x0c, 0x40, 0x66, 0x25, 0xf6, 0x9f, 0xa1, 0x69,
		0x1e, 0xee, 0x20, 0x03, 0xf2, 0x59, 0x09, 0x26, 0xdb, 0xd6, 0xfb, 0xa9, 0xe1, 0xf4, 0x00, 0x39,
		0x8c, 0x0f, 0x51 };

	libcerror_error_t *error         = NULL;
	const uint8_t *compressed_data   = NULL;
	int *attempts_before_fail        = NULL;
	size_t compressed_data_size      = 0;
	size_t uncompressed_data_size    = 0;
	int data_index                   = 0;
	int function_index               = 0;
	int result                       = 0;
	int test_number                  = 0;

	for( data_index = 0;
	     data_index < 3;
	     data_index++ )
	{
		if( data_index == 0 )
		{
			compressed_data      = stored_data;
			compressed_data_size = 15;
		}
		else if( data_index == 1 )
		{
			compressed_data      = fixed_data;
			compressed_data_size = 9;
		}
		else
		{
			compressed_data      = dynamic_data;
			compressed_data_size = 35;
		}
		for( function_index = 0;
		     function_index < 6;
		     function_index++ )
		{
			if( ( function_index % 3 ) == 0 )
			{
				attempts_before_fail = &qcow_test_malloc_attempts_before_fail;
			}
			else if( ( function_index % 3 ) == 1 )
			{
				attempts_before_fail = &qcow_test_memset_attempts_before_fail;
			}
			else
			{
				attempts_before_fail = &qcow_test_memcpy_attempts_before_fail;
			}
			/* Fail every call of the memory function in turn until decompression succeeds
			 */
			for( test_number = 0;
			     test_number < 128;
			     test_number++ )
			{
				uncompressed_data_size = 8192;

				*attempts_before_fail = test_number;

				if( function_index < 3 )
				{
					result = libqcow_deflate_decompress_zlib(
					          compressed_data,
					          compressed_data_size,
					          uncompressed_data,
					          &uncompressed_data_size,
					          &error );
				}
				else
				{
					result = libqcow_deflate_decompress(
					          &( compressed_data[ 2 ] ),
					          compressed_data_size - 6,
					          uncompressed_data,
					          &uncompressed_data_size,
					          &error );
				}
				if( *attempts_before_fail != -1 )
				{
					*attempts_before_fail = -1;

					QCOW_TEST_ASSERT_EQUAL_INT(
					 "result",
					 result,
					 1 );

					test_number = 128;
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
	return( 0 );
}

#endif /* defined( HAVE_QCOW_TEST_MEMORY ) && defined( OPTIMIZATION_DISABLED ) */

#if defined( QCOW_TEST_FUNCTION_HOOKS ) && defined( HAVE_ZLIB ) && defined( HAVE_ZLIB_INFLATE )

/* Tests libqcow_decompress_data with a failing zlib
 * Returns 1 if successful or 0 if not
 */
int qcow_test_compression_decompress_data_failing_zlib(
     void )
{
	libcerror_error_t *error      = NULL;
	size_t uncompressed_data_size = 0;
	int result                    = 0;
	int test_number               = 0;

	/* Fail inflate and inflateEnd
	 */
	for( test_number = 0;
	     test_number < 2;
	     test_number++ )
	{
		if( test_number == 0 )
		{
			qcow_test_inflate_attempts_before_fail = 0;
		}
		else
		{
			qcow_test_inflateEnd_attempts_before_fail = 0;
		}
		uncompressed_data_size = sizeof( qcow_test_compression_uncompressed_data );

		result = libqcow_decompress_data(
		          qcow_test_compression_compressed_data,
		          sizeof( qcow_test_compression_compressed_data ),
		          LIBQCOW_COMPRESSION_METHOD_DEFLATE,
		          qcow_test_compression_uncompressed_data,
		          &uncompressed_data_size,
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
	return( 1 );

on_error:
	qcow_test_inflate_attempts_before_fail    = -1;
	qcow_test_inflateEnd_attempts_before_fail = -1;

	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

#endif /* defined( QCOW_TEST_FUNCTION_HOOKS ) && defined( HAVE_ZLIB ) && defined( HAVE_ZLIB_INFLATE ) */

#endif /* defined( __GNUC__ ) && !defined( LIBQCOW_DLL_IMPORT ) */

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

#if defined( __GNUC__ ) && !defined( LIBQCOW_DLL_IMPORT )

	QCOW_TEST_RUN(
	 "libqcow_decompress_data",
	 qcow_test_compression_decompress_data );

#if defined( QCOW_TEST_FUNCTION_HOOKS ) && defined( HAVE_ZLIB ) && defined( HAVE_ZLIB_INFLATE )

	QCOW_TEST_RUN(
	 "libqcow_decompress_data_failing_zlib",
	 qcow_test_compression_decompress_data_failing_zlib );

#endif /* defined( QCOW_TEST_FUNCTION_HOOKS ) && defined( HAVE_ZLIB ) && defined( HAVE_ZLIB_INFLATE ) */

#if defined( HAVE_QCOW_TEST_MEMORY ) && defined( OPTIMIZATION_DISABLED )

	QCOW_TEST_RUN(
	 "libqcow_deflate_decompress_failing_memory_functions",
	 qcow_test_compression_deflate_failing_memory_functions );

#endif /* defined( HAVE_QCOW_TEST_MEMORY ) && defined( OPTIMIZATION_DISABLED ) */

#endif /* defined( __GNUC__ ) && !defined( LIBQCOW_DLL_IMPORT ) */

	return( EXIT_SUCCESS );

#if defined( __GNUC__ ) && !defined( LIBQCOW_DLL_IMPORT )

on_error:
	return( EXIT_FAILURE );

#endif
}
