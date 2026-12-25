/* =============================================================================
 * port_runtime.h  --  PC-port runtime service prototypes (TARGET_PC)
 * ========================================================================== */
#ifndef PORT_RUNTIME_H
#define PORT_RUNTIME_H

#ifdef __cplusplus
extern "C" {
#endif

/* When non-zero, port_stub() logs and returns instead of aborting. */
extern int g_port_stub_nonfatal;

void port_log(const char *fmt, ...);
void port_panic(const char *fmt, ...) __attribute__((noreturn));
void port_stub(const char *fn);

/* Game-boot entry: weak stub in port_runtime.c, strong override in Phase 2. */
int port_game_main(void);        /* 0, or 1 when there is no game */
extern const char *g_portNamedGame;     /* on the command line, or 0 */

/* Optional per-frame GameState dump for comparing the port against a PS1
 * reference trace (port/spec/port_trace.c). No-op unless PORT_TRACE_* is set. */
void port_trace_frame(void);

/* As many steps as there is time for, instead of 50 a second. */
extern int g_portHurry;
/* Asked for on the command line. The one who does it sets the result, which is the program's, and
 * then ends the program (port_pad_request_quit). */
enum { PORT_JOB_VERIFY = 1, PORT_JOB_CHECK };
extern int g_portJob, g_portJobResult;
extern const char *g_portJobFile;

#ifdef __cplusplus
}
#endif

#endif /* PORT_RUNTIME_H */
