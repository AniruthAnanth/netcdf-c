/*********************************************************************
 *   Copyright 2018, UCAR/Unidata
 *   See netcdf/COPYRIGHT file for copying and redistribution conditions.
 *********************************************************************/

/**
Test how blanks are handled when .rc entries are loaded from a file
or set with nc_rc_set().

Blanks around a key or a value must be removed, but blanks inside
a value must be kept because the value may be, for example, a file path.
*/

#include "config.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "netcdf.h"
#include "ncrc.h"

#define RCFILE "tmp_rctrim.txt"

typedef struct Test {
    const char* key;
    const char* line;     /* as written to the .rc file */
    const char* expected; /* value for key after loading */
} Test;

static const Test TESTS[] = {
{"PLAIN",    "PLAIN=plain\n",                      "plain"},
{"INNER",    "INNER=/a/Application Support/b  c\n", "/a/Application Support/b  c"},
{"INNERTAB", "INNERTAB=a\tb\n",                    "a\tb"},
{"AROUND",   "AROUND = value\n",                   "value"},
{"LEADING",  " \tLEADING=value\n",                 "value"},
{"TRAILING", "TRAILING=value \t\n",                "value"},
{"CRLF",     "CRLF=a value\r\n",                   "a value"},
{"BLANK",    "BLANK= \t \n",                       ""},
/* A later entry overrides an earlier one, however the key is padded */
{"OVERRIDE", "OVERRIDE=old\nOVERRIDE = new\n",     "new"},
{NULL, NULL, NULL}
};

static int failures = 0;

static void
check(const char* key, const char* expected)
{
    char* value = nc_rc_get(key);
    if(value == NULL || strcmp(value,expected) != 0) {
        fprintf(stderr,"***FAIL: %s: expected |%s| got |%s|\n",
                key,expected,(value == NULL ? "<null>" : value));
        failures++;
    }
    free(value);
}

static int
writercfile(void)
{
    const Test* test;
    FILE* f = fopen(RCFILE,"wb");
    if(f == NULL) {perror("fopen"); return 0;}
    for(test=TESTS;test->key;test++) fputs(test->line,f);
    fclose(f);
    return 1;
}

int
main(void)
{
    const Test* test;

    if(!writercfile()) return 1;
    /* Read only our file; must be set before the library is initialized */
#ifdef _WIN32
    _putenv_s(NCRCENVRC,RCFILE);
#else
    setenv(NCRCENVRC,RCFILE,1);
#endif

    for(test=TESTS;test->key;test++) check(test->key,test->expected);

    if(nc_rc_set("SET"," /a/Application Support/b ")) {
        fprintf(stderr,"***FAIL: nc_rc_set\n");
        failures++;
    }
    check("SET","/a/Application Support/b");

    nc_finalize();
    remove(RCFILE);
    fprintf(stderr,"%s test_rctrim\n",failures > 0 ? "***FAIL" : "***PASS");
    return (failures > 0 ? 1 : 0);
}
