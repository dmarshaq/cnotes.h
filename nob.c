#include "cnotes.h"
#define nob_cc_flags(cmd) nob_cmd_append(cmd, "-g", "-Wno-override-init", "-Wall", "-Wextra", "-std=c99")

#define NOB_IMPLEMENTATION
#include "nob.h"

#include <string.h>
#include <stdint.h>
#include <inttypes.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>

// Drop in arena implementation.
typedef struct arena {
    uint64_t capacity;
    void *allocation;
    void *ptr;
} Arena;

Arena arena_make(uint64_t capacity) {
    void *mem = malloc(capacity);

    if (mem == NULL) {
        fprintf(stderr, "Couldn't malloc %"PRIu64" bytes of memory for the arena.", capacity);
        return (Arena) {0};
    }

    return (Arena) {
        .capacity = capacity,
        .allocation = mem,
        .ptr = mem,
    };
}

void *arena_alloc(Arena *arena, uint64_t size) {
    arena->ptr += size;

    if (arena->ptr > arena->allocation + arena->capacity) {
        fprintf(stderr, "Couldn't allocate %"PRIu64" bytes of memory from the arena, this allocation exceeded arena's capacity.", size);
        return NULL;
    }

    return arena->ptr - size;
}

/**
 * Copies sv into arena, so it outlives the buffer it points to. Empty view if arena is out of memory.
 */
Nob_String_View arena_sv_dup(Arena *arena, Nob_String_View sv) {
    if (sv.count == 0) return (Nob_String_View) {0};

    char *data = arena_alloc(arena, sv.count);
    if (data == NULL) return (Nob_String_View) {0};

    memcpy(data, sv.data, sv.count);
    return nob_sv_from_parts(data, sv.count);
}

uint64_t arena_size(Arena *arena) {
    return arena->ptr - arena->allocation;
}

void arena_clear(Arena *arena) {
    arena->ptr = arena->allocation;
}

void arena_free(Arena *arena) {
    free(arena->allocation);

    *arena = (Arena) {0};
}

//
// Async proc test setup to detect timeout and report.
//
#ifdef _WIN32
#  define WIN32_LEAN_AND_MEAN
#  include <windows.h>
#else
#  include <errno.h>
#  include <signal.h>
#  include <string.h>
#  include <sys/wait.h>
#  include <time.h>
#  include <unistd.h>
#  include <signal.h>
#endif // _WIN32

#define TEST_TIMEOUT_MS 10000

typedef struct {
#ifdef _WIN32
    HANDLE proc;
    HANDLE job;
#else
    pid_t pid;   // doubles as the process group id
#endif // _WIN32
} Build_Proc;

typedef enum { 
    PROC_OK, 
    PROC_FAIL, 
    PROC_TIMEOUT 
} Proc_Result;

bool        build_proc_spawn(Build_Proc *p, Nob_Cmd *cmd, const char *stdout_path);
Proc_Result build_proc_wait(Build_Proc *p, unsigned timeout_ms);

#ifdef _WIN32
bool build_proc_spawn(Build_Proc *p, Nob_Cmd *cmd, const char *stdout_path) {
    if (cmd->count < 1) {
        nob_log(NOB_ERROR, "build proc: could not run empty command");
        return false;
    }

    Nob_Fd fdout = NOB_INVALID_FD;
    if (stdout_path != NULL) {
        fdout = nob_fd_open_for_write(stdout_path);
        if (fdout == NOB_INVALID_FD) return false;
    }

    HANDLE job = CreateJobObjectA(NULL, NULL);
    if (job == NULL) {
        nob_log(NOB_ERROR, "build proc: could not create job object: %lu", GetLastError());
        if (fdout != NOB_INVALID_FD) nob_fd_close(fdout);
        return false;
    }

    JOBOBJECT_EXTENDED_LIMIT_INFORMATION jeli = {0};
    jeli.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    if (!SetInformationJobObject(job, JobObjectExtendedLimitInformation, &jeli, sizeof(jeli))) {
        nob_log(NOB_ERROR, "build proc: could not configure job object: %lu", GetLastError());
        CloseHandle(job);
        if (fdout != NOB_INVALID_FD) nob_fd_close(fdout);
        return false;
    }

    STARTUPINFOA si = {0};
    si.cb = sizeof(si);
    si.dwFlags |= STARTF_USESTDHANDLES;
    si.hStdInput  = GetStdHandle(STD_INPUT_HANDLE);
    si.hStdOutput = (fdout != NOB_INVALID_FD) ? fdout : GetStdHandle(STD_OUTPUT_HANDLE);
    si.hStdError  = GetStdHandle(STD_ERROR_HANDLE);

    Nob_String_Builder sb = {0};
    nob_cmd_render(*cmd, &sb);
    nob_sb_append_null(&sb);
    nob_log(NOB_INFO, "CMD: %s", sb.items);

    PROCESS_INFORMATION pi = {0};
    BOOL ok = CreateProcessA(NULL, sb.items, NULL, NULL, TRUE, CREATE_SUSPENDED, NULL, NULL, &si, &pi);
    nob_sb_free(sb);
    if (fdout != NOB_INVALID_FD) nob_fd_close(fdout);
    cmd->count = 0;

    if (!ok) {
        nob_log(NOB_ERROR, "build proc: could not create child process: %lu", GetLastError());
        CloseHandle(job);
        return false;
    }

    if (!AssignProcessToJobObject(job, pi.hProcess)) {
        nob_log(NOB_ERROR, "build proc: could not assign process to job: %lu", GetLastError());
        TerminateProcess(pi.hProcess, 1);
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        CloseHandle(job);
        return false;
    }

    ResumeThread(pi.hThread);
    CloseHandle(pi.hThread);

    p->proc = pi.hProcess;
    p->job  = job;
    return true;
}

Proc_Result build_proc_wait(Build_Proc *p, unsigned timeout_ms) {
    Proc_Result result;

    DWORD w = WaitForSingleObject(p->proc, (DWORD)timeout_ms);
    if (w == WAIT_TIMEOUT) {
        TerminateJobObject(p->job, 1);
        WaitForSingleObject(p->proc, INFINITE);
        result = PROC_TIMEOUT;
    } else if (w == WAIT_OBJECT_0) {
        DWORD code = 0;
        if (!GetExitCodeProcess(p->proc, &code)) {
            nob_log(NOB_ERROR, "build proc: could not get process exit code: %lu", GetLastError());
            result = PROC_FAIL;
        } else if (code != 0) {
            nob_log(NOB_ERROR, "build proc: exited with code %lu", code);
            result = PROC_FAIL;
        } else {
            result = PROC_OK;
        }
    } else {
        nob_log(NOB_ERROR, "build proc: could not wait on child process: %lu", GetLastError());
        result = PROC_FAIL;
    }

    CloseHandle(p->proc);
    CloseHandle(p->job);   // KILL_ON_JOB_CLOSE reaps any stragglers
    return result;
}
#else
bool build_proc_spawn(Build_Proc *p, Nob_Cmd *cmd, const char *stdout_path) {
    if (cmd->count < 1) {
        nob_log(NOB_ERROR, "build proc: could not run empty command");
        return false;
    }

    Nob_String_Builder sb = {0};
    nob_cmd_render(*cmd, &sb);
    nob_sb_append_null(&sb);
    nob_log(NOB_INFO, "CMD: %s", sb.items);
    nob_sb_free(sb);

    Nob_Fd fdout = NOB_INVALID_FD;
    if (stdout_path != NULL) {
        fdout = nob_fd_open_for_write(stdout_path);
        if (fdout == NOB_INVALID_FD) return false;
    }

    nob_da_append(cmd, NULL);

    pid_t pid = fork();
    if (pid < 0) {
        nob_log(NOB_ERROR, "build proc: could not fork: %s", strerror(errno));
        if (fdout != NOB_INVALID_FD) nob_fd_close(fdout);
        cmd->count = 0;
        return false;
    }

    if (pid == 0) {
        setpgid(0, 0);
        if (fdout != NOB_INVALID_FD) {
            if (dup2(fdout, STDOUT_FILENO) < 0) _exit(127);
            close(fdout);
        }
        execvp(cmd->items[0], (char * const *) cmd->items);
        _exit(127);
    }

    setpgid(pid, pid);
    if (fdout != NOB_INVALID_FD) nob_fd_close(fdout);
    cmd->count = 0;
    p->pid = pid;
    return true;
}

Proc_Result build_proc_wait(Build_Proc *p, unsigned timeout_ms) {
    struct timespec start;
    clock_gettime(CLOCK_MONOTONIC, &start);

    for (;;) {
        int wstatus = 0;
        pid_t w = waitpid(p->pid, &wstatus, WNOHANG);
        if (w < 0) {
            nob_log(NOB_ERROR, "build proc: could not wait on pid %d: %s", p->pid, strerror(errno));
            return PROC_FAIL;
        }
        if (w > 0) {
            kill(-p->pid, SIGKILL);   // sweep up grandchildren the test left running
            if (WIFEXITED(wstatus)) {
                int code = WEXITSTATUS(wstatus);
                if (code != 0) {
                    nob_log(NOB_ERROR, "build proc: exited with code %d", code);
                    return PROC_FAIL;
                }
                return PROC_OK;
            }
            nob_log(NOB_ERROR, "build proc: killed by signal %d", WTERMSIG(wstatus));
            return PROC_FAIL;
        }

        struct timespec now;
        clock_gettime(CLOCK_MONOTONIC, &now);
        double elapsed = (now.tv_sec - start.tv_sec)*1000.0
                       + (now.tv_nsec - start.tv_nsec)/1e6;
        if (elapsed >= (double)timeout_ms) break;

        nanosleep(&(struct timespec){ .tv_nsec = 5*1000*1000 }, NULL);
    }

    kill(-p->pid, SIGKILL);
    waitpid(p->pid, NULL, 0);
    return PROC_TIMEOUT;
}
#endif // _WIN32

//
// Testing tools.
//

#ifdef _WIN32
#   define PATH_SLASH "\\"
#else
#   define PATH_SLASH "/"
#endif // _WIN32

bool        is_c_file(const char *path);
const char *get_file_name(const char *path);
const char *cut_file_extension(const char *path);
bool        compare_files(const char *expected, const char *actual);

#define CSTR_BUFFER(name, len)          char name[len + 1] = {0}
#define CSTR_BUFFER_APPEND(buf, str)    NOB_ASSERT((sizeof(buf) - 1 - strlen(buf)) >= strlen(str)); strcat((buf), (str))


bool is_c_file(const char *path) {
    return strcmp(path + strlen(path) - 2, ".c") == 0;
}

const char *get_file_name(const char *path) {
    const char *name = strrchr(path, PATH_SLASH[0]);
    if (name == NULL) name = path;
    else name++;
    return name;
}

const char *cut_file_extension(const char *path) {
    char *dot = strrchr(path, '.');
    if (dot == NULL) return path;

    *dot = '\0';
    return path;
}

// Prints differences between expected and actual files to stderr.
// Uses `diff` where available, falls back to dumping both contents on Windows.
static void print_diff(const char *expected, const char *actual, Nob_String_View expected_sv, Nob_String_View actual_sv) {
#ifndef _WIN32
    (void)expected_sv; (void)actual_sv;

    Nob_Cmd cmd = {0};
    // -N treats a missing expected file as empty.
    nob_cmd_append(&cmd, "diff", "-u", "-N", "--color=auto", expected, actual);
    // diff exits with 1 when files differ, so result is ignored; pass/fail is decided by the caller.
    nob_cmd_run(&cmd);
    nob_cmd_free(cmd);
#else
    (void)expected; (void)actual;

    nob_log(NOB_ERROR, "compare: expected:");
    fprintf(stderr, SV_Fmt, SV_Arg(expected_sv));
    nob_log(NOB_ERROR, "compare: actual:");
    fprintf(stderr, SV_Fmt, SV_Arg(actual_sv));
#endif
}

bool compare_files(const char *expected, const char *actual) {
    Nob_String_Builder src = {0}, dst = {0};

    if (!read_entire_file(actual, &src)) {
        nob_log(NOB_ERROR, "compare: actual file not found.");
        return false;
    }

    if (nob_file_exists(expected) == 0) {
        nob_log(NOB_INFO, "compare: expected file doesn't exist, assuming empty file.");

        // Checking if source is empty.
        Nob_String_View src_sv = sb_to_sv(src);
        
        if (src_sv.count > 0) {
            nob_log(NOB_ERROR, "compare: expected empty file, but got:");
            print_diff(expected, actual, sv_from_cstr(""), src_sv);

            NOB_FREE(src.items);
            return false;
        }

        NOB_FREE(src.items);
        return true;
    }

    if (!read_entire_file(expected, &dst)) {
        nob_log(NOB_ERROR, "compare: expected file not found.");
        NOB_FREE(src.items);
        return false;
    }


    // Comparing contents.
    Nob_String_View src_sv = sb_to_sv(src);
    Nob_String_View dst_sv = sb_to_sv(dst);

    if (!sv_eq(src_sv, dst_sv)) {
        nob_log(NOB_ERROR, "compare: mismatch between %s and %s:", expected, actual);
        print_diff(expected, actual, dst_sv, src_sv);

        NOB_FREE(dst.items);
        NOB_FREE(src.items);
        return false;
    }

    NOB_FREE(dst.items);
    NOB_FREE(src.items);
    return true;
}


bool confirm(const char *prompt) {
    char input[10];

    while (true) {
        fprintf(stderr, "%s (y/n): ", prompt);

        if (fgets(input, sizeof(input), stdin) == NULL) {
            return false; // Treat input failure as "no".
        }

        char c = (char)tolower(input[0]);

        if (c == 'y')
            return true;
        if (c == 'n')
            return false;

        fprintf(stderr, "Please enter 'y' or 'n'.\n");
    }
}



#define STDOUT_TXT_FILE_EXTENSION   ".stdout.txt"
#define EMIT_TXT_FILE_EXTENSION     ".emit.txt"
#define GNU_FILE_EXTENSION          ".gnu"   // Added before output extension of a test run by gnu runner.

#define BUILD_DIR       "build"
#define OBJ_DIR         "obj"
#define BIN_DIR         "bin"
#define SRC_DIR         "src"
#define DOC_DIR         "doc"
#define TESTS_DIR       "tests"
#define INTEGRATION_DIR "integration"
#define EXEC_DIR        "exec"
#define META_DIR        "meta"
#define HOW_TO_DIR      "how_to"

/**
 * Executes compiler commands to produce .a file.
 * Assumes needed directories exist.
 */
void compile_static_lib(Nob_Cmd *cmd) {
#if defined(__GNUC__) || defined(__clang__)
    // GCC, Clang

    nob_write_entire_file(BUILD_DIR PATH_SLASH"temp.c", "", 0);

    nob_cc(cmd);
    nob_cc_flags(cmd);
    // Flags to tell to compile only, define CN_IMPLEMENTATION, and include cnotes.h.
    nob_cmd_append(cmd, "-c", "-DCN_IMPLEMENTATION", "-include", "cnotes.h");
    nob_cc_inputs(cmd, BUILD_DIR PATH_SLASH"temp.c");
    nob_cc_output(cmd, BUILD_DIR PATH_SLASH OBJ_DIR PATH_SLASH"cnotes.o");

    if (!nob_cmd_run(cmd)) {
        nob_log(NOB_ERROR, "couldn't compile cnotes object file.");
    }

    nob_cmd_append(cmd, "ar", "rcs", BIN_DIR PATH_SLASH"libcnotes.a", BUILD_DIR PATH_SLASH OBJ_DIR PATH_SLASH"cnotes.o");
    
    if (!nob_cmd_run(cmd)) {
        nob_log(NOB_ERROR, "couldn't produce static lib.");
    }

#else
    // MSVC
    NOB_TODO("Write implementation of static library compilation for MSVC.");
#endif
}

void clean(Nob_Cmd *cmd) {
    nob_cmd_append(cmd, "rm", "-r", BUILD_DIR, BIN_DIR);
    if (!nob_cmd_run(cmd)) {
        nob_log(NOB_ERROR, "couldn't clean build dir.");
    }
}


static Arena arena_strings;





//
// Doc interface.
//

#define DOC_TAG_GEN_LIST(X)                 \
    X(RETURNS,      Returns,    returns)    \
    X(PARAM,        Param,      param)      \
    X(MEMBER,       Member,     member)     \
    X(SINCE,        Since,      since)      \
    X(NOTE,         Note,       note)       \
    X(IMPORTANT,    Important,  important)  \
    X(AI,           AI,         ai)         \
    X(TODO,         Todo,       todo)       \
    X(LEAK,         Leak,       leak)       \
    X(TEMPORARY,    Temporary,  temporary)  \
    X(FIXME,        Fixme,      fixme)      \
    X(TEST,         Test,       test)       \

typedef enum {
#define X(K, T, m) K,
    DOC_TAG_GEN_LIST(X)
#undef X
    UNKNOWN,
} Doc_Tag_Kind;

/**
 * Modifiers of "PARAM name [...]:" and "MEMBER name [...]:" tags, written between brackets in any order.
 * PARAM without "in" or "out" is "in" by default, MEMBER only takes "optional".
 */
#define DOC_MODIFIER_GEN_LIST(X)            \
    X(IN,           0x1,        "in")       \
    X(OUT,          0x2,        "out")      \
    X(OPTIONAL,     0x4,        "optional") \

typedef enum {
    DOC_NO_MODIFIERS = 0,
#define X(K, v, lit) DOC_MODIFIER_##K = v,
    DOC_MODIFIER_GEN_LIST(X)
#undef X
} Doc_Modifiers;

#define DOC_MODIFIER_DIRECTION (DOC_MODIFIER_IN | DOC_MODIFIER_OUT)

typedef struct {
    Doc_Tag_Kind    kind;
    Nob_String_View name;       // Name of the "PARAM name:" and "MEMBER name:" tags, empty otherwise.
    Doc_Modifiers   modifiers;
    Nob_String_View text;
} Doc_Tag;

typedef struct {
    Doc_Tag *items;
    size_t count;
    size_t capacity;
} Doc_Tags;

/**
 * Flags of doc comment, written on their own line as "--kind" or "--kind=value".
 */
#define DOC_FLAG_GEN_LIST(X)                \
    X(GNU,          "--gnu")                \
    X(EMIT,         "--emit")               \
    X(META,         "--meta")               \

typedef enum {
    DOC_FLAG_NONE = 0,
#define X(K, lit) DOC_FLAG_##K,
    DOC_FLAG_GEN_LIST(X)
#undef X
} Doc_Flag_Kind;

typedef struct {
    Doc_Flag_Kind   kind;
    Nob_String_View value;      // Text after '=' up to whitespace, empty if flag has no '='.
} Doc_Flag;

typedef struct {
    Doc_Flag *items;
    size_t count;
    size_t capacity;
} Doc_Flags;

/**
 * Kinds of declarations doc scanner recognizes, see `doc_classify_declaration`.
 */
#define DOC_KIND_GEN_LIST(X)                \
    X(FUNCTION,     "function")             \
    X(MACRO,        "macro")                \
    X(STRUCT,       "struct")               \
    X(UNION,        "union")                \
    X(ENUM,         "enum")                 \
    X(TYPEDEF,      "typedef")              \
    X(VARIABLE,     "variable")             \

typedef enum {
    DOC_KIND_NONE = 0,
#define X(K, lit) DOC_KIND_##K,
    DOC_KIND_GEN_LIST(X)
#undef X
} Doc_Kind;

typedef struct {
    Nob_String_View symbol;
    Doc_Kind        kind;
    Nob_String_View module;     // Name of the "SECTION:" the entry is declared in.
    Nob_String_View decl;
    Nob_String_View summary;
    Nob_String_View description;
    Doc_Tags        tags;
    Doc_Flags       flags;
} Doc_Entry;

typedef enum {
    DOC_TARGET_NONE,
    DOC_TARGET_SUMMARY,
    DOC_TARGET_TAG,
    DOC_TARGET_DESCRIPTION,
} Doc_Target;

#define DOC_SV_LIT(literal)             ((Nob_String_View) {sizeof(literal) - 1, .data = literal})
#define DOC_SV_UNPACK(str)              (int)((str).count), (str).data

Nob_String_View doc_trim_sv_till(Nob_String_View sv, Nob_String_View target);
Nob_String_View doc_get_sv_till(Nob_String_View sv, Nob_String_View target);
void            doc_print_json_string(FILE *f, Nob_String_View sv);
Doc_Tag_Kind    doc_sv_to_tag(Nob_String_View sv);
const char     *doc_tag_to_lit(Doc_Tag_Kind tag);
const char     *doc_kind_to_lit(Doc_Kind kind);
Doc_Flag_Kind   doc_sv_to_flag(Nob_String_View sv);
const char     *doc_flag_to_lit(Doc_Flag_Kind kind);
bool            doc_parse_flags(Nob_String_View symbol, Nob_String_View line, Doc_Flags *flags);
bool            doc_tag_is_named(Doc_Tag_Kind kind);
Doc_Modifiers   doc_sv_to_modifier(Nob_String_View sv);
bool            doc_parse_modifiers(Nob_String_View symbol, Nob_String_View modifiers, Doc_Tag *tag);
bool            doc_parse_tag_head(Nob_String_View symbol, Nob_String_View head, Doc_Tag *tag, bool *ok);
void            doc_print_json_modifiers(FILE *f, Doc_Modifiers modifiers);
Nob_String_View doc_chop_word(Nob_String_View *sv);
bool            doc_is_identifier_char(char c);
bool            doc_sv_is_identifier(Nob_String_View sv);
bool            doc_sv_starts_with_word(Nob_String_View sv, Nob_String_View word);
Nob_String_View doc_sv_first_identifier(Nob_String_View sv);
Nob_String_View doc_sv_last_identifier(Nob_String_View sv);
bool            doc_sv_has_library_prefix(Nob_String_View symbol);
void            doc_append_line(Nob_String_Builder *sb, size_t *count, Nob_String_View line, bool new_paragraph);
void            doc_append_to_target(Doc_Entry *entry, Nob_String_Builder *text_sb, Nob_String_Builder *description_sb, Doc_Target target, Nob_String_View line, bool new_paragraph);
void            doc_print_json_entry(FILE *f, Doc_Entry *entry);
Nob_String_View doc_get_next_comment(Nob_String_View *content);
Nob_String_View doc_get_section(Nob_String_View doc);
size_t          doc_skip_literal_or_comment(Nob_String_View sv, size_t i);
Nob_String_View doc_get_declaration(Nob_String_View *content);
bool            doc_classify_declaration(Nob_String_View decl, Doc_Kind *kind, Nob_String_View *symbol);
Nob_String_View doc_make_signature(Nob_String_View decl, Doc_Kind kind, Nob_String_Builder *sb);
Nob_String_View doc_get_block_comment(Nob_String_View *content);
bool            doc_write_library_json(Nob_String_View file, const char *path);
bool            doc_parse_entry(Nob_String_View symbol, Nob_String_View signature, Nob_String_View doc, Doc_Entry *entry);

Nob_String_View doc_trim_sv_till(Nob_String_View sv, Nob_String_View target) {
    while (sv.count >= target.count) {
        if (nob_sv_starts_with(sv, target)) return sv;

        sv.count--;
        sv.data++;
    }

    return (Nob_String_View){0, .data = NULL};
}

Nob_String_View doc_get_sv_till(Nob_String_View sv, Nob_String_View target) {
    return (Nob_String_View) { sv.count - doc_trim_sv_till(sv, target).count, .data = sv.data };
}

void doc_print_json_string(FILE *f, Nob_String_View sv) {
    fputc('"', f);
    for (size_t i = 0; i < sv.count; i++) {
        unsigned char c = (unsigned char)sv.data[i];
        switch (c) {
        case '"':  fputs("\\\"", f); break;
        case '\\': fputs("\\\\", f); break;
        case '\n': fputs("\\n",  f); break;
        case '\r': fputs("\\r",  f); break;
        case '\t': fputs("\\t",  f); break;
        default:
            if (c < 0x20) fprintf(f, "\\u%04x", c);
            else          fputc(c, f);
        }
    }
    fputc('"', f);
}

Doc_Tag_Kind doc_sv_to_tag(Nob_String_View sv) {
#define X(K, T, m) if (nob_sv_eq(sv, DOC_SV_LIT(#K))) return K;
    DOC_TAG_GEN_LIST(X)
#undef X
    return UNKNOWN;
}

const char *doc_tag_to_lit(Doc_Tag_Kind tag) {
    switch (tag) {
#define X(K, T, m) case K: return #K; break;
    DOC_TAG_GEN_LIST(X)
#undef X
        default:
            return "<UNKNOWN>";
    }
}

const char *doc_kind_to_lit(Doc_Kind kind) {
    switch (kind) {
#define X(K, lit) case DOC_KIND_##K: return lit;
    DOC_KIND_GEN_LIST(X)
#undef X
        default:
            return "<UNKNOWN>";
    }
}

/**
 * Maps flag literal without value, like "--gnu" or "--meta", to its flag kind,
 * DOC_FLAG_NONE if flag is unknown.
 */
Doc_Flag_Kind doc_sv_to_flag(Nob_String_View sv) {
#define X(K, lit) if (nob_sv_eq(sv, DOC_SV_LIT(lit))) return DOC_FLAG_##K;
    DOC_FLAG_GEN_LIST(X)
#undef X
    return DOC_FLAG_NONE;
}

const char *doc_flag_to_lit(Doc_Flag_Kind kind) {
    switch (kind) {
#define X(K, lit) case DOC_FLAG_##K: return lit;
    DOC_FLAG_GEN_LIST(X)
#undef X
    case DOC_FLAG_NONE: break;
    }
    return "<UNKNOWN>";
}

/**
 * Parses whitespace separated flags of a flags line, appending them to flags.
 * Flag is "--kind" or "--kind=value", value is everything after first '=' up to whitespace.
 * Every word on the line must be a flag of known kind, otherwise error is logged and false is returned.
 */
bool doc_parse_flags(Nob_String_View symbol, Nob_String_View line, Doc_Flags *flags) {
    bool ok = true;

    while (true) {
        Nob_String_View word = doc_chop_word(&line);
        if (word.count == 0) break;

        if (!nob_sv_starts_with(word, DOC_SV_LIT("--"))) {
            nob_log(NOB_ERROR, "Non flag text '%.*s' on flags line in documentation of '%.*s', flags must be on their own line.", DOC_SV_UNPACK(word), DOC_SV_UNPACK(symbol));
            ok = false;
            continue;
        }

        // Splitting "--kind=value", value stays empty if there is no '='.
        Doc_Flag        flag  = {0};
        Nob_String_View value = doc_trim_sv_till(word, DOC_SV_LIT("="));
        Nob_String_View head  = word;
        if (value.data != NULL) {
            head = nob_sv_from_parts(word.data, word.count - value.count);
            nob_sv_chop_left(&value, 1); // Removing '='.
            flag.value = value;
        }

        flag.kind = doc_sv_to_flag(head);
        if (flag.kind == DOC_FLAG_NONE) {
            nob_log(NOB_ERROR, "Unknown flag '%.*s' in documentation of '%.*s'.", DOC_SV_UNPACK(word), DOC_SV_UNPACK(symbol));
            ok = false;
            continue;
        }

        nob_da_append(flags, flag);
    }

    return ok;
}

/**
 * Checks whether tag of the kind is followed by a name, like "PARAM name:" or "MEMBER name:".
 */
bool doc_tag_is_named(Doc_Tag_Kind kind) {
    return kind == PARAM || kind == MEMBER;
}

/**
 * Maps modifier literal, like "out", to its modifier value, DOC_NO_MODIFIERS if modifier is unknown.
 */
Doc_Modifiers doc_sv_to_modifier(Nob_String_View sv) {
#define X(K, v, lit) if (nob_sv_eq(sv, DOC_SV_LIT(lit))) return DOC_MODIFIER_##K;
    DOC_MODIFIER_GEN_LIST(X)
#undef X
    return DOC_NO_MODIFIERS;
}

/**
 * Parses whitespace separated modifiers, the text between "[" and "]", into modifiers of the named tag.
 * Unknown modifiers and "in" or "out" on MEMBER are errors, empty and repeated modifiers are warnings.
 * Returns false if any errors were logged.
 */
bool doc_parse_modifiers(Nob_String_View symbol, Nob_String_View modifiers, Doc_Tag *tag) {
    bool ok = true;

    if (nob_sv_trim(modifiers).count == 0) {
        nob_log(NOB_WARNING, "Empty modifiers of '%.*s' in documentation of '%.*s'.", DOC_SV_UNPACK(tag->name), DOC_SV_UNPACK(symbol));
    }

    while (true) {
        Nob_String_View word = doc_chop_word(&modifiers);
        if (word.count == 0) break;

        Doc_Modifiers modifier = doc_sv_to_modifier(word);
        if (modifier == DOC_NO_MODIFIERS) {
            nob_log(NOB_ERROR, "Unknown modifier '%.*s' of '%.*s' in documentation of '%.*s'.", DOC_SV_UNPACK(word), DOC_SV_UNPACK(tag->name), DOC_SV_UNPACK(symbol));
            ok = false;
            continue;
        }

        if (tag->kind == MEMBER && (modifier & DOC_MODIFIER_DIRECTION)) {
            nob_log(NOB_ERROR, "Modifier '%.*s' of member '%.*s' in documentation of '%.*s', members only take 'optional'.", DOC_SV_UNPACK(word), DOC_SV_UNPACK(tag->name), DOC_SV_UNPACK(symbol));
            ok = false;
            continue;
        }

        if (tag->modifiers & modifier) {
            nob_log(NOB_WARNING, "Repeated modifier '%.*s' of '%.*s' in documentation of '%.*s'.", DOC_SV_UNPACK(word), DOC_SV_UNPACK(tag->name), DOC_SV_UNPACK(symbol));
        }

        tag->modifiers |= modifier;
    }

    return ok;
}

/**
 * Parses head of a tag line, the text before its ':', like "RETURNS", "PARAM name" or "PARAM name [out optional]".
 * Returns true if head is a tag, writing its kind, name and modifiers to tag.
 * Invalid modifiers are logged and false is written to ok, head is still a tag then, so its text is not lost.
 */
bool doc_parse_tag_head(Nob_String_View symbol, Nob_String_View head, Doc_Tag *tag, bool *ok) {
    Nob_String_View rest = head;
    Doc_Tag_Kind    kind = doc_sv_to_tag(doc_chop_word(&rest));
    if (kind == UNKNOWN) return false;

    rest = nob_sv_trim(rest);
    *tag = (Doc_Tag) { .kind = kind };

    if (!doc_tag_is_named(kind)) {
        if (nob_sv_starts_with(rest, DOC_SV_LIT("["))) {
            nob_log(NOB_WARNING, "Modifiers on '%s' tag in documentation of '%.*s', only PARAM and MEMBER take them, line is kept as text.", doc_tag_to_lit(kind), DOC_SV_UNPACK(symbol));
        }
        return rest.count == 0;
    }

    // Name is not required, "PARAM: text" is a tag without one.
    if (rest.count > 0) {
        size_t length = 0;
        while (length < rest.count && doc_is_identifier_char(rest.data[length])) length++;
        tag->name = nob_sv_from_parts(rest.data, length);
        if (!doc_sv_is_identifier(tag->name)) return false;

        nob_sv_chop_left(&rest, length);
        rest = nob_sv_trim_left(rest);

        // Anything else than modifiers after the name, like "PARAM some words:", is plain text.
        if (rest.count > 0) {
            if (!nob_sv_starts_with(rest, DOC_SV_LIT("["))) return false;

            if (!nob_sv_ends_with_cstr(rest, "]")) {
                nob_log(NOB_ERROR, "Malformed modifiers '%.*s' of '%.*s' in documentation of '%.*s', expected '[modifier ...]' right before ':'.", DOC_SV_UNPACK(rest), DOC_SV_UNPACK(tag->name), DOC_SV_UNPACK(symbol));
                *ok = false;
            } else if (!doc_parse_modifiers(symbol, nob_sv_from_parts(rest.data + 1, rest.count - 2), tag)) {
                *ok = false;
            }
        }
    }

    if (kind == PARAM && !(tag->modifiers & DOC_MODIFIER_DIRECTION)) tag->modifiers |= DOC_MODIFIER_IN;

    return true;
}

/**
 * Prints modifiers as JSON array of their literals, like ["in", "out"].
 */
void doc_print_json_modifiers(FILE *f, Doc_Modifiers modifiers) {
    fputc('[', f);
    bool first = true;
#define X(K, v, lit)                                    \
    if (modifiers & DOC_MODIFIER_##K) {                 \
        fputs(first ? "\"" lit "\"" : ", \"" lit "\"", f); \
        first = false;                                  \
    }
    DOC_MODIFIER_GEN_LIST(X)
#undef X
    fputc(']', f);
}

/**
 * Chops the next word off sv, words are separated by any whitespace. Returns empty view if there are no words left.
 */
Nob_String_View doc_chop_word(Nob_String_View *sv) {
    *sv = nob_sv_trim_left(*sv);

    size_t length = 0;
    while (length < sv->count && !isspace((unsigned char)sv->data[length])) length++;

    Nob_String_View word = nob_sv_from_parts(sv->data, length);
    nob_sv_chop_left(sv, length);
    return word;
}

bool doc_is_identifier_char(char c) {
    return isalnum((unsigned char)c) || c == '_';
}

/**
 * Checks whether sv is a C identifier: letter or '_', followed by letters, digits or '_'.
 */
bool doc_sv_is_identifier(Nob_String_View sv) {
    if (sv.count == 0 || isdigit((unsigned char)sv.data[0])) return false;
    for (size_t i = 0; i < sv.count; i++) {
        if (!doc_is_identifier_char(sv.data[i])) return false;
    }
    return true;
}

/**
 * Checks whether sv starts with the whole word, so "struct" matches "struct {" but not "struct_x".
 */
bool doc_sv_starts_with_word(Nob_String_View sv, Nob_String_View word) {
    return nob_sv_starts_with(sv, word) && (sv.count == word.count || !doc_is_identifier_char(sv.data[word.count]));
}

/**
 * Identifier sv starts with, empty if it doesn't start with one.
 */
Nob_String_View doc_sv_first_identifier(Nob_String_View sv) {
    size_t length = 0;
    while (length < sv.count && doc_is_identifier_char(sv.data[length])) length++;

    Nob_String_View identifier = nob_sv_from_parts(sv.data, length);
    return doc_sv_is_identifier(identifier) ? identifier : (Nob_String_View) {0};
}

/**
 * Last identifier in sv, skipping any trailing `[...]` array sizes, so "int names[16];" gives "names".
 * Empty if there is none.
 */
Nob_String_View doc_sv_last_identifier(Nob_String_View sv) {
    size_t end = sv.count;
    int brackets = 0;
    while (end > 0) {
        char c = sv.data[end - 1];
        if      (c == ']') brackets++;
        else if (c == '[') brackets--;
        else if (brackets == 0 && doc_is_identifier_char(c)) break;
        end--;
    }

    size_t start = end;
    while (start > 0 && doc_is_identifier_char(sv.data[start - 1])) start--;

    Nob_String_View identifier = nob_sv_from_parts(sv.data + start, end - start);
    return doc_sv_is_identifier(identifier) ? identifier : (Nob_String_View) {0};
}

/**
 * Checks whether symbol has one of the library prefixes: `cn_`, `Cn_` or `CN_`.
 * Internal `cn__` symbols have it too, they are told apart by the 4th character being '_'.
 */
bool doc_sv_has_library_prefix(Nob_String_View symbol) {
    return nob_sv_starts_with(symbol, DOC_SV_LIT("cn_"))
        || nob_sv_starts_with(symbol, DOC_SV_LIT("Cn_"))
        || nob_sv_starts_with(symbol, DOC_SV_LIT("CN_"));
}

/**
 * Appends line to sb, separated by newline if text of the given count is not empty,
 * or by blank line if it starts a new paragraph. Count of the text the line belongs to is advanced accordingly.
 */
void doc_append_line(Nob_String_Builder *sb, size_t *count, Nob_String_View line, bool new_paragraph) {
    if (*count > 0) {
        size_t separators = new_paragraph ? 2 : 1;
        for (size_t i = 0; i < separators; i++) nob_da_append(sb, '\n');
        *count += separators;
    }
    nob_sb_append_buf(sb, line.data, line.count);
    *count += line.count;
}

/**
 * Appends line to whatever text target points to, target must be open.
 */
void doc_append_to_target(Doc_Entry *entry, Nob_String_Builder *text_sb, Nob_String_Builder *description_sb, Doc_Target target, Nob_String_View line, bool new_paragraph) {
    switch (target) {
    case DOC_TARGET_SUMMARY:
        doc_append_line(text_sb, &entry->summary.count, line, new_paragraph);
        break;

    case DOC_TARGET_TAG:
        doc_append_line(text_sb, &nob_da_last(&entry->tags).text.count, line, new_paragraph);
        break;

    case DOC_TARGET_DESCRIPTION:
        if (description_sb->count != 0) nob_da_append_many(description_sb, "\n\n", new_paragraph ? 2 : 1);
        nob_sb_append_buf(description_sb, line.data, line.count);
        break;

    case DOC_TARGET_NONE:
        NOB_UNREACHABLE("doc_append_to_target");
    }
}


void doc_print_json_entry(FILE *f, Doc_Entry *entry) {
    fputs("  {\n", f);

    fputs("    \"symbol\": ", f);
    doc_print_json_string(f, entry->symbol);
    fputs(",\n", f);

    fprintf(f, "    \"kind\": \"%s\",\n", doc_kind_to_lit(entry->kind));

    fputs("    \"module\": ", f);
    doc_print_json_string(f, entry->module);
    fputs(",\n", f);

    fputs("    \"decl\": ", f);
    doc_print_json_string(f, entry->decl);
    fputs(",\n", f);

    fputs("    \"summary\": ", f);
    doc_print_json_string(f, entry->summary);
    fputs(",\n", f);

    fputs("    \"description\": ", f);
    doc_print_json_string(f, entry->description);
    fputs(",\n", f);

    fputs("    \"tags\": [", f);
    for (size_t i = 0; i < entry->tags.count; i++) {
        Doc_Tag *tag = &entry->tags.items[i];
        fputs(i == 0 ? "\n" : ",\n", f);
        fprintf(f, "      { \"kind\": \"%s\", ", doc_tag_to_lit(tag->kind));
        if (doc_tag_is_named(tag->kind)) {
            fputs("\"name\": ", f);
            doc_print_json_string(f, tag->name);
            fputs(", \"modifiers\": ", f);
            doc_print_json_modifiers(f, tag->modifiers);
            fputs(", ", f);
        }
        fputs("\"text\": ", f);
        doc_print_json_string(f, tag->text);
        fputs(" }", f);
    }
    fputs(entry->tags.count > 0 ? "\n    ],\n" : "],\n", f);

    fputs("    \"flags\": [", f);
    // Flags are written as they are in the comment, "--kind" or "--kind=value".
    for (size_t i = 0; i < entry->flags.count; i++) {
        Doc_Flag *flag = &entry->flags.items[i];
        fprintf(f, i == 0 ? "\"%s" : ", \"%s", doc_flag_to_lit(flag->kind));
        if (flag->value.count > 0) {
            fputc('=', f);
            fprintf(f, "%.*s", DOC_SV_UNPACK(flag->value));
        }
        fputc('"', f);
    }
    fputs("]\n", f);

    fputs("  }", f);
}

Nob_String_View doc_get_next_comment(Nob_String_View *content) {
    // Getting doc comment.
    *content = doc_trim_sv_till(*content, DOC_SV_LIT("/**"));
    if (content->data == NULL) return (Nob_String_View) {0};

    // Chopping /** away.
    nob_sv_chop_left(content, 3);

    // Getting doc text.
    Nob_String_View doc = doc_get_sv_till(*content, DOC_SV_LIT("*/"));
    nob_sv_chop_left(content, doc.count + 2); // +2 for "*/".

    return doc;
}

/**
 * If doc is a section banner, returns the section name, otherwise returns empty view.
 * Banner is a doc comment that has a line starting with "SECTION:", like:
 * ```
 * ==========================
 * SECTION: String Builder
 * ==========================
 * ```
 */
Nob_String_View doc_get_section(Nob_String_View doc) {
    while (doc.count > 0) {
        Nob_String_View line = nob_sv_trim(nob_sv_chop_by_delim(&doc, '\n'));
        if (nob_sv_starts_with(line, DOC_SV_LIT("*"))) line = nob_sv_trim_left(nob_sv_from_parts(line.data + 1, line.count - 1));

        if (nob_sv_starts_with(line, DOC_SV_LIT("SECTION:"))) {
            return nob_sv_trim(nob_sv_from_parts(line.data + 8, line.count - 8));
        }
    }

    return (Nob_String_View) {0};
}

/**
 * If sv has string or char literal, or a comment, starting at index i, returns index right after it.
 * Otherwise returns i itself. Used so that braces, parens and ';' inside them are not counted.
 */
size_t doc_skip_literal_or_comment(Nob_String_View sv, size_t i) {
    char c    = sv.data[i];
    char next = i + 1 < sv.count ? sv.data[i + 1] : '\0';

    if (c == '"' || c == '\'') {
        for (i++; i < sv.count && sv.data[i] != c; i++) {
            if (sv.data[i] == '\\') i++; // Escaped character, like \" or \\.
        }
        return i < sv.count ? i + 1 : sv.count;
    }

    if (c == '/' && next == '*') {
        Nob_String_View end = doc_trim_sv_till(nob_sv_from_parts(sv.data + i + 2, sv.count - i - 2), DOC_SV_LIT("*/"));
        return end.data == NULL ? sv.count : (size_t)(end.data - sv.data) + 2;
    }

    if (c == '/' && next == '/') {
        while (i < sv.count && sv.data[i] != '\n') i++;
        return i;
    }

    return i;
}

/**
 * Gets full text of the declaration that content starts with, content is advanced past it.
 * That way doc comments nested in the declaration, like on struct members, are skipped too.
 *
 * Preprocessor line continues to the next line as long as it ends with '\', so multiline macros are complete.
 * Anything else ends with the first ';' outside of braces, parens and brackets, so whole struct bodies are included,
 * or right before the next doc comment outside of them, if there is no such ';'.
 *
 * RETURNS: Declaration including its ';', empty if content starts with another comment instead.
 */
Nob_String_View doc_get_declaration(Nob_String_View *content) {
    *content = nob_sv_trim_left(*content);
    Nob_String_View decl = nob_sv_from_parts(content->data, 0);

    // Doc comment that is not followed by declaration, next comment must stay for doc_get_next_comment.
    if (nob_sv_starts_with(*content, DOC_SV_LIT("/*")) || nob_sv_starts_with(*content, DOC_SV_LIT("//"))) {
        return decl;
    }

    if (nob_sv_starts_with(*content, DOC_SV_LIT("#"))) {
        while (content->count > 0) {
            Nob_String_View line = nob_sv_chop_by_delim(content, '\n');
            decl.count = (size_t)(line.data + line.count - decl.data);
            if (!nob_sv_ends_with(nob_sv_trim_right(line), DOC_SV_LIT("\\"))) break;
        }
        return decl;
    }

    int depth = 0;
    size_t i = 0;
    while (i < content->count) {
        // Doc comment outside of any body starts the next entry, for example after a macro call without ';'.
        if (depth == 0 && nob_sv_starts_with(nob_sv_from_parts(content->data + i, content->count - i), DOC_SV_LIT("/**"))) break;

        size_t skipped = doc_skip_literal_or_comment(*content, i);
        if (skipped != i) {
            i = skipped;
            continue;
        }

        char c = content->data[i++];
        if      (c == '{' || c == '(' || c == '[') depth++;
        else if (c == '}' || c == ')' || c == ']') depth--;

        // ';' ends declaration, unmatched closing brace means doc comment was the last thing in some body.
        if ((c == ';' && depth == 0) || depth < 0) break;
    }

    decl.count = i;
    nob_sv_chop_left(content, i);
    return decl;
}

/**
 * Determines kind and symbol name of the declaration, by how it starts:
 * ```
 * #define NAME ...                         macro, name right after define
 * CNDEF ... name(...);                     function, name right before first '('
 * CNDEF Function_Type name;                function, declared through function typedef, last name
 * extern ... name;                         variable, last name, or function if it has '('
 * typedef struct|union|enum {...} Name;    struct, union or enum, last name
 * typedef R (Name)(...);                   typedef, name inside first parens, (*Name) works too
 * typedef ... Name;                        typedef, last name
 * struct|union|enum Name {...};            struct, union or enum, name right after keyword
 * ```
 * RETURNS: `true` if declaration is one of the above and has a name, `false` otherwise.
 */
bool doc_classify_declaration(Nob_String_View decl, Doc_Kind *kind, Nob_String_View *symbol) {
    static const struct { Nob_String_View keyword; Doc_Kind kind; } tags[] = {
        { DOC_SV_LIT("struct"), DOC_KIND_STRUCT },
        { DOC_SV_LIT("union"),  DOC_KIND_UNION  },
        { DOC_SV_LIT("enum"),   DOC_KIND_ENUM   },
    };

    // Part of the declaration before first '(', whole declaration if there is no '('.
    Nob_String_View before_paren = doc_get_sv_till(decl, DOC_SV_LIT("("));
    bool has_paren = before_paren.count < decl.count;

    *kind   = DOC_KIND_NONE;
    *symbol = (Nob_String_View) {0};

    if (nob_sv_starts_with(decl, DOC_SV_LIT("#"))) {
        Nob_String_View directive = nob_sv_trim_left(nob_sv_from_parts(decl.data + 1, decl.count - 1));
        if (!doc_sv_starts_with_word(directive, DOC_SV_LIT("define"))) return false;
        nob_sv_chop_left(&directive, 6);

        *kind   = DOC_KIND_MACRO;
        *symbol = doc_sv_first_identifier(nob_sv_trim_left(directive));

    } else if (doc_sv_starts_with_word(decl, DOC_SV_LIT("CNDEF"))) {
        *kind   = DOC_KIND_FUNCTION;
        *symbol = doc_sv_last_identifier(before_paren);

    } else if (doc_sv_starts_with_word(decl, DOC_SV_LIT("extern"))) {
        *kind   = has_paren ? DOC_KIND_FUNCTION : DOC_KIND_VARIABLE;
        *symbol = doc_sv_last_identifier(before_paren);

    } else if (doc_sv_starts_with_word(decl, DOC_SV_LIT("typedef"))) {
        Nob_String_View type = nob_sv_trim_left(nob_sv_from_parts(decl.data + 7, decl.count - 7));
        bool has_body = doc_trim_sv_till(decl, DOC_SV_LIT("{")).data != NULL;

        *kind   = DOC_KIND_TYPEDEF;
        *symbol = doc_sv_last_identifier(decl);

        for (size_t i = 0; i < NOB_ARRAY_LEN(tags); i++) {
            if (has_body && doc_sv_starts_with_word(type, tags[i].keyword)) *kind = tags[i].kind;
        }

        // Function typedef, name is inside first parens: "typedef R (Name)(...)".
        if (*kind == DOC_KIND_TYPEDEF && has_paren) {
            Nob_String_View in_parens = nob_sv_from_parts(decl.data + before_paren.count + 1, decl.count - before_paren.count - 1);
            *symbol = doc_sv_last_identifier(doc_get_sv_till(in_parens, DOC_SV_LIT(")")));
        }

    } else {
        for (size_t i = 0; i < NOB_ARRAY_LEN(tags); i++) {
            if (!doc_sv_starts_with_word(decl, tags[i].keyword)) continue;

            *kind   = tags[i].kind;
            *symbol = doc_sv_first_identifier(nob_sv_trim_left(nob_sv_from_parts(decl.data + tags[i].keyword.count, decl.count - tags[i].keyword.count)));
        }
    }

    return *kind != DOC_KIND_NONE && symbol->count > 0;
}

/**
 * Makes signature that is displayed from the declaration, written into sb, which is cleared first.
 * Leading "CNDEF" and trailing ';' are removed.
 * Functions, variables and typedefs are joined into a single line, whitespace collapsed.
 * Macros, structs, unions and enums keep their lines, with trailing whitespace of each line trimmed.
 *
 * RETURNS: View into sb, valid until sb is changed.
 */
Nob_String_View doc_make_signature(Nob_String_View decl, Doc_Kind kind, Nob_String_Builder *sb) {
    sb->count = 0;

    decl = nob_sv_trim(decl);
    if (nob_sv_ends_with(decl, DOC_SV_LIT(";"))) decl.count--;
    if (doc_sv_starts_with_word(decl, DOC_SV_LIT("CNDEF"))) decl = nob_sv_from_parts(decl.data + 5, decl.count - 5);
    decl = nob_sv_trim(decl);

    bool single_line = kind == DOC_KIND_FUNCTION || kind == DOC_KIND_VARIABLE || kind == DOC_KIND_TYPEDEF;

    if (single_line) {
        for (size_t i = 0; i < decl.count; i++) {
            if (!isspace((unsigned char)decl.data[i])) {
                nob_da_append(sb, decl.data[i]);
            } else if (sb->count > 0 && sb->items[sb->count - 1] != ' ') {
                nob_da_append(sb, ' ');
            }
        }
    } else {
        while (decl.count > 0) {
            Nob_String_View line = nob_sv_trim_right(nob_sv_chop_by_delim(&decl, '\n'));
            if (sb->count > 0) nob_da_append(sb, '\n');
            nob_sb_append_buf(sb, line.data, line.count);
        }
    }

    return nob_sb_to_sv(*sb);
}

/**
 * Gets text inside of the block comment that content starts with, whitespace before it is skipped.
 * Content is advanced past the comment.
 *
 * RETURNS: Text between comment opening and closing, view with NULL data if content doesn't start with a block comment.
 */
Nob_String_View doc_get_block_comment(Nob_String_View *content) {
    *content = nob_sv_trim_left(*content);
    if (!nob_sv_starts_with(*content, DOC_SV_LIT("/*"))) return (Nob_String_View) {0};
    nob_sv_chop_left(content, 2);

    Nob_String_View text = doc_get_sv_till(*content, DOC_SV_LIT("*/"));
    nob_sv_chop_left(content, text.count < content->count ? text.count + 2 : text.count); // +2 for "*/".

    return text;
}

/**
 * Writes json with the comments describing library as a whole, they are not documentation entries:
 * ```
 * {
 *   "header":  "comment cnotes.h starts with: name, version, license, macro interface, conventions...",
 *   "trailer": ["comments after the last #endif: revision history, version conventions, license..."]
 * }
 * ```
 * Comment text is kept as is, frontend formats it.
 */
bool doc_write_library_json(Nob_String_View file, const char *path) {
    FILE *f = fopen(path, "wb");
    if (f == NULL) {
        nob_log(NOB_ERROR, "Could not open '%s' for writing: %s", path, strerror(errno));
        return false;
    }

    Nob_String_View content = file;
    Nob_String_View header  = doc_get_block_comment(&content);

    // Trailer starts on the line after the last #endif, empty if there is none.
    Nob_String_View trailer = {0};
    for (Nob_String_View rest = doc_trim_sv_till(file, DOC_SV_LIT("#endif")); rest.data != NULL; rest = doc_trim_sv_till(rest, DOC_SV_LIT("#endif"))) {
        nob_sv_chop_by_delim(&rest, '\n');
        trailer = rest;
    }

    fputs("{\n  \"header\": ", f);
    doc_print_json_string(f, header);
    fputs(",\n  \"trailer\": [", f);

    size_t count = 0;
    while (true) {
        Nob_String_View comment = doc_get_block_comment(&trailer);
        if (comment.data == NULL) break;

        fputs(count == 0 ? "\n    " : ",\n    ", f);
        doc_print_json_string(f, comment);
        count++;
    }

    fputs(count > 0 ? "\n  ]\n}\n" : "]\n}\n", f);
    fclose(f);

    nob_log(NOB_INFO, "Wrote library header and %zu trailing comments to '%s'.", count, path);
    return true;
}

bool doc_parse_entry(Nob_String_View symbol, Nob_String_View signature, Nob_String_View doc, Doc_Entry *entry_out) {
    static Nob_String_Builder doc__text_sb         = {0};  // LEAK.
    static Nob_String_Builder doc__description_sb  = {0};  // LEAK.

    Doc_Entry entry = {0};

    entry.symbol = symbol;
    entry.decl   = signature;

    doc__text_sb.count          = 0;
    doc__description_sb.count   = 0;


    // Examining doc line by line, lines are joined with '\n' into whatever is currently open.
    // First lines up to a blank line are the summary, text after it is description.
    // A tag line opens a tag, every following line belongs to it until the next tag line.
    // Blank lines inside description and tags separate paragraphs, same as in markdown.
    // Inside ``` fences lines are kept verbatim: indentation and blank lines stay, tags are not detected.
    // A line starting with "--" is a flags line, it is parsed into flags and not added to any text.
    Doc_Target target = DOC_TARGET_NONE;
    bool has_content = false;
    bool new_paragraph = false;
    bool in_fence = false;
    bool ok = true;

    while (doc.count > 0) {
        Nob_String_View raw = nob_sv_trim(nob_sv_chop_by_delim(&doc, '\n'));

        // Removing leading "*" and only one space after it, so indentation inside fences survives.
        if (nob_sv_starts_with(raw, DOC_SV_LIT("*"))) {
            nob_sv_chop_left(&raw, 1);
            if (nob_sv_starts_with(raw, DOC_SV_LIT(" "))) nob_sv_chop_left(&raw, 1);
        }

        Nob_String_View line = nob_sv_trim_left(raw);

        // Fence line toggles fence, unless fence is also closed on the same line, like ```code```.
        bool is_fence = nob_sv_starts_with(line, DOC_SV_LIT("```"));
        bool toggles_fence = is_fence && doc_trim_sv_till(nob_sv_from_parts(line.data + 3, line.count - 3), DOC_SV_LIT("```")).data == NULL;

        if (in_fence) {
            // Target is always open here, opening fence line opened it.
            if (toggles_fence) in_fence = false;
            doc_append_to_target(&entry, &doc__text_sb, &doc__description_sb, target, toggles_fence ? line : raw, false);
            continue;
        }

        // Blank line closes the summary, in description and tags it only starts a new paragraph.
        if (line.count == 0) {
            if (target == DOC_TARGET_SUMMARY) target = DOC_TARGET_NONE;
            else if (target != DOC_TARGET_NONE) new_paragraph = true;
            continue;
        }

        if (nob_sv_starts_with(line, DOC_SV_LIT("--"))) {
            if (!doc_parse_flags(symbol, line, &entry.flags)) ok = false;
            continue;
        }

        // Tag lines have priority, they are checked first.
        Nob_String_View tag_head = doc_get_sv_till(line, DOC_SV_LIT(":"));
        Doc_Tag         tag      = {0};
        if (!is_fence && doc_parse_tag_head(symbol, tag_head, &tag, &ok)) {
            nob_da_append(&entry.tags, tag);

            // Removing tag head from the line to just add text.
            nob_sv_chop_left(&line, tag_head.count + 1); // +1 for ':'.
            line = nob_sv_trim_left(line);
            doc_append_line(&doc__text_sb, &nob_da_last(&entry.tags).text.count, line, false);

            target = DOC_TARGET_TAG;
            has_content = true;
            new_paragraph = false;
            continue;
        }

        // Summary only starts from the very first line, if it is tagged summary is skipped.
        if (target == DOC_TARGET_NONE) target = has_content ? DOC_TARGET_DESCRIPTION : DOC_TARGET_SUMMARY;

        if (toggles_fence) in_fence = true;
        doc_append_to_target(&entry, &doc__text_sb, &doc__description_sb, target, line, new_paragraph);
        has_content = true;
        new_paragraph = false;
    }

    if (in_fence) {
        nob_log(NOB_WARNING, "Unclosed ``` code block in documentation of '%.*s'.", DOC_SV_UNPACK(symbol));
    }

    // Summary and tag texts are stored back to back in doc_text_sb, only counts were recorded,
    // since sb might have been reallocated while appending. Now pointing views into final buffer.
    const char *text_cursor = doc__text_sb.items;
    entry.summary.data = text_cursor;
    text_cursor += entry.summary.count;
    nob_da_foreach(Doc_Tag, tag, &entry.tags) {
        tag->text.data = text_cursor;
        text_cursor += tag->text.count;
    }

    entry.description = nob_sb_to_sv(doc__description_sb);

    *entry_out = entry;

    return ok;
}






//
// Testing.
//
typedef enum : uint8_t {
    PENDING             = 0,
    BUILD_FAIL,
    RUNTIME_FAIL,
    UNEXPECTED_OUTPUT,
    TIMEOUT,
    SUCCESS,
    NOT_RUN,                // Runner doesn't run this test.
} Test_Status;

// Runners an integration test is processed by, exec tests are only built against the standard library.
typedef enum : uint8_t {
    RUNNER_STD = 0,
    RUNNER_GNU,
    RUNNER_COUNT,
} Test_Runner;

typedef struct {
    Test_Status status;
    uint64_t    duration_ms;    // Time it took to build and run the test by the runner.
} Test_Result;

typedef enum : uint8_t {
    INTEGRATION   = 0,
    EXEC,
} Test_Kind;

typedef struct {
    const char **items;
    size_t count;
    size_t capacity;
} Test_Meta_Programs;

typedef struct {
    Test_Kind       kind;
    const char     *path;
    bool            excluded;       // Test is not selected by test names given to the command.
    bool            unreadable;     // Doc comment of the test couldn't be read, test is not run and stays ignored.
    Test_Result     results[RUNNER_COUNT];

    // From "/** TEST: title ... */" doc comment the test file starts with, empty if there is none.
    Nob_String_View title;
    Nob_String_View description;
    bool            gnu;                // "--gnu" flag, integration test is run only by gnu runner.
    bool            emit;               // "--emit" flag, integration test will emit code to .emit.txt file and will be compared against golden .emit.txt .
    Test_Meta_Programs meta_programs;   // "--meta=file.c" flags, names of meta programs from tests/meta/ runner enables.
} Test_Record;

typedef struct {
    Test_Record *items;
    size_t count;
    size_t capacity;
} Test_Records;

bool test_prepare_integration_entry(Nob_Walk_Entry entry);
bool test_prepare_exec_entry(Nob_Walk_Entry entry);
void test_execute_parse(Test_Record *r, Test_Runner runner, Nob_Cmd *cmd);
void test_execute_exec(Test_Record *r, Nob_Cmd *cmd);
int  test_results_name_width(const char *title, Test_Records *records, bool only_failed);
void test_print_results(const char *title, Test_Records *records, bool only_failed, int name_width);
int  test_record_compare(const void *a, const void *b);
bool test_scan_record(Test_Record *r);
const char *test_status_to_lit(Test_Status status);
const char *test_runner_to_lit(Test_Runner runner);
const char *test_kind_to_lit(Test_Kind kind);
void test_print_json_records(FILE *f, Test_Records *records, bool *first);
bool test_write_json(Test_Records *parse_records, Test_Records *exec_records, const char *path);

bool test_prepare_integration_entry(Nob_Walk_Entry entry) {
    Test_Records *records = (Test_Records *)entry.data;
    if (entry.type == FILE_REGULAR && strcmp(entry.path + strlen(entry.path) - 2, ".c") == 0) {
        char *saved_path = arena_alloc(&arena_strings, strlen(entry.path) + 1);
        strcpy(saved_path, entry.path);
        nob_da_append(records, ((Test_Record) { .kind = INTEGRATION, .path = saved_path }));
        nob_log(NOB_INFO, "test: added '%s' integration test.", entry.path);
    }

    return true;
}

bool test_prepare_exec_entry(Nob_Walk_Entry entry) {
    Test_Records *records = (Test_Records *)entry.data;
    if (entry.type == FILE_REGULAR && strcmp(entry.path + strlen(entry.path) - 2, ".c") == 0) {
        char *saved_path = arena_alloc(&arena_strings, strlen(entry.path) + 1);
        strcpy(saved_path, entry.path);
        nob_da_append(records, ((Test_Record) { .kind = EXEC, .path = saved_path, .results[RUNNER_GNU].status = NOT_RUN }));
        nob_log(NOB_INFO, "test: added '%s' exec test.", entry.path);
    }

    return true;
}

void test_execute_parse(Test_Record *r, Test_Runner runner, Nob_Cmd *cmd) {
    NOB_ASSERT(r->kind == INTEGRATION);

    Test_Status *status = &r->results[runner].status;

    nob_log(NOB_INFO, "test: '%s' [%s]:", r->path, test_runner_to_lit(runner));

    // Running test.
    nob_log(NOB_INFO, "    : processing '%s'.", r->path);

    CSTR_BUFFER(stdout_path, 128);
    CSTR_BUFFER_APPEND(stdout_path, BUILD_DIR PATH_SLASH);
    CSTR_BUFFER_APPEND(stdout_path, r->path);
    cut_file_extension(stdout_path);
    if (runner == RUNNER_GNU) CSTR_BUFFER_APPEND(stdout_path, GNU_FILE_EXTENSION);
    CSTR_BUFFER_APPEND(stdout_path, STDOUT_TXT_FILE_EXTENSION);

    CSTR_BUFFER(emit_path, 128);
    CSTR_BUFFER_APPEND(emit_path, BUILD_DIR PATH_SLASH);
    CSTR_BUFFER_APPEND(emit_path, r->path);
    cut_file_extension(emit_path);
    if (runner == RUNNER_GNU) CSTR_BUFFER_APPEND(emit_path, GNU_FILE_EXTENSION);
    CSTR_BUFFER_APPEND(emit_path, EMIT_TXT_FILE_EXTENSION);

    nob_cmd_append(cmd, runner == RUNNER_GNU 
            ? BUILD_DIR PATH_SLASH TESTS_DIR PATH_SLASH "gnu_runner" 
            : BUILD_DIR PATH_SLASH TESTS_DIR PATH_SLASH "runner"
            );
    nob_cmd_append(cmd, r->path);   // 1st arg: path to test file.
    if (r->emit) {
        nob_cmd_append(cmd, "-o", emit_path);   // 2nd arg, optional: emit path.
    }
    nob_da_foreach(const char *, meta, &r->meta_programs) {
        nob_cmd_append(cmd, *meta);  // Rest: names of meta programs to enable.
    }

    Build_Proc proc = {0};
    if (!build_proc_spawn(&proc, cmd, stdout_path)) {
        *status = RUNTIME_FAIL;
        return;
    }

    switch (build_proc_wait(&proc, TEST_TIMEOUT_MS)) {
        case PROC_TIMEOUT:
            nob_log(NOB_ERROR, "test: '%s' [%s] timed out after %d ms", r->path, test_runner_to_lit(runner), TEST_TIMEOUT_MS);
            *status = TIMEOUT;
            return;
        case PROC_FAIL:
            nob_log(NOB_ERROR, "test: '%s' [%s] fail.", r->path, test_runner_to_lit(runner));
            *status = RUNTIME_FAIL;
            return;
        case PROC_OK:
            break;
    }

    // Comparing outputs against golden.
    CSTR_BUFFER(expected_stdout_path, 128);
    CSTR_BUFFER_APPEND(expected_stdout_path, r->path);
    cut_file_extension(expected_stdout_path);
    CSTR_BUFFER_APPEND(expected_stdout_path, STDOUT_TXT_FILE_EXTENSION);
    
    if (!compare_files(expected_stdout_path, stdout_path)) {
        nob_log(NOB_ERROR, "test: unexpected stdout output.");
        *status = UNEXPECTED_OUTPUT;
        return;
    }

    if (r->emit) {
        CSTR_BUFFER(expected_emit_path, 128);
        CSTR_BUFFER_APPEND(expected_emit_path, r->path);
        cut_file_extension(expected_emit_path);
        CSTR_BUFFER_APPEND(expected_emit_path, EMIT_TXT_FILE_EXTENSION);

        if (!compare_files(expected_emit_path, emit_path)) {
            nob_log(NOB_ERROR, "test: unexpected emit output.");
            *status = UNEXPECTED_OUTPUT;
            return;
        }
    }

    *status = SUCCESS;
    nob_log(NOB_INFO, "test: '%s' [%s] ok.", r->path, test_runner_to_lit(runner));
}

void test_execute_exec(Test_Record *r, Nob_Cmd *cmd) {
    NOB_ASSERT(r->kind == EXEC);

    Test_Status *status = &r->results[RUNNER_STD].status;

    nob_log(NOB_INFO, "test: '%s':", r->path);

    // Making executable output path for the test.
    CSTR_BUFFER(output_path_buffer, 64);
    CSTR_BUFFER_APPEND(output_path_buffer, BUILD_DIR PATH_SLASH);
    CSTR_BUFFER_APPEND(output_path_buffer, r->path);
    cut_file_extension(output_path_buffer);

    // Building test executable.
    nob_log(NOB_INFO, "    : building '%s'.", output_path_buffer);

    nob_cc(cmd);
    nob_cc_flags(cmd);

    nob_cc_output(cmd, output_path_buffer);
    nob_cc_inputs(cmd, r->path);
    nob_cmd_append(cmd, BIN_DIR PATH_SLASH"libcnotes.a");

    if (!nob_cmd_run(cmd)) {
        *status = BUILD_FAIL;
        return;
    }

    // Running test.
    nob_log(NOB_INFO, "    : running '%s'.", output_path_buffer);

    CSTR_BUFFER(stdout_path, 64);
    CSTR_BUFFER_APPEND(stdout_path, output_path_buffer);
    CSTR_BUFFER_APPEND(stdout_path, STDOUT_TXT_FILE_EXTENSION);

    nob_cmd_append(cmd, output_path_buffer);
    Build_Proc proc = {0};
    if (!build_proc_spawn(&proc, cmd, stdout_path)) {
        *status = RUNTIME_FAIL;
        return;
    }

    switch (build_proc_wait(&proc, TEST_TIMEOUT_MS)) {
    case PROC_TIMEOUT:
        nob_log(NOB_ERROR, "test: '%s' timed out after %d ms", output_path_buffer, TEST_TIMEOUT_MS);
        *status = TIMEOUT;
        return;
    case PROC_FAIL:
        nob_log(NOB_ERROR, "test: '%s' fail.", output_path_buffer);
        *status = RUNTIME_FAIL;
        return;
    case PROC_OK:
        nob_log(NOB_INFO, "test: '%s' ok.", output_path_buffer);
        break;
    }


    // Comparing output against golden.
    CSTR_BUFFER(expected_stdout_path, 64);
    CSTR_BUFFER_APPEND(expected_stdout_path, r->path);
    cut_file_extension(expected_stdout_path);
    CSTR_BUFFER_APPEND(expected_stdout_path, STDOUT_TXT_FILE_EXTENSION);
    
    if (!compare_files(expected_stdout_path, stdout_path)) {
        nob_log(NOB_ERROR, "test: unexpected output.");
        *status = UNEXPECTED_OUTPUT;
        return;
    }

    *status = SUCCESS;
}

/**
 * Prints one cell of the results table padded to `width`, status of the test run by one runner.
 */
void test_print_status(Test_Status status, int width) {
    const char *color = "";
    const char *label = "";

    switch (status) {
    case PENDING:           color = "\033[1;33m"; label = "IGNORED";           break;
    case BUILD_FAIL:        color = "\033[1;31m"; label = "BUILD FAIL";        break;
    case RUNTIME_FAIL:      color = "\033[31m";   label = "RUNTIME FAIL";      break;
    case UNEXPECTED_OUTPUT: color = "\033[31m";   label = "UNEXPECTED OUTPUT"; break;
    case TIMEOUT:           color = "\033[31m";   label = "TIMEOUT";           break;
    case SUCCESS:           color = "\033[1;32m"; label = "SUCCESS";           break;
    case NOT_RUN:           color = "\033[90m";   label = "-";                 break;
    }

    fprintf(stderr, "%s%-*s\033[0m", color, width, label);
}

/**
 * RETURNS: `true` if every runner that ran the test succeeded.
 */
bool test_record_passed(const Test_Record *r) {
    for (int runner = 0; runner < RUNNER_COUNT; runner++) {
        Test_Status status = r->results[runner].status;
        if (status != SUCCESS && status != NOT_RUN) return false;
    }
    return true;
}

/**
 * RETURNS: Width of the name column, fitting `title` and names of the tests that would be printed.
 */
int test_results_name_width(const char *title, Test_Records *records, bool only_failed) {
    int name_width = (int)strlen(title);
    nob_da_foreach(Test_Record, r, records) {
        if (r->excluded) continue;
        if (only_failed && test_record_passed(r)) continue;

        int length = (int)strlen(get_file_name(r->path));
        if (length > name_width) name_width = length;
    }
    return name_width;
}

/**
 * Orders test records by path, used to print results table in alphabetical order.
 */
int test_record_compare(const void *a, const void *b) {
    return strcmp(((const Test_Record *)a)->path, ((const Test_Record *)b)->path);
}

/**
 * Prints results table of `records` under `title`, one row per test and one status column per runner.
 * If `only_failed` is set, only tests that failed by at least one runner are printed.
 * Table is not printed if there are no rows.
 */
void test_print_results(const char *title, Test_Records *records, bool only_failed, int name_width) {
    const int status_width = sizeof("UNEXPECTED OUTPUT") + 2;

    bool any = false;
    nob_da_foreach(Test_Record, r, records) {
        if (r->excluded) continue;
        if (only_failed && test_record_passed(r)) continue;
        any = true;
    }
    if (!any) return;

    fprintf(stderr, "    \033[1m%-*s", name_width, title);
    for (int runner = 0; runner < RUNNER_COUNT; runner++) {
        fprintf(stderr, "%-*s", status_width, test_runner_to_lit(runner));
    }
    fprintf(stderr, "\033[0m\n");

    nob_da_foreach(Test_Record, r, records) {
        if (r->excluded) continue;
        if (only_failed && test_record_passed(r)) continue;

        fprintf(stderr, "    %-*s", name_width, get_file_name(r->path));
        for (int runner = 0; runner < RUNNER_COUNT; runner++) {
            test_print_status(r->results[runner].status, status_width);
        }
        fprintf(stderr, "\n");
    }
    fprintf(stderr, "\n");
}

/**
 * Reads doc comment the test file starts with into title, description and flags of the record.
 * Comment must have "TEST:" tag, its text is the title, paragraphs after it are the description:
 * ```
 * TEST: Array declarators in parameters adjusted to pointers.
 *
 * Longer description of what is tested.
 *
 * --gnu --meta=reparse.c
 * ```
 * Flags are read from the whole comment: "--gnu" runs test by gnu runner, every "--meta=file.c" adds
 * meta program from tests/meta/ that runner enables.
 * Files without such comment are fine, their title and description stay empty.
 *
 * RETURNS: `false` if the file couldn't be read or the comment has invalid flags.
 */
bool test_scan_record(Test_Record *r) {
    static Nob_String_Builder sb = {0}; // LEAK.
    sb.count = 0; // nob_read_entire_file appends, previous test content must be dropped.

    if (!nob_read_entire_file(r->path, &sb)) {
        nob_log(NOB_ERROR, "test: '%s' couldn't open for doc scan.", r->path);
        return false;
    }

    Nob_String_View content = nob_sb_to_sv(sb);
    Nob_String_View doc     = doc_get_next_comment(&content);
    if (doc.data == NULL) return true;

    Doc_Entry entry = {0};
    bool ok = doc_parse_entry(nob_sv_from_cstr(r->path), (Nob_String_View) {0}, doc, &entry);

    nob_da_foreach(Doc_Tag, t, &entry.tags) {
        if (t->kind != TEST) continue;

        // First paragraph of the tag is the title, the rest is the description.
        Nob_String_View description = doc_trim_sv_till(t->text, DOC_SV_LIT("\n\n"));
        Nob_String_View title       = nob_sv_from_parts(t->text.data, t->text.count - description.count);
        description = nob_sv_trim(description);

        // Texts of the entry are reused by the next doc_parse_entry call, so they are copied.
        r->title       = arena_sv_dup(&arena_strings, title);
        r->description = arena_sv_dup(&arena_strings, description);
        break;
    }

    nob_da_foreach(Doc_Flag, flag, &entry.flags) {
        switch (flag->kind) {
        case DOC_FLAG_GNU:
            r->gnu = true;
            r->results[RUNNER_STD].status = NOT_RUN;
            break;
        case DOC_FLAG_EMIT:
            r->emit = true;
            break;
        case DOC_FLAG_META: {
            // Flag value points into the file buffer, which is reused by the next scan, so it is copied.
            char *name = arena_alloc(&arena_strings, flag->value.count + 1);
            if (name == NULL) {
                ok = false;
                break;
            }
            memcpy(name, flag->value.data, flag->value.count);
            name[flag->value.count] = '\0';
            nob_da_append(&r->meta_programs, name);
        } break;
        case DOC_FLAG_NONE:
            NOB_UNREACHABLE("Unknown flags are rejected by doc_parse_flags.");
        }
    }

    nob_da_free(entry.tags);
    nob_da_free(entry.flags);
    return ok;
}

const char *test_status_to_lit(Test_Status status) {
    switch (status) {
    case PENDING:           return "ignored";
    case BUILD_FAIL:        return "build_fail";
    case RUNTIME_FAIL:      return "runtime_fail";
    case UNEXPECTED_OUTPUT: return "unexpected_output";
    case TIMEOUT:           return "timeout";
    case SUCCESS:           return "success";
    case NOT_RUN:           return "not_run";
    }
    return "<UNKNOWN>";
}

const char *test_runner_to_lit(Test_Runner runner) {
    switch (runner) {
    case RUNNER_STD:   return "std";
    case RUNNER_GNU:   return "gnu";
    case RUNNER_COUNT: break;
    }
    return "<UNKNOWN>";
}

const char *test_kind_to_lit(Test_Kind kind) {
    switch (kind) {
    case INTEGRATION: return "integration";
    case EXEC:        return "exec";
    }
    return "<UNKNOWN>";
}

void test_print_json_records(FILE *f, Test_Records *records, bool *first) {
    nob_da_foreach(Test_Record, r, records) {
        fputs(*first ? "\n" : ",\n", f);
        *first = false;

        fputs("    { \"path\": ", f);
        doc_print_json_string(f, nob_sv_from_cstr(r->path));

        // Overall status is the first failure among runners that ran the test, excluded test is ignored.
        Test_Status status   = r->excluded ? PENDING : SUCCESS;
        uint64_t    duration = 0;
        for (int runner = 0; runner < RUNNER_COUNT && !r->excluded; runner++) {
            Test_Result *result = &r->results[runner];
            if (status == SUCCESS && result->status != SUCCESS && result->status != NOT_RUN) status = result->status;
            duration += result->duration_ms;
        }

        fprintf(f, ", \"kind\": \"%s\", \"status\": \"%s\", \"duration_ms\": %llu, \"gnu\": %s,\n",
                test_kind_to_lit(r->kind), test_status_to_lit(status),
                (unsigned long long)duration, r->gnu ? "true" : "false");

        fputs("      \"runners\": {", f);
        bool first_runner = true;
        for (int runner = 0; runner < RUNNER_COUNT && !r->excluded; runner++) {
            Test_Result *result = &r->results[runner];
            if (result->status == NOT_RUN) continue;

            fprintf(f, "%s \"%s\": { \"status\": \"%s\", \"duration_ms\": %llu }",
                    first_runner ? "" : ",", test_runner_to_lit(runner),
                    test_status_to_lit(result->status), (unsigned long long)result->duration_ms);
            first_runner = false;
        }
        fputs(first_runner ? "},\n" : " },\n", f);
        fputs("      \"title\": ", f);
        doc_print_json_string(f, r->title);
        fputs(",\n      \"description\": ", f);
        doc_print_json_string(f, r->description);
        fputs(" }", f);
    }
}

/**
 * Writes results of the test run as json, frontend shows them on its tests page.
 * Test "status" and "duration_ms" combine its runners, "runners" lists only runners that ran the test:
 * ```
 * {
 *   "generated": "2026-11-25T10:00:00Z",
 *   "commit":    "sha from GITHUB_SHA environment variable, empty when run locally",
 *   "tests": [
 *     {
 *       "path", "kind": "integration|exec", "status", "duration_ms", "gnu",
 *       "runners": { "std": { "status", "duration_ms" }, "gnu": { "status", "duration_ms" } },
 *       "title", "description"
 *     }
 *   ]
 * }
 * ```
 */
bool test_write_json(Test_Records *integration_records, Test_Records *exec_records, const char *path) {
    FILE *f = fopen(path, "wb");
    if (f == NULL) {
        nob_log(NOB_ERROR, "Could not open '%s' for writing: %s", path, strerror(errno));
        return false;
    }

    char generated[32] = {0};
    time_t now = time(NULL);
    strftime(generated, sizeof(generated), "%Y-%m-%dT%H:%M:%SZ", gmtime(&now));

    const char *commit = getenv("GITHUB_SHA");

    fprintf(f, "{\n  \"generated\": \"%s\",\n  \"commit\": ", generated);
    doc_print_json_string(f, nob_sv_from_cstr(commit != NULL ? commit : ""));
    fputs(",\n  \"tests\": [", f);

    bool first = true;
    test_print_json_records(f, integration_records, &first);
    test_print_json_records(f, exec_records, &first);

    fputs(first ? "]\n}\n" : "\n  ]\n}\n", f);
    fclose(f);

    nob_log(NOB_INFO, "test: wrote results to '%s'.", path);
    return true;
}

Proc_Result how_to_execute(char *path, Nob_Cmd *cmd) {
    nob_log(NOB_INFO, "how_to: running '%s' how_to.", path);
    nob_cmd_append(cmd, "make", "-C", path);

    Build_Proc proc = {0};
    if (!build_proc_spawn(&proc, cmd, NULL))
        return PROC_FAIL;

    switch (build_proc_wait(&proc, TEST_TIMEOUT_MS)) {
        case PROC_TIMEOUT:
            nob_log(NOB_ERROR, "how_to: '%s' timed out after %d ms", path, TEST_TIMEOUT_MS);
            return PROC_TIMEOUT;
        case PROC_FAIL: return PROC_FAIL;
        case PROC_OK:   return PROC_OK;
    }
}

bool how_to_execute_entry(Nob_Walk_Entry entry) {
    // Skip walk examlples dir, is always the first dir entry.
    if (strcmp(entry.path, HOW_TO_DIR) == 0) return true;

    Cmd *cmd = (Cmd *)entry.data;
    *entry.action = NOB_WALK_SKIP;
    if (entry.type == FILE_DIRECTORY) {
        Proc_Result result = how_to_execute((char *)entry.path, cmd);
        if (result != PROC_OK) return false;
    }

    return true;
}













typedef int (Command_Func)(int *argc, char ***argv);

typedef struct {
    const char *name;
    const char *options;
    const char *description;
    Command_Func *func;
} Command;

int help_command(int *argc, char ***argv);
int test_command(int *argc, char ***argv);
int clean_command(int *argc, char ***argv);
int lib_command(int *argc, char ***argv);
int doc_command(int *argc, char ***argv);
int stat_command(int *argc, char ***argv);
int all_command(int *argc, char ***argv);

const static Command commands[] = {
    { "help",       "",             "List all available commands.", help_command },
    { "test",       "",             "Run the tests and check their output.", test_command },
    { "clean",      "",             "Recursivly deletes "BUILD_DIR PATH_SLASH" and "BIN_DIR PATH_SLASH" directories.", clean_command },
    { "lib",        "",             "Will compile whole library into .o file and then produce static library.", lib_command },
    { "doc",        "",             "Will run documentation renderer on whole library API.", doc_command },
    { "stat",       "",             "Counts lines and semicolons of library implementation, in total and by section.", stat_command },
    { "all",        "",             "Cleans, compiles library, runs tests, and uses library with compiler to run all examples.", all_command },
};

void commands_list(void) {
    size_t count = sizeof(commands) / sizeof(commands[0]);

    size_t max_name = 0;
    size_t max_opts = 0;

    /* Find longest name and options for alignment */
    for (size_t i = 0; i < count; i++) {
        size_t name_len = strlen(commands[i].name);
        size_t opts_len = strlen(commands[i].options);

        if (name_len > max_name) max_name = name_len;
        if (opts_len > max_opts) max_opts = opts_len;
    }

    printf("Available commands:\n\n");

    for (size_t i = 0; i < count; i++) {
        const Command *cmd = &commands[i];

        printf("  \033[1;36m%-*s\033[0m %-*s  %s\n",
               (int)max_name, cmd->name,
               (int)max_opts, cmd->options,
               cmd->description);
    }

    printf("\n");
}

int help_command(int *argc, char ***argv) {
    NOB_UNUSED(argc);
    NOB_UNUSED(argv);

    commands_list();
    return 0;
}

int test_command(int *argc, char ***argv) {
    if (!nob_mkdir_if_not_exists(TESTS_DIR))                                                return 1;
    if (!nob_mkdir_if_not_exists(TESTS_DIR PATH_SLASH INTEGRATION_DIR))                           return 1;
    if (!nob_mkdir_if_not_exists(TESTS_DIR PATH_SLASH EXEC_DIR))                            return 1;
    if (!nob_mkdir_if_not_exists(BUILD_DIR))                                                return 1;
    if (!nob_mkdir_if_not_exists(BUILD_DIR PATH_SLASH TESTS_DIR))                           return 1;
    if (!nob_mkdir_if_not_exists(BUILD_DIR PATH_SLASH TESTS_DIR PATH_SLASH INTEGRATION_DIR))      return 1;
    if (!nob_mkdir_if_not_exists(BUILD_DIR PATH_SLASH TESTS_DIR PATH_SLASH EXEC_DIR))       return 1;

    arena_strings = arena_make(1024*1024); // Paths, titles and descriptions of the tests.

    Test_Records parse_records  = {0};
    Test_Records exec_records   = {0};

    // Find all available tests.
    if (!nob_walk_dir(TESTS_DIR PATH_SLASH INTEGRATION_DIR, test_prepare_integration_entry, .data = &parse_records)) return 1;
    if (!nob_walk_dir(TESTS_DIR PATH_SLASH EXEC_DIR, test_prepare_exec_entry, .data = &exec_records)) return 1;

    qsort(parse_records.items, parse_records.count, sizeof(Test_Record), test_record_compare);
    qsort(exec_records.items, exec_records.count, sizeof(Test_Record), test_record_compare);

    // Using supplied test paths, reporting if test path not found.
    if (*argc != 0) {
        int    len   = *argc;
        char **names = *argv;
        const char *name;

        nob_da_foreach(Test_Record, r, &parse_records) {
            r->excluded = true;
            name = get_file_name(r->path);
            
            for (int j = 0; j < len; j++) {
                if (names[j] == NULL) continue;
                
                if (strcmp(names[j], name) == 0) {
                    r->excluded = false;
                    names[j]  = NULL;
                    continue;
                }
            }
        }

        nob_da_foreach(Test_Record, r, &exec_records) {
            r->excluded = true;
            name = get_file_name(r->path);

            for (int j = 0; j < len; j++) {
                if (names[j] == NULL) continue;

                if (strcmp(names[j], name) == 0) {
                    r->excluded = false;
                    names[j]  = NULL;
                    continue;
                }
            }
        }

        for (int j = 0; j < len; j++) {
            if (names[j] != NULL) {
                nob_log(NOB_WARNING, "test: '%s' was not found.", names[j]);
            }
            nob_shift(*argv, *argc);
        }
    }

    Nob_Cmd cmd = {0};

    // Building runner, and gnu runner.
    nob_log(NOB_INFO, "test: building test runners.");

    // Meta programs are compiled into runners, test enables them by "--meta=file.c" flag.
    Nob_File_Paths meta_children = {0};
    Nob_File_Paths meta_sources  = {0};
    if (!nob_read_entire_dir(TESTS_DIR PATH_SLASH META_DIR, &meta_children)) return -1;
    nob_da_foreach(const char *, child, &meta_children) {
        size_t len = strlen(*child);
        if (len < 2 || strcmp(*child + len - 2, ".c") != 0) continue;

        const char *path = nob_temp_sprintf(TESTS_DIR PATH_SLASH META_DIR PATH_SLASH "%s", *child);
        char *saved_path = arena_alloc(&arena_strings, strlen(path) + 1);
        strcpy(saved_path, path);
        nob_da_append(&meta_sources, saved_path);
    }

    nob_cc(&cmd);
    nob_cc_flags(&cmd);

    nob_cc_output(&cmd, BUILD_DIR PATH_SLASH TESTS_DIR PATH_SLASH "runner");
    nob_cc_inputs(&cmd, TESTS_DIR PATH_SLASH "runner.c");
    nob_da_append_many(&cmd, meta_sources.items, meta_sources.count);

    if (!nob_cmd_run(&cmd)) return -1;

    nob_cc(&cmd);
    nob_cc_flags(&cmd);
    nob_cmd_append(&cmd, "-DCN_GNU");
    nob_cc_output(&cmd, BUILD_DIR PATH_SLASH TESTS_DIR PATH_SLASH "gnu_runner");
    nob_cc_inputs(&cmd, TESTS_DIR PATH_SLASH "runner.c");
    nob_da_append_many(&cmd, meta_sources.items, meta_sources.count);

    if (!nob_cmd_run(&cmd)) return -1;

    nob_da_free(meta_children);
    nob_da_free(meta_sources);

    // Executing tests, test with unreadable doc comment is not run and stays ignored.
    // Integration tests are run by every runner, except "--gnu" tests that are run only by gnu runner.
    nob_da_foreach(Test_Record, r, &parse_records) {
        if (!r->excluded) r->unreadable = !test_scan_record(r);
    }

    for (int runner = 0; runner < RUNNER_COUNT; runner++) {
        nob_da_foreach(Test_Record, r, &parse_records) {
            if (r->excluded || r->unreadable || r->results[runner].status == NOT_RUN) continue;

            uint64_t start = nob_nanos_since_unspecified_epoch();
            test_execute_parse(r, runner, &cmd);
            r->results[runner].duration_ms = (nob_nanos_since_unspecified_epoch() - start) / (NOB_NANOS_PER_SEC / 1000);
        }
    }

    nob_da_foreach(Test_Record, r, &exec_records) {
        if (r->excluded) continue;

        uint64_t start = nob_nanos_since_unspecified_epoch();
        if (test_scan_record(r)) {
            test_execute_exec(r, &cmd);
        }
        r->results[RUNNER_STD].duration_ms = (nob_nanos_since_unspecified_epoch() - start) / (NOB_NANOS_PER_SEC / 1000);
    }

    // Counting runs, every runner that ran a test is one run.
    uint64_t passed[RUNNER_COUNT] = {0};
    uint64_t total[RUNNER_COUNT]  = {0};
    bool     failed = false;

    Test_Records *all_records[] = { &parse_records, &exec_records };
    for (size_t k = 0; k < NOB_ARRAY_LEN(all_records); k++) {
        nob_da_foreach(Test_Record, r, all_records[k]) {
            if (r->excluded) continue;
            if (!test_record_passed(r)) failed = true;

            for (int runner = 0; runner < RUNNER_COUNT; runner++) {
                if (r->results[runner].status == NOT_RUN) continue;
                total[runner]  += 1;
                passed[runner] += r->results[runner].status == SUCCESS;
            }
        }
    }

    // Showing test results, if any test failed only failed tests are shown.
    fprintf(stderr, "\n");
    int name_width       = test_results_name_width(INTEGRATION_DIR, &parse_records, failed);
    int exec_name_width  = test_results_name_width(EXEC_DIR, &exec_records, failed);
    if (exec_name_width > name_width) name_width = exec_name_width;
    name_width += 4;

    test_print_results(INTEGRATION_DIR, &parse_records, failed, name_width);
    test_print_results(EXEC_DIR, &exec_records, failed, name_width);

    uint64_t all_passed = 0;
    uint64_t all_total  = 0;
    Nob_String_Builder per_runner = {0};
    for (int runner = 0; runner < RUNNER_COUNT; runner++) {
        all_passed += passed[runner];
        all_total  += total[runner];
        nob_sb_appendf(&per_runner, "%s%s [%"PRIu64"/%"PRIu64"]", runner == 0 ? "" : ", ", test_runner_to_lit(runner), passed[runner], total[runner]);
    }
    nob_sb_append_null(&per_runner);

    nob_log(failed ? NOB_ERROR : NOB_INFO, "test: total [%"PRIu64"/%"PRIu64"] passed, %s.", all_passed, all_total, per_runner.items);
    nob_sb_free(per_runner);

    // Results for the tests page of the documentation site.
    if (!nob_mkdir_if_not_exists(DOC_DIR)) return 1;
    test_write_json(&parse_records, &exec_records, DOC_DIR PATH_SLASH"tests.json");


    NOB_FREE(cmd.items);
    arena_free(&arena_strings);

    return failed;
}

// int record_command(int *argc, char ***argv) {
//     if (!nob_mkdir_if_not_exists(SRC_DIR)) return 1;
//     if (!nob_mkdir_if_not_exists(TESTS_DIR)) return 1;
//     if (!nob_mkdir_if_not_exists(BIN_DIR)) return 1;
// 
//     Nob_Cmd cmd = {0};
// 
//     if (*argc == 0) {
// 
//         if (!confirm("Are you sure you want to re-record ALL tests again?")) return 1;
//         
//         // Rerecord all available tests.
//         if (!nob_walk_dir(TESTS_DIR, test_record_entry, .data = &cmd)) 
//             return 1;
//     } else {
//         // Use test files provided by the arguments.
//         while (*argc > 0) {
//             const char *file = nob_shift(*argv, *argc);
// 
//             test_record(file, &cmd);
//         }
//     }   
//     
//     NOB_FREE(cmd.items);
// 
//     return 0;
// }

int how_to_command(int *argc, char ***argv) {
    NOB_UNUSED(argc);
    NOB_UNUSED(argv);

    arena_strings = arena_make(1024);

    // Executing tests
    Nob_Cmd cmd = {0};

    // Find all available how to and execute the,.
    if (!nob_walk_dir(HOW_TO_DIR, how_to_execute_entry, .data = &cmd)) return 1;
    
    return 0;
}

int clean_command(int *argc, char ***argv) {
    NOB_UNUSED(argc);
    NOB_UNUSED(argv);

    Nob_Cmd cmd = {0};

    clean(&cmd);
    
    NOB_FREE(cmd.items);

    return 0;
}

int lib_command(int *argc, char ***argv) {
    NOB_UNUSED(argc);
    NOB_UNUSED(argv);

    Nob_Cmd cmd = {0};

    clean(&cmd);

    if (!nob_mkdir_if_not_exists(BUILD_DIR)) return 1;
    if (!nob_mkdir_if_not_exists(BUILD_DIR"/"OBJ_DIR)) return 1;
    if (!nob_mkdir_if_not_exists(BIN_DIR)) return 1;

    compile_static_lib(&cmd);
    
    NOB_FREE(cmd.items);

    return 0;
}

int doc_command(int *argc, char ***argv) {
    NOB_UNUSED(argc);
    NOB_UNUSED(argv);


    if (!nob_mkdir_if_not_exists(DOC_DIR)) return 1;

    const char *json_path = DOC_DIR PATH_SLASH"doc.json";
    FILE *json = fopen(json_path, "wb");
    if (json == NULL) {
        nob_log(NOB_ERROR, "Could not open '%s' for writing: %s", json_path, strerror(errno));
        return 1;
    }
    fputs("[\n", json);
    size_t entry_count = 0;


    // Making string builder and opening file.
    Nob_String_Builder sb = {0};
    if (!nob_read_entire_file("cnotes.h", &sb)) return 1;

    Nob_String_View content = nob_sb_to_sv(sb);

    // Comments about the library as a whole go into their own json.
    if (!doc_write_library_json(content, DOC_DIR PATH_SLASH"library.json")) return 1;

    // Cutting content down to the needed size.
    content = doc_get_sv_till(content, DOC_SV_LIT("#ifdef CN_IMPLEMENTATION"));

    // Every doc comment is followed by declaration it documents, unless it is a section banner,
    // which switches the module of all following entries.
    Nob_String_View    module       = DOC_SV_LIT("misc");
    Nob_String_Builder signature_sb = {0};  // Cleared for every entry, it is printed right away.
    Doc_Entry          doc_entry    = {0};

    while (true) {
        Nob_String_View doc = doc_get_next_comment(&content);
        if (doc.data == NULL) break;

        Nob_String_View section = doc_get_section(doc);
        if (section.count > 0) {
            module = section;
            continue;
        }

        Nob_String_View decl = doc_get_declaration(&content);

        Doc_Kind        kind;
        Nob_String_View symbol;
        if (!doc_classify_declaration(decl, &kind, &symbol)) continue;

        if (!doc_sv_has_library_prefix(symbol)) {
            nob_log(NOB_WARNING, "Documented symbol '%.*s' is not prefixed with 'cn_', 'Cn_' or 'CN_', skipping it.", DOC_SV_UNPACK(symbol));
            continue;
        }

        // Internal `cn__` declarations are not documented.
        if (symbol.data[3] == '_') {
            nob_log(NOB_WARNING, "Documented symbol '%.*s' is internal, skipping it.", DOC_SV_UNPACK(symbol));
            continue;
        }

        Nob_String_View signature = doc_make_signature(decl, kind, &signature_sb);
        if (!doc_parse_entry(symbol, signature, doc, &doc_entry)) return -1;
        doc_entry.kind   = kind;
        doc_entry.module = module;

        // Emitting warning if declaration.
        bool has_since_tag = false;
        nob_da_foreach(Doc_Tag, t, &doc_entry.tags) {
            if (t->kind == SINCE) {
                has_since_tag = true;
                break;
            }
        }

        if (!has_since_tag) {
            nob_log(NOB_WARNING, "Documented symbol '%.*s' doesn't contain SINCE tag.", DOC_SV_UNPACK(symbol));
        }

        if (entry_count > 0) fputs(",\n", json);
        doc_print_json_entry(json, &doc_entry);
        entry_count++;

        // Tags and flags are appended by doc_parse_entry into fresh lists every time.
        nob_da_free(doc_entry.tags);
        nob_da_free(doc_entry.flags);
    }

    fputs(entry_count > 0 ? "\n]\n" : "]\n", json);
    fclose(json);
    nob_log(NOB_INFO, "Wrote %zu documentation entries to '%s'.", entry_count, json_path);

    nob_sb_free(signature_sb);

    nob_sb_free(sb);

    return 0;
}

typedef struct {
    Nob_String_View name;
    size_t lines;
    size_t semicolons;
} Stat_Section;

typedef struct {
    Stat_Section *items;
    size_t count;
    size_t capacity;
} Stat_Sections;

/**
 * Returns name of the section if block comment is an implementation section banner, empty view otherwise.
 */
Nob_String_View stat_get_section(Nob_String_View comment) {
    while (comment.count > 0) {
        Nob_String_View line = nob_sv_trim(nob_sv_chop_by_delim(&comment, '\n'));
        if (nob_sv_starts_with(line, DOC_SV_LIT("*"))) line = nob_sv_trim_left(nob_sv_from_parts(line.data + 1, line.count - 1));

        if (nob_sv_starts_with(line, DOC_SV_LIT("IMPLEMENTATION SECTION:"))) {
            return nob_sv_trim(nob_sv_from_parts(line.data + 23, line.count - 23));
        }
    }

    return (Nob_String_View) {0};
}

int stat_command(int *argc, char ***argv) {
    NOB_UNUSED(argc);
    NOB_UNUSED(argv);

    Nob_String_Builder sb = {0};
    if (!nob_read_entire_file("cnotes.h", &sb)) return 1;

    Nob_String_View content = doc_trim_sv_till(nob_sb_to_sv(sb), DOC_SV_LIT("#ifdef CN_IMPLEMENTATION"));
    if (content.data == NULL) {
        nob_log(NOB_ERROR, "Could not find '#ifdef CN_IMPLEMENTATION' in 'cnotes.h'.");
        return 1;
    }

    // Everything before the first banner is counted only in total.
    Stat_Sections sections = {0};
    Stat_Section  total    = { .name = DOC_SV_LIT("Total") };
    Stat_Section *current  = NULL;

    size_t i = 0;
    while (i < content.count) {
        // Literals and comments are skipped as a whole, only their lines are counted.
        size_t end = doc_skip_literal_or_comment(content, i);
        if (end != i) {
            Nob_String_View skipped = nob_sv_from_parts(content.data + i, end - i);

            if (nob_sv_starts_with(skipped, DOC_SV_LIT("/*"))) {
                Nob_String_View name = stat_get_section(skipped);
                if (name.count > 0) {
                    nob_da_append(&sections, ((Stat_Section) { .name = name }));
                    current = &sections.items[sections.count - 1];
                }
            }

            for (size_t j = 0; j < skipped.count; j++) {
                if (skipped.data[j] != '\n') continue;
                total.lines++;
                if (current) current->lines++;
            }

            i = end;
            continue;
        }

        char c = content.data[i];
        if (c == '\n') {
            total.lines++;
            if (current) current->lines++;
        } else if (c == ';') {
            total.semicolons++;
            if (current) current->semicolons++;
        }

        i++;
    }

    size_t max_name = total.name.count;
    nob_da_foreach(Stat_Section, s, &sections) {
        if (s->name.count > max_name) max_name = s->name.count;
    }

    printf("\n  \033[1;36m%-*s\033[0m  %10s  %10s  %7s\n", (int)max_name, "Section", "Lines", "Semicolons", "Share");
    nob_da_foreach(Stat_Section, s, &sections) {
        double share = total.semicolons > 0 ? 100.0 * (double)s->semicolons / (double)total.semicolons : 0.0;
        printf("  %-*.*s  %10zu  %10zu  %6.1f%%\n", (int)max_name, DOC_SV_UNPACK(s->name), s->lines, s->semicolons, share);
    }
    printf("  \033[1m%-*.*s  %10zu  %10zu\033[0m\n\n", (int)max_name, DOC_SV_UNPACK(total.name), total.lines, total.semicolons);

    nob_da_free(sections);
    nob_sb_free(sb);

    return 0;
}

int all_command(int *argc, char ***argv) {
    NOB_UNUSED(argc);
    NOB_UNUSED(argv);

    int    argc_ = 0;
    char **argv_ = NULL;

    clean_command(&argc_, &argv_);
    if (lib_command(&argc_, &argv_) != 0) return 1;
    if (test_command(&argc_, &argv_) != 0) return 1;
    if (how_to_command(&argc_, &argv_) != 0) return 1;

    return 0;
}



int main(int argc, char **argv) {
    nob_set_log_handler(nob_cancer_log_handler);

    NOB_GO_REBUILD_URSELF_PLUS(argc, argv, "cnotes.h");

    // Point git at the tracked hooks folder (.githooks), so fresh clones get the pre-commit hook.
    if (nob_file_exists(".git") == 1 && nob_file_exists(".githooks") == 1) {
        Nob_Cmd hooks_cmd = {0};
        nob_cmd_append(&hooks_cmd, "git", "config", "core.hooksPath", ".githooks");
        nob_cmd_run(&hooks_cmd);
        nob_cmd_free(hooks_cmd);
    }

    const char *program_name = shift(argv, argc);
    NOB_UNUSED(program_name);

    if (argc == 0) {
        return all_command(&argc, &argv);
    }

    const char *command_name;
    while (argc > 0) {
        command_name = nob_shift(argv, argc);

        for (size_t i = 0; i < NOB_ARRAY_LEN(commands); i++) {
            if (strcmp(command_name, commands[i].name) == 0) {
                if (commands[i].func(&argc, &argv) != 0) 
                    return 1;
                goto continue_outer;
            }
        }

        nob_log(NOB_ERROR, "unknown command: '%s'.", command_name);
        commands_list();
continue_outer:
        ;
    }   

    return 0;
}


