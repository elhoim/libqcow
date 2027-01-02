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

#if !defined( _QCOW_TEST_FUNCTIONS_H )
#define _QCOW_TEST_FUNCTIONS_H

#include <common.h>
#include <types.h>

#include "qcow_test_libbfio.h"
#include "qcow_test_libcerror.h"

#if defined( __cplusplus )
extern "C" {
#endif

int qcow_test_get_narrow_source(
     const system_character_t *source,
     char *narrow_string,
     size_t narrow_string_size,
     libcerror_error_t **error );

#if defined( HAVE_WIDE_CHARACTER_TYPE )

int qcow_test_get_wide_source(
     const system_character_t *source,
     wchar_t *wide_string,
     size_t wide_string_size,
     libcerror_error_t **error );

#endif /* defined( HAVE_WIDE_CHARACTER_TYPE ) */

int qcow_test_open_file_io_handle(
     libbfio_handle_t **file_io_handle,
     uint8_t *data,
     size_t data_size,
     libcerror_error_t **error );

int qcow_test_close_file_io_handle(
     libbfio_handle_t **file_io_handle,
     libcerror_error_t **error );

/* The IO handle of a file IO handle that can fail
 */
typedef struct qcow_test_bfio_handle qcow_test_bfio_handle_t;

struct qcow_test_bfio_handle
{
	uint8_t *data;
	size64_t data_size;
	off64_t offset;
	int is_open;
	int fail_is_open;
	int fail_close;
	int fail_get_size;
};

int qcow_test_bfio_handle_open(
     qcow_test_bfio_handle_t *io_handle,
     int access_flags,
     libcerror_error_t **error );

int qcow_test_bfio_handle_close(
     qcow_test_bfio_handle_t *io_handle,
     libcerror_error_t **error );

ssize_t qcow_test_bfio_handle_read(
         qcow_test_bfio_handle_t *io_handle,
         uint8_t *buffer,
         size_t size,
         libcerror_error_t **error );

off64_t qcow_test_bfio_handle_seek_offset(
         qcow_test_bfio_handle_t *io_handle,
         off64_t offset,
         int whence,
         libcerror_error_t **error );

int qcow_test_bfio_handle_is_open(
     qcow_test_bfio_handle_t *io_handle,
     libcerror_error_t **error );

int qcow_test_bfio_handle_get_size(
     qcow_test_bfio_handle_t *io_handle,
     size64_t *size,
     libcerror_error_t **error );

int qcow_test_bfio_handle_initialize(
     libbfio_handle_t **file_io_handle,
     qcow_test_bfio_handle_t *io_handle,
     libcerror_error_t **error );

#if !defined( WINAPI ) && !defined( __CYGWIN__ ) && !defined( HAVE_WIDE_SYSTEM_CHARACTER )
#define HAVE_QCOW_TEST_RUN_MAIN		1

int qcow_test_run_main(
     int (*main_function)( int argc, char * const argv[] ),
     char * const argv[],
     const char *output_filename,
     char *output,
     size_t output_size );

int qcow_test_write_tools_image(
     const char *filename,
     const char *backing_filename );

#endif /* !defined( WINAPI ) && !defined( __CYGWIN__ ) && !defined( HAVE_WIDE_SYSTEM_CHARACTER ) */

#if defined( __cplusplus )
}
#endif

#endif /* !defined( _QCOW_TEST_FUNCTIONS_H ) */

