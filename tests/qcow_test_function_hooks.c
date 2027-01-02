/*
 * Function hooks for testing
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
#include <types.h>

#if defined( HAVE_SIGNAL_H )
#include <signal.h>
#endif

#if defined( HAVE_STDIO_H )
#include <stdio.h>
#endif

#if defined( HAVE_LOCALE_H )
#include <locale.h>
#endif

#if defined( ENABLE_NLS ) && defined( HAVE_BINDTEXTDOMAIN )
#include <libintl.h>
#endif

#if defined( HAVE_ZLIB ) && defined( HAVE_ZLIB_INFLATE )
#include <zlib.h>
#endif

#if defined( HAVE_GNU_DL_DLSYM ) && defined( __GNUC__ )
#if !defined( __USE_GNU )
#define __USE_GNU
#define QCOW_TEST_DEFINITION_GNU
#endif

#include <dlfcn.h>
#include <stdarg.h>

#if defined( QCOW_TEST_DEFINITION_GNU )
#undef __USE_GNU
#undef QCOW_TEST_DEFINITION_GNU
#endif
#endif /* defined( HAVE_GNU_DL_DLSYM ) && defined( __GNUC__ ) */

#include "qcow_test_function_hooks.h"

#if defined( QCOW_TEST_FUNCTION_HOOKS )

#if defined( HAVE_GNU_DL_DLSYM ) && defined( __GNUC__ )

static int (*qcow_test_real_vfprintf)( FILE *, const char *, va_list ) = NULL;
int qcow_test_fprintf_attempts_before_fail                             = -1;

/* Custom fprintf for testing function error cases
 * Note this function might fail if compiled with optimization
 * Returns the number of characters printed or -1 on error
 */
int fprintf(
     FILE *stream,
     const char *format,
     ... )
{
	va_list argument_list;

	int result = 0;

	if( qcow_test_real_vfprintf == NULL )
	{
		qcow_test_real_vfprintf = dlsym(
		                           RTLD_NEXT,
		                           "vfprintf" );

		if( qcow_test_real_vfprintf == NULL )
		{
			return( -1 );
		}
	}
	if( qcow_test_fprintf_attempts_before_fail == 0 )
	{
		qcow_test_fprintf_attempts_before_fail = -1;

		return( -1 );
	}
	else if( qcow_test_fprintf_attempts_before_fail > 0 )
	{
		qcow_test_fprintf_attempts_before_fail--;
	}
	va_start(
	 argument_list,
	 format );

	result = qcow_test_real_vfprintf(
	          stream,
	          format,
	          argument_list );

	va_end(
	 argument_list );

	return( result );
}

static int (*qcow_test_real_fclose)( FILE * ) = NULL;
int qcow_test_fclose_attempts_before_fail     = -1;

/* Custom fclose for testing function error cases
 * Note this function might fail if compiled with optimization
 * Returns 0 on success or EOF on error
 */
int fclose(
     FILE *stream )
{
	if( qcow_test_real_fclose == NULL )
	{
		qcow_test_real_fclose = dlsym(
		                         RTLD_NEXT,
		                         "fclose" );

		if( qcow_test_real_fclose == NULL )
		{
			return( EOF );
		}
	}
	if( qcow_test_fclose_attempts_before_fail == 0 )
	{
		qcow_test_fclose_attempts_before_fail = -1;

		return( EOF );
	}
	else if( qcow_test_fclose_attempts_before_fail > 0 )
	{
		qcow_test_fclose_attempts_before_fail--;
	}
	return( qcow_test_real_fclose(
	         stream ) );
}

#if defined( HAVE_SIGNAL_H )

/* The type of a signal handler function
 */
typedef void (*qcow_test_sighandler_t)( int );

static qcow_test_sighandler_t (*qcow_test_real_signal)( int, qcow_test_sighandler_t ) = NULL;
int qcow_test_signal_attempts_before_fail                                             = -1;

/* Custom signal for testing function error cases
 * Note this function might fail if compiled with optimization
 * Returns the previous handler on success or SIG_ERR on error
 */
qcow_test_sighandler_t signal(
                        int signum,
                        qcow_test_sighandler_t handler )
{
	if( qcow_test_real_signal == NULL )
	{
		qcow_test_real_signal = dlsym(
		                         RTLD_NEXT,
		                         "signal" );

		if( qcow_test_real_signal == NULL )
		{
			return( SIG_ERR );
		}
	}
	if( qcow_test_signal_attempts_before_fail == 0 )
	{
		qcow_test_signal_attempts_before_fail = -1;

		return( SIG_ERR );
	}
	else if( qcow_test_signal_attempts_before_fail > 0 )
	{
		qcow_test_signal_attempts_before_fail--;
	}
	return( qcow_test_real_signal(
	         signum,
	         handler ) );
}

#endif /* defined( HAVE_SIGNAL_H ) */
#if defined( HAVE_LOCALE_H )

static struct lconv *(*qcow_test_real_localeconv)( void ) = NULL;
int qcow_test_localeconv_attempts_before_fail             = -1;

/* Custom localeconv for testing function error cases
 * Returns the locale conventions or NULL on error
 */
struct lconv *localeconv(
     void )
{
	if( qcow_test_real_localeconv == NULL )
	{
		qcow_test_real_localeconv = dlsym(
		                            RTLD_NEXT,
		                            "localeconv" );

		if( qcow_test_real_localeconv == NULL )
		{
			return( NULL );
		}
	}
	if( qcow_test_localeconv_attempts_before_fail == 0 )
	{
		qcow_test_localeconv_attempts_before_fail = -1;

		return( NULL );
	}
	else if( qcow_test_localeconv_attempts_before_fail > 0 )
	{
		qcow_test_localeconv_attempts_before_fail--;
	}
	return( qcow_test_real_localeconv() );
}

#endif /* defined( HAVE_LOCALE_H ) */

static int (*qcow_test_real_setvbuf)( FILE *, char *, int, size_t ) = NULL;
int qcow_test_setvbuf_attempts_before_fail                          = -1;

/* Custom setvbuf for testing function error cases
 * Returns 0 on success or EOF on error
 */
int setvbuf(
     FILE *stream,
     char *buffer,
     int mode,
     size_t size )
{
	if( qcow_test_real_setvbuf == NULL )
	{
		qcow_test_real_setvbuf = dlsym(
		                         RTLD_NEXT,
		                         "setvbuf" );

		if( qcow_test_real_setvbuf == NULL )
		{
			return( EOF );
		}
	}
	if( qcow_test_setvbuf_attempts_before_fail == 0 )
	{
		qcow_test_setvbuf_attempts_before_fail = -1;

		return( EOF );
	}
	else if( qcow_test_setvbuf_attempts_before_fail > 0 )
	{
		qcow_test_setvbuf_attempts_before_fail--;
	}
	return( qcow_test_real_setvbuf(
	         stream,
	         buffer,
	         mode,
	         size ) );
}

#if defined( ENABLE_NLS ) && defined( HAVE_BINDTEXTDOMAIN )

static char *(*qcow_test_real_bindtextdomain)( const char *, const char * ) = NULL;
int qcow_test_bindtextdomain_attempts_before_fail                           = -1;

/* Custom bindtextdomain for testing function error cases
 * Returns the directory of the message catalog or NULL on error
 */
char *bindtextdomain(
     const char *domain_name,
     const char *directory_name )
{
	if( qcow_test_real_bindtextdomain == NULL )
	{
		qcow_test_real_bindtextdomain = dlsym(
		                                RTLD_NEXT,
		                                "bindtextdomain" );

		if( qcow_test_real_bindtextdomain == NULL )
		{
			return( NULL );
		}
	}
	if( qcow_test_bindtextdomain_attempts_before_fail == 0 )
	{
		qcow_test_bindtextdomain_attempts_before_fail = -1;

		return( NULL );
	}
	else if( qcow_test_bindtextdomain_attempts_before_fail > 0 )
	{
		qcow_test_bindtextdomain_attempts_before_fail--;
	}
	return( qcow_test_real_bindtextdomain(
	         domain_name,
	         directory_name ) );
}

#endif /* defined( ENABLE_NLS ) && defined( HAVE_BINDTEXTDOMAIN ) */

#if defined( HAVE_ZLIB ) && defined( HAVE_ZLIB_INFLATE )

static int (*qcow_test_real_inflate)( z_streamp, int ) = NULL;
int qcow_test_inflate_attempts_before_fail             = -1;

/* Custom inflate for testing function error cases
 * Returns the zlib result or Z_STREAM_ERROR on error
 */
int inflate(
     z_streamp stream,
     int flush )
{
	if( qcow_test_real_inflate == NULL )
	{
		qcow_test_real_inflate = dlsym(
		                         RTLD_NEXT,
		                         "inflate" );

		if( qcow_test_real_inflate == NULL )
		{
			return( Z_STREAM_ERROR );
		}
	}
	if( qcow_test_inflate_attempts_before_fail == 0 )
	{
		qcow_test_inflate_attempts_before_fail = -1;

		return( Z_STREAM_ERROR );
	}
	else if( qcow_test_inflate_attempts_before_fail > 0 )
	{
		qcow_test_inflate_attempts_before_fail--;
	}
	return( qcow_test_real_inflate(
	         stream,
	         flush ) );
}

static int (*qcow_test_real_inflateEnd)( z_streamp ) = NULL;
int qcow_test_inflateEnd_attempts_before_fail        = -1;

/* Custom inflateEnd for testing function error cases
 * The stream is also cleaned up when an error is returned
 * Returns the zlib result or Z_STREAM_ERROR on error
 */
int inflateEnd(
     z_streamp stream )
{
	int result = 0;

	if( qcow_test_real_inflateEnd == NULL )
	{
		qcow_test_real_inflateEnd = dlsym(
		                             RTLD_NEXT,
		                             "inflateEnd" );

		if( qcow_test_real_inflateEnd == NULL )
		{
			return( Z_STREAM_ERROR );
		}
	}
	result = qcow_test_real_inflateEnd(
	          stream );

	if( qcow_test_inflateEnd_attempts_before_fail == 0 )
	{
		qcow_test_inflateEnd_attempts_before_fail = -1;

		return( Z_STREAM_ERROR );
	}
	else if( qcow_test_inflateEnd_attempts_before_fail > 0 )
	{
		qcow_test_inflateEnd_attempts_before_fail--;
	}
	return( result );
}

#endif /* defined( HAVE_ZLIB ) && defined( HAVE_ZLIB_INFLATE ) */

static int (*qcow_test_real_vsnprintf)( char *, size_t, const char *, va_list ) = NULL;
int qcow_test_snprintf_attempts_before_fail                                     = -1;

/* Custom snprintf for testing function error cases
 * Note this function might fail if compiled with optimization
 * Returns the number of characters printed or -1 on error
 */
int snprintf(
     char *string,
     size_t size,
     const char *format,
     ... )
{
	va_list argument_list;

	int result = 0;

	if( qcow_test_real_vsnprintf == NULL )
	{
		qcow_test_real_vsnprintf = dlsym(
		                            RTLD_NEXT,
		                            "vsnprintf" );

		if( qcow_test_real_vsnprintf == NULL )
		{
			return( -1 );
		}
	}
	if( qcow_test_snprintf_attempts_before_fail == 0 )
	{
		qcow_test_snprintf_attempts_before_fail = -1;

		return( -1 );
	}
	else if( qcow_test_snprintf_attempts_before_fail > 0 )
	{
		qcow_test_snprintf_attempts_before_fail--;
	}
	va_start(
	 argument_list,
	 format );

	result = qcow_test_real_vsnprintf(
	          string,
	          size,
	          format,
	          argument_list );

	va_end(
	 argument_list );

	return( result );
}

#endif /* defined( HAVE_GNU_DL_DLSYM ) && defined( __GNUC__ ) */
#endif /* defined( QCOW_TEST_FUNCTION_HOOKS ) */
