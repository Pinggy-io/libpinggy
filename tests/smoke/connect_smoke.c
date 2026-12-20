/*
 * Copyright (C) 2026 PINGGY TECHNOLOGY PRIVATE LIMITED
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

/*
 * Connect smoke test for a built libpinggy.
 *
 * Opens 1 tunnel through the public C API, waits until it is established,
 * stops it and waits until it closes. runSmokeTest.sh and runSmokeTest.ps1
 * build it against a release archive on the machine that runs it, so it tests
 * the library the SDKs download. It uses only functions that exist since 0.3.0,
 * so it also runs against older releases.
 *
 * A watchdog thread enforces the time limits, because a call into
 * libpinggy can block for longer than the timeout it is given, or hang.
 *
 * On Windows the program starts Winsock itself: libpinggy expects the
 * application to do it, as Node.js and Python do before they load it.
 *
 * Usage: connect_smoke [-s server:port] [-t seconds] [-l log_file]
 *
 * Exit codes:
 *   0   the tunnel was established and stopped
 *   10  the tunnel failed or disconnected before it was established
 *   11  the tunnel was not established within the time limit
 *   12  the stop failed, or the tunnel did not close within STOP_LIMIT_SECONDS
 *   13  the watchdog thread or Winsock could not start
 *   64  bad arguments
 * They start at 10 so they differ from the codes of a crash: a signal, an
 * NTSTATUS code such as 0xC0000005, or 3 from abort() on Windows.
 */

#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif

#include <pinggy.h>

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <winsock2.h>
#include <windows.h>
#else
#include <pthread.h>
#endif

#define DEFAULT_SERVER          "a.pinggy.io:443"
#define DEFAULT_TIMEOUT_SECONDS 60
#define STOP_LIMIT_SECONDS      15
#define POLL_INTERVAL_MS        100
#define WATCHDOG_INTERVAL_MS    200
#define HOST_CAPACITY           256
#define FORWARD_TO              "localhost:4300"

#define EXIT_OK                 0
#define EXIT_FAILED             10
#define EXIT_TIMED_OUT          11
#define EXIT_STOP_FAILED        12
#define EXIT_SETUP_FAILED       13
#define EXIT_USAGE              64

#ifdef _WIN32
typedef volatile LONG           SharedLong;
#define LOAD_SHARED(p)          InterlockedCompareExchange((p), 0, 0)
#define STORE_SHARED(p, v)      InterlockedExchange((p), (v))
#define WATCHDOG_RESULT         DWORD WINAPI
#define WATCHDOG_DONE           0
#else
typedef long                    SharedLong;
#define LOAD_SHARED(p)          __atomic_load_n((p), __ATOMIC_SEQ_CST)
#define STORE_SHARED(p, v)      __atomic_store_n((p), (v), __ATOMIC_SEQ_CST)
#define WATCHDOG_RESULT         void *
#define WATCHDOG_DONE           NULL
#endif

typedef enum {
    SMOKE_WAITING,
    SMOKE_ESTABLISHED,
    SMOKE_FAILED
} SmokeState;

typedef enum {
    PHASE_CONNECTING,
    PHASE_STOPPING,
    PHASE_DONE
} SmokePhase;

typedef struct {
    const char         *server;
    int                 timeout_seconds;
    const char         *log_file;
} SmokeOptions;

static time_t           start_time;
static int              connect_limit_seconds = DEFAULT_TIMEOUT_SECONDS;
/* Holds a SmokePhase. The main thread writes it, the watchdog reads it. */
static SharedLong       current_phase = PHASE_CONNECTING;

static void
log_line(const char *fmt, ...)
{
    va_list args;

    printf("[+%.0fs] ", difftime(time(NULL), start_time));
    va_start(args, fmt);
    vprintf(fmt, args);
    va_end(args);
    putchar('\n');
}

static void
sleep_ms(int ms)
{
#ifdef _WIN32
    Sleep(ms);
#else
    struct timespec delay;

    delay.tv_sec = ms / 1000;
    delay.tv_nsec = (long)(ms % 1000) * 1000000L;
    nanosleep(&delay, NULL);
#endif
}

/* Ends the process when a phase runs past its limit. */
static WATCHDOG_RESULT
watchdog_main(void *arg)
{
    long phase = PHASE_CONNECTING;
    time_t phase_start = time(NULL);
    int limit;

    (void)arg;
    for (;;) {
        long now_phase = LOAD_SHARED(&current_phase);

        if (now_phase == PHASE_DONE) {
            return WATCHDOG_DONE;
        }
        if (now_phase != phase) {
            phase = now_phase;
            phase_start = time(NULL);
        }
        limit = phase == PHASE_CONNECTING ? connect_limit_seconds : STOP_LIMIT_SECONDS;
        if (difftime(time(NULL), phase_start) >= limit) {
            if (phase == PHASE_CONNECTING) {
                log_line("no tunnel after %d s", limit);
                log_line("exit code %d", EXIT_TIMED_OUT);
                _Exit(EXIT_TIMED_OUT);
            }
            log_line("the tunnel did not close within %d s of the stop", limit);
            log_line("exit code %d", EXIT_STOP_FAILED);
            _Exit(EXIT_STOP_FAILED);
        }
        sleep_ms(WATCHDOG_INTERVAL_MS);
    }
}

static int
start_watchdog(void)
{
#ifdef _WIN32
    HANDLE thread = CreateThread(NULL, 0, watchdog_main, NULL, 0, NULL);

    if (thread == NULL) {
        return 0;
    }
    CloseHandle(thread);
    return 1;
#else
    pthread_t thread;

    if (pthread_create(&thread, NULL, watchdog_main, NULL) != 0) {
        return 0;
    }
    pthread_detach(thread);
    return 1;
#endif
}

static int
start_winsock(void)
{
#ifdef _WIN32
    WSADATA wsa_data;

    return WSAStartup(MAKEWORD(2, 2), &wsa_data) == 0;
#else
    return 1;
#endif
}

static pinggy_void_t
on_established(pinggy_void_p_t user_data, pinggy_ref_t tunnel_ref, pinggy_len_t num_urls,
               pinggy_char_p_p_t urls)
{
    SmokeState *state = (SmokeState *)user_data;
    pinggy_len_t i;

    (void)tunnel_ref;
    log_line("tunnel established");
    for (i = 0; i < num_urls; i++) {
        log_line("  %s", urls[i]);
    }
    *state = SMOKE_ESTABLISHED;
}

static pinggy_void_t
on_failed(pinggy_void_p_t user_data, pinggy_ref_t tunnel_ref, pinggy_const_char_p_t msg)
{
    SmokeState *state = (SmokeState *)user_data;

    (void)tunnel_ref;
    log_line("tunnel failed: %s", msg);
    *state = SMOKE_FAILED;
}

static pinggy_void_t
on_disconnected(pinggy_void_p_t user_data, pinggy_ref_t tunnel_ref, pinggy_const_char_p_t error,
                pinggy_len_t num_msgs, pinggy_char_p_p_t msgs)
{
    SmokeState *state = (SmokeState *)user_data;
    pinggy_len_t i;

    (void)tunnel_ref;
    log_line("tunnel disconnected: %s", error);
    for (i = 0; i < num_msgs; i++) {
        log_line("  %s", msgs[i]);
    }
    if (*state == SMOKE_WAITING) {
        *state = SMOKE_FAILED;
    }
}

static pinggy_void_t
on_exception(pinggy_const_char_p_t what, pinggy_const_char_p_t where)
{
    log_line("exception in libpinggy: %s at %s", what, where);
}

static void
print_usage(const char *program)
{
    printf("Usage: %s [-s server:port] [-t seconds] [-l log_file]\n", program);
    printf("  -s  server to connect to (default %s)\n", DEFAULT_SERVER);
    printf("  -t  seconds to wait for the tunnel (default %d)\n", DEFAULT_TIMEOUT_SECONDS);
    printf("  -l  write the libpinggy log to this file\n");
}

static int
parse_options(int argc, char *argv[], SmokeOptions *options)
{
    int i;

    for (i = 1; i < argc; i++) {
        if (i + 1 >= argc) {
            return 0;
        }
        if (strcmp(argv[i], "-s") == 0) {
            options->server = argv[++i];
        } else if (strcmp(argv[i], "-t") == 0) {
            options->timeout_seconds = atoi(argv[++i]);
            if (options->timeout_seconds <= 0) {
                return 0;
            }
        } else if (strcmp(argv[i], "-l") == 0) {
            options->log_file = argv[++i];
        } else {
            return 0;
        }
    }
    return 1;
}

/* The SNI name is the server address without its port. */
static void
host_of(const char *server, char *host, size_t capacity)
{
    size_t len = strcspn(server, ":");

    if (len >= capacity) {
        len = capacity - 1;
    }
    memcpy(host, server, len);
    host[len] = '\0';
}

static pinggy_ref_t
create_tunnel(const SmokeOptions *options, SmokeState *state)
{
    char host[HOST_CAPACITY];
    pinggy_ref_t config = pinggy_create_config();
    pinggy_ref_t tunnel;

    host_of(options->server, host, sizeof(host));
    pinggy_config_set_server_address(config, (pinggy_char_p_t)options->server);
    pinggy_config_set_sni_server_name(config, host);
    pinggy_config_add_forwarding_simple(config, (pinggy_char_p_t)FORWARD_TO);

    tunnel = pinggy_tunnel_initiate(config);
    if (tunnel == INVALID_PINGGY_REF) {
        return INVALID_PINGGY_REF;
    }
    pinggy_tunnel_set_on_tunnel_established_callback(tunnel, on_established, state);
    pinggy_tunnel_set_on_tunnel_failed_callback(tunnel, on_failed, state);
    pinggy_tunnel_set_on_disconnected_callback(tunnel, on_disconnected, state);
    return tunnel;
}

static int
wait_until_established(pinggy_ref_t tunnel, const SmokeState *state)
{
    log_line("connecting");
    if (!pinggy_tunnel_start_non_blocking(tunnel)) {
        log_line("pinggy_tunnel_start_non_blocking returned false");
        return EXIT_FAILED;
    }
    while (*state == SMOKE_WAITING) {
        if (!pinggy_tunnel_resume_timeout(tunnel, POLL_INTERVAL_MS) && *state == SMOKE_WAITING) {
            log_line("the tunnel closed before it was established");
            return EXIT_FAILED;
        }
    }
    return *state == SMOKE_ESTABLISHED ? EXIT_OK : EXIT_FAILED;
}

static int
stop_and_wait(pinggy_ref_t tunnel)
{
    log_line("stopping");
    STORE_SHARED(&current_phase, PHASE_STOPPING);
    if (!pinggy_tunnel_stop(tunnel)) {
        log_line("pinggy_tunnel_stop returned false");
        return EXIT_STOP_FAILED;
    }
    while (pinggy_tunnel_resume_timeout(tunnel, POLL_INTERVAL_MS)) {
    }
    log_line("stopped");
    return EXIT_OK;
}

int
main(int argc, char *argv[])
{
    SmokeOptions options = {DEFAULT_SERVER, DEFAULT_TIMEOUT_SECONDS, NULL};
    SmokeState state = SMOKE_WAITING;
    char version[64];
    pinggy_ref_t tunnel;
    int result;

    /* Unbuffered, so the last line before a crash is not lost. */
    setvbuf(stdout, NULL, _IONBF, 0);
    start_time = time(NULL);

    if (!parse_options(argc, argv, &options)) {
        print_usage(argv[0]);
        return EXIT_USAGE;
    }
    connect_limit_seconds = options.timeout_seconds;
    if (!start_watchdog()) {
        log_line("the watchdog thread could not start");
        return EXIT_SETUP_FAILED;
    }
    if (!start_winsock()) {
        log_line("WSAStartup failed");
        return EXIT_SETUP_FAILED;
    }

    pinggy_version(sizeof(version), version);
    log_line("libpinggy %s, server %s", version, options.server);
    if (options.log_file) {
        pinggy_set_log_path((pinggy_char_p_t)options.log_file);
        pinggy_set_log_enable(pinggy_true);
    }
    pinggy_set_on_exception_callback(on_exception);

    tunnel = create_tunnel(&options, &state);
    if (tunnel == INVALID_PINGGY_REF) {
        log_line("pinggy_tunnel_initiate failed");
        return EXIT_FAILED;
    }

    result = wait_until_established(tunnel, &state);
    if (result == EXIT_OK) {
        result = stop_and_wait(tunnel);
    }
    STORE_SHARED(&current_phase, PHASE_DONE);
    log_line("exit code %d", result);
    return result;
}
