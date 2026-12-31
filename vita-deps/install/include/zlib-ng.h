/*
 * zlib-ng.h compatibility shim for PS Vita.
 *
 * OpenStarbound's compression code uses the zlib-ng API (zng_* names).
 * The PS Vita SDK provides plain zlib (with gzip support), so we map the
 * zng_* names onto the standard zlib entry points.
 */
#pragma once

#include <zlib.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef z_stream zng_stream;

#define zng_deflateInit     deflateInit
#define zng_deflateInit2    deflateInit2
#define zng_deflate         deflate
#define zng_deflateEnd      deflateEnd

#define zng_inflateInit     inflateInit
#define zng_inflateInit2    inflateInit2
#define zng_inflate         inflate
#define zng_inflateEnd      inflateEnd

#define zng_gzopen          gzopen
#define zng_gzclose         gzclose
#define zng_gzdclose        gzclose
#define zng_gzdopen         gzdopen
#define zng_gzread          gzread
#define zng_gzwrite         gzwrite
#define zng_gzflush         gzflush
#define zng_gzeof           gzeof
#define zng_gzerror         gzerror
#define zng_gztell          gztell
#define zng_gzseek          gzseek
#define zng_gzrewind        gzrewind
#define zng_gzclearerr      gzclearerr
#define zng_gzgets          gzgets
#define zng_gzvprintf       gzvprintf
#define zng_gzprintf        gzprintf
#define zng_gzunget         gzunget
#define zng_gzputc          gzputc
#define zng_gzgetc          gzgetc
#define zng_compress        compress
#define zng_compressBound   compressBound
#define zng_uncompress      uncompress
#define zng_crc32           crc32
#define zng_adler32         adler32

#define ZNG_VERSION         ZLIB_VERSION
#define ZNG_VERNUM          ZLIB_VERNUM
#define ZNG_VERSION_STRING  ZLIB_VERSION_STRING

#ifdef __cplusplus
}
#endif
