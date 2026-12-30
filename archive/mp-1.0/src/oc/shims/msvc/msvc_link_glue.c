#ifdef _MSC_VER

__declspec(align(4096)) char __mh_execute_header[0x10000];

#include "msvc_alias_pragmas.h"

#include "msvc_seam_aliases.h"

COD2_ALT("__real_R_Error", "R_Error")

#include <stdlib.h>
#include <stdio.h>
#include <signal.h>
#include <crtdbg.h>
extern char __ImageBase;
unsigned short __stdcall RtlCaptureStackBackTrace(unsigned long, unsigned long, void **, unsigned long *);

static void cod2_diag_stack(const char *what)
{
    void *fr[28];
    unsigned short n = RtlCaptureStackBackTrace(0, 28, fr, 0), i;
    FILE *f = fopen("cod2_msvc_runtime.txt", "a");
    if (f) {
        fprintf(f, "=== %s ===\n", what);
        for (i = 0; i < n; i++)
            fprintf(f, "  exe+0x%X\n", (unsigned)((char *)fr[i] - (char *)&__ImageBase));
        fclose(f);
    }
}
static void cod2_purecall(void) { cod2_diag_stack("PURECALL (R6025)"); }
static void cod2_invparam(const wchar_t *e, const wchar_t *fn, const wchar_t *f,
                          unsigned line, uintptr_t r)
{ (void)e;(void)fn;(void)f;(void)line;(void)r; cod2_diag_stack("INVALID_PARAMETER"); }
static void cod2_sigabrt(int s) { (void)s; cod2_diag_stack("SIGABRT (abort/assert/terminate)"); _exit(3); }

static int cod2_report_hook(int type, char *msg, int *ret)
{
    FILE *f = fopen("cod2_msvc_runtime.txt", "a");
    if (f) { fprintf(f, "CRT_REPORT[%d]: %s\n", type, msg ? msg : "(null)"); fclose(f); }
    cod2_diag_stack("CRT_REPORT");
    if (ret) *ret = 0;
    return 1;
}

COD2_CONSTRUCTOR(cod2_install_diag)
{
    FILE *f = fopen("cod2_msvc_runtime.txt", "w");
    if (f) { fputs("diag installed\n", f); fclose(f); }
    _set_purecall_handler(cod2_purecall);
    _set_invalid_parameter_handler(cod2_invparam);
    signal(SIGABRT, cod2_sigabrt);
    _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
    _CrtSetReportHook(cod2_report_hook);
    _CrtSetReportMode(_CRT_WARN,   _CRTDBG_MODE_FILE);
    _CrtSetReportMode(_CRT_ERROR,  _CRTDBG_MODE_FILE);
    _CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
}

void *__cxa_allocate_exception(unsigned long thrown_size) { (void)thrown_size; return 0; }
void  __cxa_throw(void *thrown, void *type, void (*destructor)(void *))
{ (void)thrown; (void)type; (void)destructor; cod2_diag_stack("__cxa_throw (C++ exception)"); abort(); }

#endif
