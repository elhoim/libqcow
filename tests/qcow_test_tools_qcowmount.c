/*
 * Tools qcowmount program test program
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

#include "../qcowtools/mount_fuse.h"
#include "../qcowtools/mount_handle.h"
#include "../qcowtools/qcowtools_signal.h"

/* The fuse functions are replaced so that no file system is mounted
 */
#if defined( HAVE_LIBFUSE3 ) && !defined( __APPLE__ ) && !defined( WINAPI ) && !defined( __CYGWIN__ )

/* As of version 3.17 libfuse defines fuse_new as an inline function or macro of a versioned function
 */
#if ( FUSE_MAJOR_VERSION == 3 ) && ( FUSE_MINOR_VERSION < 17 )
#define HAVE_QCOW_TEST_FUSE_STUBS	1
#endif

#endif /* defined( HAVE_LIBFUSE3 ) && !defined( __APPLE__ ) && !defined( WINAPI ) && !defined( __CYGWIN__ ) */

/* The main function of the tool is renamed by the build, that of the test is not
 */
#undef main
#undef wmain

#if defined( HAVE_QCOW_TEST_RUN_MAIN )

extern mount_handle_t *qcowmount_mount_handle;

extern int qcowmount_abort;

int qcowmount_main(
     int argc,
     char * const argv[] );

void qcowmount_signal_handler(
      qcowtools_signal_t signal );

#if defined( HAVE_QCOW_TEST_FUSE_STUBS )

/* The number of calls of a fuse function before it fails, or -1 to not fail
 */
int qcow_test_fuse_new_attempts_before_fail       = -1;
int qcow_test_fuse_mount_attempts_before_fail     = -1;
int qcow_test_fuse_daemonize_attempts_before_fail = -1;
int qcow_test_fuse_loop_attempts_before_fail      = -1;
int qcow_test_fuse_add_arg_attempts_before_fail   = -1;

/* The values passed to the fuse functions
 */
struct fuse_operations qcow_test_fuse_operations;
char qcow_test_fuse_arguments[ 64 ];
int qcow_test_fuse_getattr_result    = 0;
int qcow_test_fuse_number_of_daemons = 0;

/* Determines if a fuse function needs to fail
 * Returns 1 if the function needs to fail or 0 if not
 */
int qcow_test_fuse_fails(
     int *attempts_before_fail )
{
	if( *attempts_before_fail == 0 )
	{
		*attempts_before_fail = -1;

		return( 1 );
	}
	else if( *attempts_before_fail > 0 )
	{
		*attempts_before_fail -= 1;
	}
	return( 0 );
}

int fuse_opt_add_arg(
     struct fuse_args *arguments QCOW_TEST_ATTRIBUTE_UNUSED,
     const char *argument )
{
	QCOW_TEST_UNREFERENCED_PARAMETER( arguments )

	if( qcow_test_fuse_fails(
	     &qcow_test_fuse_add_arg_attempts_before_fail ) != 0 )
	{
		return( -1 );
	}
	if( ( narrow_string_length(
	       qcow_test_fuse_arguments ) + narrow_string_length(
	                                     argument ) + 2 ) <= 64 )
	{
		strcat(
		 qcow_test_fuse_arguments,
		 argument );
		strcat(
		 qcow_test_fuse_arguments,
		 ";" );
	}
	return( 0 );
}

void fuse_opt_free_args(
      struct fuse_args *arguments QCOW_TEST_ATTRIBUTE_UNUSED )
{
	QCOW_TEST_UNREFERENCED_PARAMETER( arguments )

	if( qcowmount_mount_handle != NULL )
	{
		mount_handle_close(
		 qcowmount_mount_handle,
		 NULL );
	}
}

#if defined( fuse_new )
struct fuse *fuse_new_30(
#else
struct fuse *fuse_new(
#endif
              struct fuse_args *arguments QCOW_TEST_ATTRIBUTE_UNUSED,
              const struct fuse_operations *operations,
              size_t operations_size QCOW_TEST_ATTRIBUTE_UNUSED,
              void *private_data QCOW_TEST_ATTRIBUTE_UNUSED )
{
	QCOW_TEST_UNREFERENCED_PARAMETER( arguments )
	QCOW_TEST_UNREFERENCED_PARAMETER( operations_size )
	QCOW_TEST_UNREFERENCED_PARAMETER( private_data )

	if( qcow_test_fuse_fails(
	     &qcow_test_fuse_new_attempts_before_fail ) != 0 )
	{
		return( NULL );
	}
	qcow_test_fuse_operations = *operations;

	return( (struct fuse *) &qcow_test_fuse_operations );
}

int fuse_mount(
     struct fuse *fuse_handle QCOW_TEST_ATTRIBUTE_UNUSED,
     const char *mount_point )
{
	QCOW_TEST_UNREFERENCED_PARAMETER( fuse_handle )

	if( ( qcow_test_fuse_fails(
	       &qcow_test_fuse_mount_attempts_before_fail ) != 0 )
	 || ( strcmp(
	       mount_point,
	       "mount_point" ) != 0 ) )
	{
		return( -1 );
	}
	return( 0 );
}

int fuse_daemonize(
     int foreground QCOW_TEST_ATTRIBUTE_UNUSED )
{
	QCOW_TEST_UNREFERENCED_PARAMETER( foreground )

	qcow_test_fuse_number_of_daemons++;

	if( qcow_test_fuse_fails(
	     &qcow_test_fuse_daemonize_attempts_before_fail ) != 0 )
	{
		return( -1 );
	}
	return( 0 );
}

int fuse_loop(
     struct fuse *fuse_handle QCOW_TEST_ATTRIBUTE_UNUSED )
{
	mount_fuse_stat_t stat_info;

	QCOW_TEST_UNREFERENCED_PARAMETER( fuse_handle )

	if( qcow_test_fuse_fails(
	     &qcow_test_fuse_loop_attempts_before_fail ) != 0 )
	{
		return( -1 );
	}
	qcow_test_fuse_getattr_result = qcow_test_fuse_operations.getattr(
	                                 "/qcow1",
	                                 &stat_info,
	                                 NULL );

	return( 0 );
}

void fuse_unmount(
      struct fuse *fuse_handle QCOW_TEST_ATTRIBUTE_UNUSED )
{
	QCOW_TEST_UNREFERENCED_PARAMETER( fuse_handle )
}

void fuse_destroy(
      struct fuse *fuse_handle QCOW_TEST_ATTRIBUTE_UNUSED )
{
	QCOW_TEST_UNREFERENCED_PARAMETER( fuse_handle )

	/* Destroy the file system as libfuse does
	 */
	qcow_test_fuse_operations.destroy(
	 NULL );
}

#endif /* defined( HAVE_QCOW_TEST_FUSE_STUBS ) */

/* The output of the last run of qcowmount
 */
char qcow_test_tools_qcowmount_output[ 4096 ];

/* Runs qcowmount with arguments that end with NULL
 * Returns the exit status or -1 on error
 */
int qcow_test_tools_qcowmount_run(
     char * const arguments[] )
{
	return( qcow_test_run_main(
	         &qcowmount_main,
	         arguments,
	         "qcow_test_tools_qcowmount_output.txt",
	         qcow_test_tools_qcowmount_output,
	         4096 ) );
}

/* Tests the options and the error cases of the qcowmount main function before mounting
 * Returns 1 if successful or 0 if not
 */
int qcow_test_tools_qcowmount_main(
     void )
{
	char *arguments[ 7 ][ 6 ] = {
		{ "qcowmount", "-h", NULL },
		{ "qcowmount", "-V", NULL },
		{ "qcowmount", "-Z", NULL },
		{ "qcowmount", "-v", NULL },
		{ "qcowmount", "qcow_test_tools_qcowmount.qcow2", NULL },
		{ "qcowmount", "-k", "00", "qcow_test_tools_qcowmount.qcow2", "mount_point", NULL },
		{ "qcowmount", "qcow_test_tools_qcowmount_missing.qcow2", "mount_point", NULL } };

	int expected_results[ 7 ] = {
		EXIT_SUCCESS,
		EXIT_SUCCESS,
		EXIT_FAILURE,
		EXIT_FAILURE,
		EXIT_FAILURE,
		EXIT_FAILURE,
		EXIT_FAILURE };

	const char *messages[ 7 ] = {
		"Usage: qcowmount",
		"Copyright",
		"Invalid argument: -Z",
		"Missing source image.",
		"Missing mount point.",
		"Unable to set keys.",
		"Unable to open source image" };

	int result      = 0;
	int test_number = 0;

	result = qcow_test_write_tools_image(
	          "qcow_test_tools_qcowmount.qcow2",
	          NULL );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	for( test_number = 0;
	     test_number < 7;
	     test_number++ )
	{
		result = qcow_test_tools_qcowmount_run(
		          arguments[ test_number ] );

		QCOW_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 expected_results[ test_number ] );

		QCOW_TEST_ASSERT_IS_NOT_NULL(
		 messages[ test_number ],
		 strstr(
		  qcow_test_tools_qcowmount_output,
		  messages[ test_number ] ) );
	}
	remove(
	 "qcow_test_tools_qcowmount.qcow2" );

	return( 1 );

on_error:
	remove(
	 "qcow_test_tools_qcowmount.qcow2" );

	return( 0 );
}

#if defined( HAVE_QCOW_TEST_FUSE_STUBS )

/* Tests mounting with the qcowmount main function
 * Returns 1 if successful or 0 if not
 */
int qcow_test_tools_qcowmount_main_mount(
     void )
{
	const char *messages[ 4 ] = {
		"Unable to create fuse handle.",
		"Unable to fuse mount file system.",
		"Unable to daemonize fuse.",
		"Unable to run fuse loop." };

	char *arguments[ 4 ]         = {
		"qcowmount", "qcow_test_tools_qcowmount.qcow2", "mount_point", NULL };
	char *keys_arguments[ 8 ]    = {
		"qcowmount", "-k", "30313233343536373839616263646566", "-p", "password",
		"qcow_test_tools_qcowmount.qcow2", "mount_point", NULL };
	char *options_arguments[ 7 ] = {
		"qcowmount", "-v", "-X", "allow_other", "qcow_test_tools_qcowmount.qcow2",
		"mount_point", NULL };

	int *attempts_before_fail[ 4 ];

	int result      = 0;
	int test_number = 0;

	attempts_before_fail[ 0 ] = &qcow_test_fuse_new_attempts_before_fail;
	attempts_before_fail[ 1 ] = &qcow_test_fuse_mount_attempts_before_fail;
	attempts_before_fail[ 2 ] = &qcow_test_fuse_daemonize_attempts_before_fail;
	attempts_before_fail[ 3 ] = &qcow_test_fuse_loop_attempts_before_fail;

	result = qcow_test_write_tools_image(
	          "qcow_test_tools_qcowmount.qcow2",
	          NULL );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Without verbose output the process is daemonized
	 */
	qcow_test_fuse_arguments[ 0 ]    = 0;
	qcow_test_fuse_getattr_result    = -1;
	qcow_test_fuse_number_of_daemons = 0;

	result = qcow_test_tools_qcowmount_run(
	          keys_arguments );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 EXIT_SUCCESS );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "getattr_result",
	 qcow_test_fuse_getattr_result,
	 0 );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "number_of_daemons",
	 qcow_test_fuse_number_of_daemons,
	 1 );

	QCOW_TEST_ASSERT_IS_NULL(
	 "qcowmount_mount_handle",
	 qcowmount_mount_handle );

	/* Extended options are passed to fuse
	 */
	result = qcow_test_tools_qcowmount_run(
	          options_arguments );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 EXIT_SUCCESS );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "number_of_daemons",
	 qcow_test_fuse_number_of_daemons,
	 1 );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "arguments",
	 strcmp(
	  qcow_test_fuse_arguments,
	  ";-o;allow_other;" ),
	 0 );

	/* Each of the 3 fuse arguments cannot be added
	 */
	for( test_number = 0;
	     test_number < 3;
	     test_number++ )
	{
		qcow_test_fuse_add_arg_attempts_before_fail = test_number;

		result = qcow_test_tools_qcowmount_run(
		          options_arguments );

		QCOW_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 EXIT_FAILURE );

		QCOW_TEST_ASSERT_IS_NOT_NULL(
		 "message",
		 strstr(
		  qcow_test_tools_qcowmount_output,
		  "Unable add fuse arguments." ) );

		QCOW_TEST_ASSERT_IS_NULL(
		 "qcowmount_mount_handle",
		 qcowmount_mount_handle );
	}
	for( test_number = 0;
	     test_number < 4;
	     test_number++ )
	{
		*( attempts_before_fail[ test_number ] ) = 0;

		result = qcow_test_tools_qcowmount_run(
		          arguments );

		QCOW_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 EXIT_FAILURE );

		QCOW_TEST_ASSERT_IS_NOT_NULL(
		 "message",
		 strstr(
		  qcow_test_tools_qcowmount_output,
		  messages[ test_number ] ) );

		QCOW_TEST_ASSERT_IS_NULL(
		 "qcowmount_mount_handle",
		 qcowmount_mount_handle );
	}
	remove(
	 "qcow_test_tools_qcowmount.qcow2" );

	return( 1 );

on_error:
	qcow_test_fuse_add_arg_attempts_before_fail   = -1;
	qcow_test_fuse_new_attempts_before_fail       = -1;
	qcow_test_fuse_mount_attempts_before_fail     = -1;
	qcow_test_fuse_daemonize_attempts_before_fail = -1;
	qcow_test_fuse_loop_attempts_before_fail      = -1;

	remove(
	 "qcow_test_tools_qcowmount.qcow2" );

	return( 0 );
}

#if defined( QCOW_TEST_FUNCTION_HOOKS ) && defined( HAVE_QCOW_TEST_MEMORY ) && defined( OPTIMIZATION_DISABLED )

/* Tests the qcowmount main function with failing functions
 * Returns 1 if successful or 0 if not
 */
int qcow_test_tools_qcowmount_main_failing_functions(
     void )
{
	const char *messages[ 5 ] = {
		"Unable to initialize output settings.",
		"Unable to initialize mount handle.",
		"Unable to set path prefix.",
		"Unable to open source image",
		"Unable to clear fuse operations." };
	char *arguments[ 6 ]      = {
		"qcowmount", "-p", "password", "qcow_test_tools_qcowmount.qcow2", "mount_point", NULL };
	int message_seen[ 5 ];

	int *attempts_before_fail = NULL;
	int function_index        = 0;
	int message_index         = 0;
	int result                = 0;
	int test_number           = 0;

	if( memory_set(
	     message_seen,
	     0,
	     sizeof( message_seen ) ) == NULL )
	{
		return( 0 );
	}
	result = qcow_test_write_tools_image(
	          "qcow_test_tools_qcowmount.qcow2",
	          NULL );

	QCOW_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	for( function_index = 0;
	     function_index < 3;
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

			result = qcow_test_tools_qcowmount_run(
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
				     qcow_test_tools_qcowmount_output,
				     messages[ message_index ] ) != NULL )
				{
					QCOW_TEST_ASSERT_EQUAL_INT(
					 "result",
					 result,
					 EXIT_FAILURE );

					message_seen[ message_index ] = 1;
				}
			}
			QCOW_TEST_ASSERT_IS_NULL(
			 "qcowmount_mount_handle",
			 qcowmount_mount_handle );

			/* The fuse operations are cleared by the last memset before mounting
			 */
			if( ( function_index == 2 )
			 && ( message_seen[ 4 ] != 0 ) )
			{
				break;
			}
		}
	}
	/* Every error message must have been printed by one of the failures
	 */
	for( message_index = 0;
	     message_index < 5;
	     message_index++ )
	{
		QCOW_TEST_ASSERT_EQUAL_INT(
		 messages[ message_index ],
		 message_seen[ message_index ],
		 1 );
	}
	remove(
	 "qcow_test_tools_qcowmount.qcow2" );

	return( 1 );

on_error:
	qcow_test_malloc_attempts_before_fail  = -1;
	qcow_test_memset_attempts_before_fail  = -1;
	qcow_test_setvbuf_attempts_before_fail = -1;

	remove(
	 "qcow_test_tools_qcowmount.qcow2" );

	return( 0 );
}

#endif /* defined( QCOW_TEST_FUNCTION_HOOKS ) && defined( HAVE_QCOW_TEST_MEMORY ) && defined( OPTIMIZATION_DISABLED ) */

#endif /* defined( HAVE_QCOW_TEST_FUSE_STUBS ) */

/* Tests the qcowmount_signal_handler function
 * Returns 1 if successful or 0 if not
 */
int qcow_test_tools_qcowmount_signal_handler(
     void )
{
	mount_file_system_t fake_file_system;
	mount_handle_t fake_handle;

	char output[ 1024 ];

	FILE *output_stream = NULL;
	size_t read_count   = 0;
	int result          = 0;
	int stderr_copy     = -1;
	int stdin_copy      = -1;
	int test_number     = 0;

	if( memory_set(
	     &fake_file_system,
	     0,
	     sizeof( mount_file_system_t ) ) == NULL )
	{
		return( 0 );
	}
	if( memory_set(
	     &fake_handle,
	     0,
	     sizeof( mount_handle_t ) ) == NULL )
	{
		return( 0 );
	}
	/* A file system without a files array
	 */
	fake_handle.file_system = &fake_file_system;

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
	                 "qcow_test_tools_qcowmount_output.txt",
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
		qcowmount_mount_handle = ( test_number == 0 ) ? NULL : &fake_handle;
		qcowmount_abort        = 0;

		qcowmount_signal_handler(
		 0 );

		QCOW_TEST_ASSERT_EQUAL_INT(
		 "qcowmount_abort",
		 qcowmount_abort,
		 1 );

		result = close(
		          0 );

		QCOW_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );
	}
	qcowmount_mount_handle = NULL;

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
	 "qcow_test_tools_qcowmount_output.txt" );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "message",
	 strstr(
	  output,
	  "unable to signal mount handle to abort." ) );

	QCOW_TEST_ASSERT_IS_NOT_NULL(
	 "message",
	 strstr(
	  output,
	  "unable to close stdin." ) );

	return( 1 );

on_error:
	qcowmount_mount_handle = NULL;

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
	 "qcowmount_main",
	 qcow_test_tools_qcowmount_main );

	QCOW_TEST_RUN(
	 "qcowmount_signal_handler",
	 qcow_test_tools_qcowmount_signal_handler );

#if defined( HAVE_QCOW_TEST_FUSE_STUBS )

	QCOW_TEST_RUN(
	 "qcowmount_main_mount",
	 qcow_test_tools_qcowmount_main_mount );

#if defined( QCOW_TEST_FUNCTION_HOOKS ) && defined( HAVE_QCOW_TEST_MEMORY ) && defined( OPTIMIZATION_DISABLED )

	QCOW_TEST_RUN(
	 "qcowmount_main_failing_functions",
	 qcow_test_tools_qcowmount_main_failing_functions );

#endif /* defined( QCOW_TEST_FUNCTION_HOOKS ) && defined( HAVE_QCOW_TEST_MEMORY ) && defined( OPTIMIZATION_DISABLED ) */

#endif /* defined( HAVE_QCOW_TEST_FUSE_STUBS ) */

#endif /* defined( HAVE_QCOW_TEST_RUN_MAIN ) */

	return( EXIT_SUCCESS );

#if defined( HAVE_QCOW_TEST_RUN_MAIN )

on_error:
	return( EXIT_FAILURE );

#endif
}

