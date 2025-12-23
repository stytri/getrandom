#include <stdio.h>
static void license(void) {
	puts("MIT License");
	puts("");
	puts("Copyright (c) 2025 Tristan Styles");
	puts("");
	puts("Permission is hereby granted, free of charge, to any person obtaining a copy");
	puts("of this software and associated documentation files (the \"Software\"), to deal");
	puts("in the Software without restriction, including without limitation the rights");
	puts("to use, copy, modify, merge, publish, distribute, sublicense, and/or sell");
	puts("copies of the Software, and to permit persons to whom the Software is");
	puts("furnished to do so, subject to the following conditions:");
	puts("");
	puts("The above copyright notice and this permission notice shall be included in all");
	puts("copies or substantial portions of the Software.");
	puts("");
	puts("THE SOFTWARE IS PROVIDED \"AS IS\", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR");
	puts("IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,");
	puts("FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE");
	puts("AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER");
	puts("LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,");
	puts("OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE");
	puts("SOFTWARE.");
}
#ifndef VERSION
#	define VERSION  "1.0.0"
#endif
static void usage(char *arg0, FILE *out);
static void readme(char *arg0) {
	printf("# %s\n", arg0);
	puts("");
	puts("## Version "VERSION);
	puts("");
	puts("## Description");
	puts("");
	puts("Generates random bytes, outputting them to _stdout_.");
	puts("");
	puts("## Command Line");
	puts("");
	puts("```");
	usage(arg0, stdout);
	puts("```");
	puts("");
	puts("## Building");
	puts("");
	puts("Uses:");
	puts("-	[optget](https://github.com/stytri/optget)");
	puts("");
	puts("Build with:");
	puts("-	[m](https://github.com/stytri/m)");
	puts("");
}
//
// ::compile
// :+  $CC $CFLAGS $XFLAGS $SMALL-BINARY
// :+      -o $+^ $"* $"!
// :+       $LIBRARY
//
// ::clean
// :+  $RM *.i *.s *.o $+^
//
// ::-
// :+  $CC $CFLAGS
// :+      -Og -g -o $^-$+: $"!
// :+       $LIBRARY
// :&  $DBG -tui --args $^-$+: $"*
// :&  $RM $^-$+:
//
// ::CFLAGS!CFLAGS
// :+      $CSTD $WINFLAGS $INCLUDE
//
// ::XFLAGS!XFLAGS
// :+      -DNDEBUG=1 -O3 -march=native
//
// ::SMALL-BINARY
// :+      -fmerge-all-constants -ffunction-sections -fdata-sections
// :+      -fno-unwind-tables -fno-asynchronous-unwind-tables
// :+      -Wl,--gc-sections -s
//
// ::CSTD!CSTD
// :+      -std=c23
//
// ::windir?WINFLAGS
// :+      -D__USE_MINGW_ANSI_STDIO=1
//
// ::INCLUDE!INCLUDE
// :+      -I ..\inc
//
// ::LIBRARY
// :+  -lbcrypt
//

//------------------------------------------------------------------------------

#include <stdlib.h>
#include <stdint.h>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif
#include <optget.h>

//------------------------------------------------------------------------------

#ifdef _WIN32
#include <winternl.h>
#include <bcrypt.h>
ssize_t getrandom(void *buf, size_t buflen, unsigned int flags) {
	(void)flags;
	ssize_t z = -1;
	NTSTATUS s = BCryptGenRandom(nullptr, buf, buflen, BCRYPT_USE_SYSTEM_PREFERRED_RNG);
	if(NT_SUCCESS(s)) {
		z = (ssize_t)buflen;
	} else {
		errno = EINVAL;
	}
	return z;
}
#else	// Linux &c
#include <sys/random.h>
#endif//def _WIN32

//------------------------------------------------------------------------------

static struct optget options[] = {
	{  0, "usage: %s [OPTION] [COUNT]",   NULL },
	{  0, "options:",                 NULL },
	{  1, "-h, --help",               "display this help and exit" },
	{  2, "    --version",            "display version and exit" },
	{  3, "    --license",            "display license and exit" },
	{  4, "    --readme",             "display readme and exit" },
};
static size_t const n_options = (sizeof(options) / sizeof(options[0]));

static void usage(char *arg0, FILE *out) {
	optuse(n_options, options, arg0, out);
}

//------------------------------------------------------------------------------

int main(int argc, char **argv) {
	uint64_t count = 0;

	char *args;
	int argi = 1;
	while((argi < argc) && (*argv[argi] == '-') && *(argv[argi] + 1)) {
		char const *argp = NULL;
		args = argv[argi++];
		do {
			int argn   = argc - argi;
			int params = 0;
			switch(optget(n_options - 2, options + 2, &argp, args, argn, &params)) {
			case 1:
				usage(argv[0], stdout);
				return 0;
			case 2:
				puts("Version "VERSION);
				return 0;
			case 3:
				license();
				return 0;
			case 4:
				readme(argv[0]);
				return 0;
			default:
				fprintf(stderr, "invalid option: %s\n", args);
				usage(argv[0], stderr);
				return EXIT_FAILURE;
			}
			argi += params;
		} while(argp)
			;
	}

	if(argi < argc) {
		char *suffix;
		count = strtoull(argv[argi], &suffix, 0);
		uint64_t scale = 1000;
		if(*suffix) {
			switch(*(suffix+1)) {
			case 'I': case 'i':
			case 'B': case 'b':
				 scale = 1024;
				 break;
			}
		}
		switch(*suffix) {
		case 'E': case 'e': count *= scale; [[fallthrough]];
		case 'P': case 'p': count *= scale; [[fallthrough]];
		case 'T': case 't': count *= scale; [[fallthrough]];
		case 'G': case 'g': count *= scale; [[fallthrough]];
		case 'M': case 'm': count *= scale; [[fallthrough]];
		case 'K': case 'k': count *= scale; [[fallthrough]];
		default : break;
		}
	}

	int r = EXIT_SUCCESS;
#ifdef _WIN32
	_setmode(_fileno(stdout), _O_BINARY);
#endif
	ssize_t n;
	do {
		uint8_t buffer[256];
		n = (!count || (count > sizeof(buffer))) ? sizeof(buffer) : count;
		n = getrandom(buffer, n, 0);
		if(n < 0) {
			perror("");
			r = EXIT_FAILURE;
			break;
		}
		if(fwrite(buffer, 1, n, stdout) != n) {
			break;
		}
	} while(!count || ((count -= n) != 0))
		;
	return r;
}
