/*
 * Tools qcowinfo program test program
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
#include <types.h>

#if defined( HAVE_STDLIB_H ) || defined( WINAPI )
#include <stdlib.h>
#endif

#if defined( HAVE_UNISTD_H )
#include <unistd.h>
#endif

#include <string.h>

#include "qcow_test_function_hooks.h"
#include "qcow_test_functions.h"
#include "qcow_test_libcerror.h"
#include "qcow_test_libcnotify.h"
#include "qcow_test_macros.h"
#include "qcow_test_memory.h"
#include "qcow_test_rwlock.h"
#include "qcow_test_unused.h"

#include "../qcowtools/info_handle.h"
#include "../qcowtools/qcowtools_signal.h"

/* The main function of the tool is renamed by the build, that of the test is not
 */
#undef main
#undef wmain

#if defined( HAVE_QCOW_TEST_RUN_MAIN )

extern info_handle_t *qcowinfo_info_handle;

extern int qcowinfo_abort;

int qcowinfo_main(
     int argc,
     char * const argv[] );

void qcowinfo_signal_handler(
      qcowtools_signal_t signal );

/* The output of the last run of qcowinfo
 */
char qcow_test_tools_qcowinfo_output[ 4096 ];

/* Runs qcowinfo with arguments that end with NULL
 * Returns the exit status or -1 on error
 */
int qcow_test_tools_qcowinfo_run(
     char * const arguments[] )
{
	return( qcow_test_run_main(
	         &qcowinfo_main,
	         arguments,
	         "qcow_test_tools_qcowinfo_output.txt",
	         qcow_test_tools_qcowinfo_output,
	         4096 ) );
}

/* Tests the options and the error and regular cases of the qcowinfo main function
 * Returns 1 if successful or 0 if not
 */
int qcow_test_tools_qcowinfo_main(
     void )
{
	char *arguments[ 6 ][ 4 ] = {
		{ "qcowinfo", "-h", NULL },
		{ "qcowinfo", "-V", NULL },
		{ "qcowinfo", "-Z", NULL },
		{ "qcowinfo", "-v", NULL },
		{ "qcowinfo", "qcow_test_tools_qcowinfo_missing.qcow2", NULL },
		{ "qcowinfo", "-v", "qcow_test_tools_qcowinfo.qcow2", NULL } };

	int expected_results[ 6 ] = {
		EXIT_SUCCESS,
		EXIT_SUCCESS,
		EXIT_FAILURE,
		EXIT_FAILURE,
		EXIT_FAILURE,
		EXIT_SUCCESS };

	const char *messages[ 6 ] = {
		"Usage: qcowinfo",
		"Copyright",
		"Invalid argument: -Z",
		"Missing source file.",
		"Unable to open source file.",
		"512 bytes" };

	char *image_arguments[ 3 ] = {
		"qcowinfo", "qcow_test_tools_qcowinfo.qcow2", NULL };

	int result      = 0;
	int test_number = 0;

	result = qcow_test_write_tools_image(
	          "qcow_test_tools_qcowinfo.qcow2",
	          NULL );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	for( test_number = 0;
	     test_number < 6;
	     test_number++ )
	{
		result = qcow_test_tools_qcowinfo_run(
		          arguments[ test_number ] );

		QCOW_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 expected_results[ test_number ] );

		QCOW_TEST_ASSERT_IS_NOT_NULL(
		 messages[ test_number ],
		 strstr(
		  qcow_test_tools_qcowinfo_output,
		  messages[ test_number ] ) );
	}
	/* A backing filename that is not valid UTF-8 cannot be printed
	 */
	result = qcow_test_write_tools_image(
	          "qcow_test_tools_qcowinfo.qcow2",
	          "\xff\xfe" );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = qcow_test_tools_qcowinfo_run(
	          image_arguments );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 EXIT_FAILURE );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "message",
	 strstr(
	  qcow_test_tools_qcowinfo_output,
	  "Unable to print file information." ) );

	remove(
	 "qcow_test_tools_qcowinfo.qcow2" );

	return( 1 );

on_error:
	remove(
	 "qcow_test_tools_qcowinfo.qcow2" );

	return( 0 );
}

/* Tests the qcowinfo_signal_handler function
 * Returns 1 if successful or 0 if not
 */
int qcow_test_tools_qcowinfo_signal_handler(
     void )
{
	/* A zero filled block of memory used as a file without an IO handle
	 */
	uint64_t file_data[ 128 ];

	info_handle_t fake_handle;

	char output[ 1024 ];

	FILE *output_stream = NULL;
	size_t read_count   = 0;
	int result          = 0;
	int stderr_copy     = -1;
	int stdin_copy      = -1;
	int test_number     = 0;

	if( memory_set(
	     file_data,
	     0,
	     sizeof( file_data ) ) == NULL )
	{
		return( 0 );
	}
	if( memory_set(
	     &fake_handle,
	     0,
	     sizeof( info_handle_t ) ) == NULL )
	{
		return( 0 );
	}
	fake_handle.input_file    = (libqcow_file_t *) file_data;
	fake_handle.notify_stream = stdout;

	stdin_copy = dup(
	              0 );

	QCOW_TEST_ASSERT_NOT_EQUAL_INT(
	 "stdin_copy",
	 stdin_copy,
	 -1 );

	result = libcnotify_stream_set(
	          stderr,
	          NULL );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Capture the messages of the signal handler
	 * Note that on success dup2 returns 0 on Windows and the new descriptor elsewhere
	 */
	output_stream = file_stream_open(
	                 "qcow_test_tools_qcowinfo_output.txt",
	                 "w+" );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "output_stream",
	 output_stream );

	stderr_copy = dup(
	               2 );

	QCOW_TEST_ASSERT_NOT_EQUAL_INT(
	 "stderr_copy",
	 stderr_copy,
	 -1 );

	result = dup2(
	          fileno(
	           output_stream ),
	          2 );

	QCOW_TEST_ASSERT_NOT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	/* Without a handle, and with a handle that cannot be signalled to abort
	 * while stdin is already closed
	 */
	for( test_number = 0;
	     test_number < 2;
	     test_number++ )
	{
		qcowinfo_info_handle = ( test_number == 0 ) ? NULL : &fake_handle;
		qcowinfo_abort       = 0;

		qcowinfo_signal_handler(
		 0 );

		QCOW_TEST_ASSERT_EQUAL_INT(
		 "qcowinfo_abort",
		 qcowinfo_abort,
		 1 );

		result = close(
		          0 );

		QCOW_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );
	}
	qcowinfo_info_handle = NULL;

	result = dup2(
	          stdin_copy,
	          0 );

	QCOW_TEST_ASSERT_NOT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	close(
	 stdin_copy );

	stdin_copy = -1;

	fflush(
	 stderr );

	result = dup2(
	          stderr_copy,
	          2 );

	QCOW_TEST_ASSERT_NOT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	close(
	 stderr_copy );

	stderr_copy = -1;

	rewind(
	 output_stream );

	read_count = file_stream_read(
	              output_stream,
	              output,
	              1023 );

	output[ read_count ] = 0;

	file_stream_close(
	 output_stream );

	remove(
	 "qcow_test_tools_qcowinfo_output.txt" );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "message",
	 strstr(
	  output,
	  "unable to signal info handle to abort." ) );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "message",
	 strstr(
	  output,
	  "unable to close stdin." ) );

	return( 1 );

on_error:
	qcowinfo_info_handle = NULL;

	if( stdin_copy != -1 )
	{
		dup2(
		 stdin_copy,
		 0 );
		close(
		 stdin_copy );
	}
	if( stderr_copy != -1 )
	{
		dup2(
		 stderr_copy,
		 2 );
		close(
		 stderr_copy );
	}
	if( output_stream != NULL )
	{
		file_stream_close(
		 output_stream );
	}
	return( 0 );
}

#if defined( QCOW_TEST_FUNCTION_HOOKS ) && defined( HAVE_QCOW_TEST_MEMORY ) && defined( OPTIMIZATION_DISABLED )

/* Tests the qcowinfo main function with failing functions
 * Returns 1 if successful or 0 if not
 */
int qcow_test_tools_qcowinfo_main_failing_functions(
     void )
{
	const char *messages[ 5 ] = {
		"Unable to initialize output settings.",
		"Unable to initialize info handle.",
		"Unable to open source file.",
		"Unable to close info handle.",
		"Unable to free info handle." };
	char *arguments[ 3 ]      = {
		"qcowinfo", "qcow_test_tools_qcowinfo.qcow2", NULL };
	int message_seen[ 5 ];

	int *attempts_before_fail = NULL;
	int function_index        = 0;
	int message_index         = 0;
	int number_of_functions   = 3;
	int result                = 0;
	int test_number           = 0;

	if( memory_set(
	     message_seen,
	     0,
	     sizeof( message_seen ) ) == NULL )
	{
		return( 0 );
	}
#if defined( HAVE_QCOW_TEST_RWLOCK_HOOK )
	number_of_functions = 4;
#endif

	result = qcow_test_write_tools_image(
	          "qcow_test_tools_qcowinfo.qcow2",
	          NULL );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	for( function_index = 0;
	     function_index < number_of_functions;
	     function_index++ )
	{
		switch( function_index )
		{
			case 0:
				attempts_before_fail = &qcow_test_setvbuf_attempts_before_fail;
				break;

			case 1:
				attempts_before_fail = &qcow_test_malloc_attempts_before_fail;
				break;

			case 2:
				attempts_before_fail = &qcow_test_memset_attempts_before_fail;
				break;

#if defined( HAVE_QCOW_TEST_RWLOCK_HOOK )
			case 3:
				attempts_before_fail = &qcow_test_pthread_rwlock_destroy_attempts_before_fail;
				break;
#endif
			default:
				break;
		}
		/* Fail every call of the function in turn until it is not called again
		 */
		for( test_number = 0;
		     test_number < 128;
		     test_number++ )
		{
			*attempts_before_fail = test_number;

			result = qcow_test_tools_qcowinfo_run(
			          arguments );

			if( *attempts_before_fail != -1 )
			{
				*attempts_before_fail = -1;

				QCOW_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 EXIT_SUCCESS );

				test_number = 128;
			}
			for( message_index = 0;
			     message_index < 5;
			     message_index++ )
			{
				if( strstr(
				     qcow_test_tools_qcowinfo_output,
				     messages[ message_index ] ) != NULL )
				{
					QCOW_TEST_ASSERT_EQUAL_INT(
					 "result",
					 result,
					 EXIT_FAILURE );

					message_seen[ message_index ] = 1;
				}
			}
		}
	}
	/* Every error message must have been printed by one of the failures
	 */
	for( message_index = 0;
	     message_index < 5;
	     message_index++ )
	{
		if( ( number_of_functions < 4 )
		 && ( message_index == 4 ) )
		{
			continue;
		}
		QCOW_TEST_ASSERT_EQUAL_INT(
		 messages[ message_index ],
		 message_seen[ message_index ],
		 1 );
	}
	remove(
	 "qcow_test_tools_qcowinfo.qcow2" );

	return( 1 );

on_error:
	qcow_test_malloc_attempts_before_fail  = -1;
	qcow_test_memset_attempts_before_fail  = -1;
	qcow_test_setvbuf_attempts_before_fail = -1;

#if defined( HAVE_QCOW_TEST_RWLOCK_HOOK )
	qcow_test_pthread_rwlock_destroy_attempts_before_fail = -1;
#endif

	remove(
	 "qcow_test_tools_qcowinfo.qcow2" );

	return( 0 );
}

#endif /* defined( QCOW_TEST_FUNCTION_HOOKS ) && defined( HAVE_QCOW_TEST_MEMORY ) && defined( OPTIMIZATION_DISABLED ) */

#endif /* defined( HAVE_QCOW_TEST_RUN_MAIN ) */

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

#if defined( HAVE_QCOW_TEST_RUN_MAIN )

	QCOW_TEST_RUN(
	 "qcowinfo_main",
	 qcow_test_tools_qcowinfo_main );

	QCOW_TEST_RUN(
	 "qcowinfo_signal_handler",
	 qcow_test_tools_qcowinfo_signal_handler );

#if defined( QCOW_TEST_FUNCTION_HOOKS ) && defined( HAVE_QCOW_TEST_MEMORY ) && defined( OPTIMIZATION_DISABLED )

	QCOW_TEST_RUN(
	 "qcowinfo_main_failing_functions",
	 qcow_test_tools_qcowinfo_main_failing_functions );

#endif /* defined( QCOW_TEST_FUNCTION_HOOKS ) && defined( HAVE_QCOW_TEST_MEMORY ) && defined( OPTIMIZATION_DISABLED ) */

#endif /* defined( HAVE_QCOW_TEST_RUN_MAIN ) */

	return( EXIT_SUCCESS );

#if defined( HAVE_QCOW_TEST_RUN_MAIN )

on_error:
	return( EXIT_FAILURE );

#endif
}

