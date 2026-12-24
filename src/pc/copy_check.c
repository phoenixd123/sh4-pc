/* What a picked path is. The port recompiles one executable, so a folder is a playable copy only when it holds the
 * GOG 1.0 gog v5 SILENT HILL 4.exe; anything else is named instead of started. Windows dialogs and the hand-over to
 * a copy's own game live here too, so the launcher itself stays free of the shell's API. */
#include "copy_check.h"
#include "rt.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#ifndef _WIN32
#include <strings.h>
#define strcasecmp SDL_strcasecmp
#endif
#include "../fs.h"
#include "../mods/zip.h"
#ifdef _WIN32
#include <windows.h>
#include <winioctl.h>
#include <commdlg.h>
#include <shlobj.h>
#include <shellapi.h>
#include <wchar.h>
#include <SDL.h>
#else
#include <SDL.h>
#include <unistd.h>
#ifdef __ANDROID__
#include <SDL_system.h>
#else
#include <sys/wait.h>
#include <errno.h>
#endif
#endif

/* The release the recompilation is written against (sh4vita pins the same one). */
#define GOG_V5_SHA256 "cf7081a6c78dbe51f6dc2e1c9bd978d8486f1d7b59d7a3b88e027c9b39f21dd0"

static int is_dir(const char *p) {
    struct stat st;
    return p && stat(p, &st) == 0 && (st.st_mode & S_IFMT) == S_IFDIR;
}
static int is_file(const char *p) {
    struct stat st;
    return p && stat(p, &st) == 0 && (st.st_mode & S_IFMT) != S_IFDIR;
}

static const char *base_name(const char *p) {
    const char *b = p;
    for (const char *s = p; *s; s++)
        if (*s == '/' || *s == '\\') b = s + 1;
    return b;
}

/* The folder's copy of a name, whatever its case: Windows installs write "SILENT HILL 4.exe", and a rip may not. */
static int find_in(const char *dir, const char *name, char *out, size_t n) {
    DIR *d = opendir(dir);
    struct dirent *e;
    int found = 0;
    if (!d) return 0;
    while ((e = readdir(d)))
        if (!strcasecmp(e->d_name, name)) {
            snprintf(out, n, "%s", e->d_name);
            found = 1;
            break;
        }
    closedir(d);
    return found;
}

/* ---- SHA-256 (FIPS 180-4): the executable is identified by its hash, not by its size ---- */

typedef struct { uint32_t h[8]; uint64_t len; uint8_t buf[64]; size_t n; } Sha256;

static const uint32_t K256[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2,
};

static uint32_t ror(uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }

static void sha256_block(Sha256 *s, const uint8_t *p) {
    uint32_t w[64], a, b, c, d, e, f, g, h;
    for (int i = 0; i < 16; i++) w[i] = (uint32_t)p[4 * i] << 24 | (uint32_t)p[4 * i + 1] << 16 | (uint32_t)p[4 * i + 2] << 8 | p[4 * i + 3];
    for (int i = 16; i < 64; i++) {
        uint32_t s0 = ror(w[i - 15], 7) ^ ror(w[i - 15], 18) ^ (w[i - 15] >> 3);
        uint32_t s1 = ror(w[i - 2], 17) ^ ror(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    a = s->h[0], b = s->h[1], c = s->h[2], d = s->h[3], e = s->h[4], f = s->h[5], g = s->h[6], h = s->h[7];
    for (int i = 0; i < 64; i++) {
        uint32_t S1 = ror(e, 6) ^ ror(e, 11) ^ ror(e, 25), ch = (e & f) ^ (~e & g);
        uint32_t t1 = h + S1 + ch + K256[i] + w[i];
        uint32_t S0 = ror(a, 2) ^ ror(a, 13) ^ ror(a, 22), maj = (a & b) ^ (a & c) ^ (b & c);
        h = g, g = f, f = e, e = d + t1, d = c, c = b, b = a, a = t1 + S0 + maj;
    }
    s->h[0] += a, s->h[1] += b, s->h[2] += c, s->h[3] += d;
    s->h[4] += e, s->h[5] += f, s->h[6] += g, s->h[7] += h;
}

static void sha256_init(Sha256 *s) {
    static const uint32_t iv[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
                                   0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    memcpy(s->h, iv, sizeof iv);
    s->len = 0;
    s->n = 0;
}

static void sha256_update(Sha256 *s, const uint8_t *p, size_t n) {
    s->len += (uint64_t)n << 3;
    while (n) {
        size_t take = 64 - s->n;
        if (take > n) take = n;
        memcpy(s->buf + s->n, p, take);
        s->n += take, p += take, n -= take;
        if (s->n == 64) sha256_block(s, s->buf), s->n = 0;
    }
}

static void sha256_final(Sha256 *s, uint8_t out[32]) {
    uint64_t bits = s->len;
    uint8_t pad = 0x80;
    sha256_update(s, &pad, 1);
    pad = 0;
    while (s->n != 56) sha256_update(s, &pad, 1);
    uint8_t lenbuf[8];
    for (int i = 0; i < 8; i++) lenbuf[i] = (uint8_t)(bits >> (56 - 8 * i));
    sha256_update(s, lenbuf, 8);
    for (int i = 0; i < 8; i++) {
        out[4 * i] = (uint8_t)(s->h[i] >> 24), out[4 * i + 1] = (uint8_t)(s->h[i] >> 16);
        out[4 * i + 2] = (uint8_t)(s->h[i] >> 8), out[4 * i + 3] = (uint8_t)s->h[i];
    }
}

void sh4_sha256_file(const char *path, char hex[65]) {
    Sha256 s;
    uint8_t buf[64 * 1024], sum[32];
    FILE *f = fopen(path, "rb");
    hex[0] = 0;
    if (!f) return;
    sha256_init(&s);
    size_t n;
    while ((n = fread(buf, 1, sizeof buf, f)) > 0) sha256_update(&s, buf, n);
    fclose(f);
    sha256_final(&s, sum);
    for (int i = 0; i < 32; i++) snprintf(hex + 2 * i, 3, "%02x", sum[i]);
}

/* A disc image: ISO 9660 names its boot program in SYSTEM.CNF. Reading the first megabyte is enough to tell a
 * console disc from anything else, and naming the program is what makes the refusal useful. */
static int disc_program(const char *path, char *out, size_t n) {
    FILE *f = fopen(path, "rb");
    uint8_t *buf;
    long size;
    out[0] = 0;
    if (!f) return 0;
    fseek(f, 0, SEEK_END);
    size = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (size <= 0 || size > (800L << 20)) {
        fclose(f);
        return 0;
    }
    buf = malloc((size_t)size);
    if (!buf) {
        fclose(f);
        return 0;
    }
    if (fread(buf, 1, (size_t)size, f) != (size_t)size) {
        free(buf);
        fclose(f);
        return 0;
    }
    fclose(f);
    for (long i = 0; i + 10 < size && i < (1L << 20); i++)
        if (!memcmp(buf + i, "SLUS_", 5) || !memcmp(buf + i, "SLES_", 5) || !memcmp(buf + i, "SLPM_", 5)) {
            size_t k = 0;
            while (k < 10 && k + 1 < n && buf[i + k] >= 32 && buf[i + k] < 127) out[k] = (char)buf[i + k], k++;
            out[k] = 0;
            break;
        }
    free(buf);
    return out[0] != 0;
}

int sh4_check_copy(const char *path, char *dir, size_t dn, char *msg, size_t mn) {
    char exe[700];
    if (msg && mn) msg[0] = 0;
    if (dir && dn) dir[0] = 0;
    if (!path || !*path) return SH4_COPY_NONE;

    if (is_dir(path)) {
        char name[260], full[700], data[700];
        if (!find_in(path, "SILENT HILL 4.exe", name, sizeof name)) {
            if (msg) snprintf(msg, mn, "There is no SILENT HILL 4.exe in that folder.\n\nPick the folder that "
                                       "holds the executable beside data/, demo/, movie/ and sound/.");
            return SH4_COPY_NONE;
        }
        snprintf(full, sizeof full, "%s/%s", path, name);
        snprintf(data, sizeof data, "%s/data", path);
        if (!is_dir(data)) {
            if (msg) snprintf(msg, mn, "%s is there, but data/ is not.\n\nPick the installation folder itself, "
                                       "not the folder above it.", name);
            return SH4_COPY_NONE;
        }
        if (dir) snprintf(dir, dn, "%s", path);
#ifndef PORT_LAUNCHER_ONLY
        /* The recompiled code matches one executable by its hash. */
        sh4_sha256_file(full, exe);
        if (strcasecmp(exe, GOG_V5_SHA256)) {
            if (msg) snprintf(msg, mn, "This is Silent Hill 4, but not the release this port recompiles.\n\n"
                                       "SILENT HILL 4.exe has SHA-256\n%s\n\n"
                                       "The port needs the GOG version, 1.0 gog v5:\n%s", exe, GOG_V5_SHA256);
            return SH4_COPY_WRONG_EXE;
        }
        if (msg) snprintf(msg, mn, "Silent Hill 4: The Room, GOG 1.0 gog v5.\n\nSILENT HILL 4.exe matches the "
                                   "executable the port was written against.");
#else
        /* No recompiled code here: the launcher only starts the copy's own executable, so any PC copy with
         * SILENT HILL 4.exe beside data/ works; the hash check belongs to a build made from the copy. */
        (void)exe;
        if (msg) snprintf(msg, mn, "Silent Hill 4: The Room, PC copy.\n\nThis launcher build starts this copy's own "
                                   "SILENT HILL 4.exe. A build made from your own copy runs the recompiled port and "
                                   "needs the GOG 1.0 gog v5 executable.");
#endif
        return SH4_COPY_GAME;
    }

    if (!is_file(path)) {
        if (msg) snprintf(msg, mn, "That path is not a Silent Hill 4 copy.\n\nPick the folder that holds "
                                   "SILENT HILL 4.exe beside data/, demo/, movie/ and sound/.");
        return SH4_COPY_NONE;
    }
    {
        const char *b = base_name(path), *dot = strrchr(b, '.');
        if (dot && !strcasecmp(dot, ".exe")) {
            char parent[700];
            size_t k = (size_t)(b - path);
            if (k) {
                snprintf(parent, sizeof parent, "%.*s", (int)(k - (k && (path[k - 1] == '/' || path[k - 1] == '\\'))), path);
                return sh4_check_copy(parent, dir, dn, msg, mn);
            }
        }
        if (dot && (!strcasecmp(dot, ".zip"))) {
            if (zip_archive_has_game(path)) {
                if (msg) snprintf(msg, mn, "That zip is a pre-installed copy of Silent Hill 4: it holds "
                                           "SILENT HILL 4.exe and data/.\n\nOptions > Import a .zip download "
                                           "unpacks it beside itself and makes the folder inside the game.");
                return SH4_COPY_DOWNLOAD;
            }
            if (msg) snprintf(msg, mn, "That is a .zip with no game in it. If it is a mod, Options > Install a mod "
                                       "puts it in mods/.");
            return SH4_COPY_MOD;
        }
        if (dot && (!strcasecmp(dot, ".iso") || !strcasecmp(dot, ".bin") || !strcasecmp(dot, ".img") ||
                    !strcasecmp(dot, ".cue"))) {
            char prog[16];
            if (dot && !strcasecmp(dot, ".cue")) {
                if (msg) snprintf(msg, mn, "That is a .cue sheet.\n\nThe port reads the PC release: point it at the "
                                           "folder holding SILENT HILL 4.exe instead. The PlayStation 2 disc it names "
                                           "is MIPS code with the console's own data formats.");
                return SH4_COPY_PS2;
            }
            if (disc_program(path, prog, sizeof prog))
                snprintf(msg, mn, "That is the PlayStation 2 disc: it starts %s.\n\nThe port recompiles the GOG PC "
                                  "release, whose executable is x86 code; a PS2 disc cannot run here.", prog);
            else
                snprintf(msg, mn, "That disc does not look like the PC release.\n\nThe port recompiles the GOG 1.0 gog "
                                  "v5 SILENT HILL 4.exe; install that, then pick its folder.");
            return SH4_COPY_PS2;
        }
    }
    if (msg) snprintf(msg, mn, "That is not Silent Hill 4.\n\nPick the folder that holds SILENT HILL 4.exe, or "
                               "a mod archive (.zip).");
    return SH4_COPY_NONE;
}

/* ---- a game download, unpacked beside itself --------------------------------------------------------- */

static int rm_tree(const char *path) {
    struct stat st;
    if (!path || !*path || stat(path, &st)) return 0;
    if ((st.st_mode & S_IFMT) != S_IFDIR) return unlink(path) == 0;
    {
        DIR *d = opendir(path);
        struct dirent *e;
        if (d) {
            while ((e = readdir(d))) {
                char child[700];
                if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
                snprintf(child, sizeof child, "%s/%s", path, e->d_name);
                rm_tree(child);
            }
            closedir(d);
        }
    }
    return rmdir(path) == 0;
}

/* A folder is the installation when SILENT HILL 4.exe and data/ are directly in it. */
static int game_here(const char *dir) {
    char exe[260], data[260], full[700];
    if (!find_in(dir, "SILENT HILL 4.exe", exe, sizeof exe)) return 0;
    if (!find_in(dir, "data", data, sizeof data)) return 0;
    snprintf(full, sizeof full, "%s/%s", dir, data);
    return is_dir(full);
}

/* The installation may sit inside the archive's own wrapper folder; two levels is what rips use. */
static int find_game_below(const char *root, int depth, char *out, size_t n) {
    DIR *d;
    struct dirent *e;
    if (game_here(root)) {
        snprintf(out, n, "%s", root);
        return 1;
    }
    if (depth <= 0) return 0;
    if (!(d = opendir(root))) return 0;
    while ((e = readdir(d))) {
        char child[700];
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
        snprintf(child, sizeof child, "%s/%s", root, e->d_name);
        if (find_game_below(child, depth - 1, out, n)) {
            closedir(d);
            return 1;
        }
    }
    closedir(d);
    return 0;
}

int sh4_import_zip(const char *zip, char *dir, size_t dn, char *msg, size_t mn) {
    char stem[260] = "", dest[700], found[700], err[700] = "";
    const char *base = base_name(zip), *dot;
    size_t prefix, k = 0;
    if (dir && dn) dir[0] = 0;
    if (msg && mn) msg[0] = 0;
    if (!zip_archive_has_game(zip)) {
        if (msg) snprintf(msg, mn, "That archive has no SILENT HILL 4.exe and data/ in it, so it is not a game "
                                   "download. A mod archive is installed with Options > Install a mod.");
        return 0;
    }
    dot = strrchr(base, '.');
    for (const char *p = base; *p && (!dot || p < dot) && k + 1 < sizeof stem; p++) {
        char c = *p;
        if (c == '<' || c == '>' || c == ':' || c == '"' || c == '/' || c == '\\' || c == '|' || c == '?' || c == '*')
            c = '_';
        stem[k++] = c;
    }
    stem[k] = 0;
    if (!stem[0]) snprintf(stem, sizeof stem, "Silent Hill 4");
    prefix = (size_t)(base - zip);
    snprintf(dest, sizeof dest, "%.*s%s", (int)prefix, zip, stem);
    if (!game_here(dest)) {
        mkdir(dest, 0755);
        if (zip_extract_file(zip, dest, err, sizeof err) < 0) {
            rm_tree(dest);
            if (msg) snprintf(msg, mn, "%s", err);
            return 0;
        }
    }
    if (!find_game_below(dest, 2, found, sizeof found)) {
        if (msg) snprintf(msg, mn, "The archive was unpacked to\n\n%s\n\nbut no folder in it holds "
                                   "SILENT HILL 4.exe beside data/.", dest);
        return 0;
    }
    if (dir) snprintf(dir, dn, "%s", found);
    if (msg) snprintf(msg, mn, "Imported the download into\n\n%s\n\nThe game code still has to be built from "
                               "this copy; the launcher-only build plays its own executable.", found);
    return 1;
}

#ifdef _WIN32
/* ---- the copy's save folder, under {data} so RecompLauncher backs it up ---- */

/* The original executable keeps its saves in save/ beside itself. The launcher-only build is started by
 * RecompLauncher with --data; a directory junction turns that save/ into {data}/save, which recomplauncher.json
 * lists, so backups and restores find the original game's saves too. Best effort: on any failure the copy is
 * left as it was and the game still saves into it. */
static int make_dirs_w(const wchar_t *path) {
    wchar_t tmp[1024];
    if (!path || !*path || wcslen(path) >= sizeof tmp / sizeof *tmp) return 0;
    wcscpy(tmp, path);
    for (size_t i = 1; tmp[i]; i++) {
        if (tmp[i] == L'/') tmp[i] = L'\\';
        if (tmp[i] != L'\\' || (i == 2 && tmp[1] == L':')) continue;
        wchar_t c = tmp[i];
        tmp[i] = 0;
        if (!CreateDirectoryW(tmp, NULL) && GetLastError() != ERROR_ALREADY_EXISTS) {
            DWORD a = GetFileAttributesW(tmp);
            if (a == INVALID_FILE_ATTRIBUTES || !(a & FILE_ATTRIBUTE_DIRECTORY)) { tmp[i] = c; return 0; }
        }
        tmp[i] = c;
    }
    if (!CreateDirectoryW(tmp, NULL) && GetLastError() != ERROR_ALREADY_EXISTS) {
        DWORD a = GetFileAttributesW(tmp);
        if (a == INVALID_FILE_ATTRIBUTES || !(a & FILE_ATTRIBUTE_DIRECTORY)) return 0;
    }
    return 1;
}

/* Copies files under src into dst; a file already in dst that is the same age or newer is kept. */
static int copy_tree_w(const wchar_t *src, const wchar_t *dst) {
    wchar_t pat[1200];
    WIN32_FIND_DATAW fd;
    HANDLE h;
    if (swprintf(pat, sizeof pat / sizeof *pat, L"%ls\\*", src) < 0) return 0;
    h = FindFirstFileW(pat, &fd);
    if (h == INVALID_HANDLE_VALUE) return GetLastError() == ERROR_FILE_NOT_FOUND;
    int ok = 1;
    do {
        if (!wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L"..")) continue;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) continue;
        wchar_t s[1200], d[1200];
        if (swprintf(s, sizeof s / sizeof *s, L"%ls\\%ls", src, fd.cFileName) < 0 ||
            swprintf(d, sizeof d / sizeof *d, L"%ls\\%ls", dst, fd.cFileName) < 0) { ok = 0; break; }
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (!make_dirs_w(d) || !copy_tree_w(s, d)) { ok = 0; break; }
        } else {
            WIN32_FILE_ATTRIBUTE_DATA fb;
            if (GetFileAttributesExW(d, GetFileExInfoStandard, &fb) &&
                CompareFileTime(&fb.ftLastWriteTime, &fd.ftLastWriteTime) >= 0) continue;
            if (!CopyFileW(s, d, FALSE)) { ok = 0; break; }
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return ok;
}

static int remove_tree_w(const wchar_t *path) {
    DWORD a = GetFileAttributesW(path);
    if (a == INVALID_FILE_ATTRIBUTES) return 1;
    if (a & FILE_ATTRIBUTE_REPARSE_POINT) return RemoveDirectoryW(path) != 0;
    if (!(a & FILE_ATTRIBUTE_DIRECTORY)) return DeleteFileW(path) != 0;
    wchar_t pat[1200];
    WIN32_FIND_DATAW fd;
    if (swprintf(pat, sizeof pat / sizeof *pat, L"%ls\\*", path) < 0) return 0;
    HANDLE h = FindFirstFileW(pat, &fd);
    if (h != INVALID_HANDLE_VALUE) {
        int ok = 1;
        do {
            if (!wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L"..")) continue;
            wchar_t c[1200];
            if (swprintf(c, sizeof c / sizeof *c, L"%ls\\%ls", path, fd.cFileName) < 0 || !remove_tree_w(c)) {
                ok = 0;
                break;
            }
        } while (FindNextFileW(h, &fd));
        FindClose(h);
        if (!ok) return 0;
    }
    return RemoveDirectoryW(path) != 0;
}

/* A directory junction `link` -> `target` (no administrator rights needed, unlike a symbolic link). */
static int make_junction(const wchar_t *link, const wchar_t *target) {
    wchar_t full[1024], subst[1040];
    typedef struct {
        DWORD tag;
        WORD len, res, sub_off, sub_len, print_off, print_len;
        WCHAR buf[1];
    } JunctionBuf;
    uint8_t raw[4096];
    DWORD n = GetFullPathNameW(target, (DWORD)(sizeof full / sizeof *full), full, NULL);
    if (!n || n >= sizeof full / sizeof *full) return 0;
    if (swprintf(subst, sizeof subst / sizeof *subst, L"\\??\\%ls", full) < 0) return 0;
    size_t sl = wcslen(subst), pl = wcslen(full);
    if (!CreateDirectoryW(link, NULL)) return 0;
    memset(raw, 0, sizeof raw);
    JunctionBuf *jb = (JunctionBuf *)raw;
    jb->tag = IO_REPARSE_TAG_MOUNT_POINT;
    jb->sub_len = (WORD)(sl * sizeof(WCHAR));
    jb->print_off = (WORD)((sl + 1) * sizeof(WCHAR));
    jb->print_len = (WORD)(pl * sizeof(WCHAR));
    jb->len = (WORD)(8 + (sl + 1 + pl + 1) * sizeof(WCHAR));
    memcpy(jb->buf, subst, (sl + 1) * sizeof(WCHAR));
    memcpy(jb->buf + sl + 1, full, (pl + 1) * sizeof(WCHAR));
    DWORD rawlen = 16 + (DWORD)((sl + 1 + pl + 1) * sizeof(WCHAR));
    int ok = 0;
    if (rawlen <= sizeof raw) {
        HANDLE h = CreateFileW(link, GENERIC_WRITE, 0, NULL, OPEN_EXISTING,
                               FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, NULL);
        if (h != INVALID_HANDLE_VALUE) {
            DWORD got = 0;
            ok = DeviceIoControl(h, FSCTL_SET_REPARSE_POINT, raw, rawlen, NULL, 0, &got, NULL) != 0;
            CloseHandle(h);
        }
    }
    if (!ok) RemoveDirectoryW(link);
    return ok;
}

static int redirect_saves(const char *dir, const char *data) {
    wchar_t wdir[700], wdata[700], link[1200], target[1200];
    if (MultiByteToWideChar(CP_ACP, 0, dir, -1, wdir, (int)(sizeof wdir / sizeof *wdir)) <= 0 ||
        MultiByteToWideChar(CP_ACP, 0, data, -1, wdata, (int)(sizeof wdata / sizeof *wdata)) <= 0) return 0;
    for (wchar_t *p = wdir; *p; p++) if (*p == L'/') *p = L'\\';
    for (wchar_t *p = wdata; *p; p++) if (*p == L'/') *p = L'\\';
    if (swprintf(link, sizeof link / sizeof *link, L"%ls\\save", wdir) < 0 ||
        swprintf(target, sizeof target / sizeof *target, L"%ls\\save", wdata) < 0) return 0;
    if (!make_dirs_w(target)) {
        rt_log("[saves] cannot make %ls, saves stay in the copy", target);
        return 0;
    }
    DWORD a = GetFileAttributesW(link);
    if (a == INVALID_FILE_ATTRIBUTES) {
        if (!make_junction(link, target)) {
            rt_log("[saves] cannot link %ls to %ls, saves stay in the copy", link, target);
            return 0;
        }
        rt_log("[saves] %ls -> %ls", link, target);
        return 1;
    }
    if (a & FILE_ATTRIBUTE_REPARSE_POINT) return 1;  /* already linked */
    if (!(a & FILE_ATTRIBUTE_DIRECTORY)) {
        rt_log("[saves] %ls is not a folder, saves stay where they are", link);
        return 0;
    }
    /* First run with an existing save folder: keep every save under {data}/save, then link it. */
    if (!copy_tree_w(link, target)) {
        rt_log("[saves] cannot copy %ls to %ls, saves stay in the copy", link, target);
        return 0;
    }
    if (!remove_tree_w(link)) {
        rt_log("[saves] cannot replace %ls with a link, saves stay in the copy", link);
        return 0;
    }
    if (!make_junction(link, target)) {
        CreateDirectoryW(link, NULL);
        copy_tree_w(target, link);
        rt_log("[saves] cannot link %ls to %ls, saves stay in the copy", link, target);
        return 0;
    }
    rt_log("[saves] moved %ls to %ls and linked it", link, target);
    return 1;
}

/* Start the copy's own executable with the wide-character API and a quoted command line, so a GOG folder
 * with spaces or non-ASCII characters in its path works. 1 when it started, with `pi` open. */
static int start_original(const char *dir, PROCESS_INFORMATION *pi, char *exe, size_t exen) {
    char name[260];
    if (!dir || !*dir || !find_in(dir, "SILENT HILL 4.exe", name, sizeof name)) return 0;
    if (g_data_dir[0]) redirect_saves(dir, g_data_dir);
    snprintf(exe, exen, "%s/%s", dir, name);
    wchar_t wdir[700], wexe[1400], wcmd[1404];
    int dn = MultiByteToWideChar(CP_ACP, 0, dir, -1, wdir, (int)(sizeof wdir / sizeof *wdir));
    int en = MultiByteToWideChar(CP_ACP, 0, exe, -1, wexe, (int)(sizeof wexe / sizeof *wexe));
    if (dn <= 0 || en <= 0) return 0;
    for (wchar_t *p = wexe; *p; p++)
        if (*p == '/') *p = '\\';
    for (wchar_t *p = wdir; *p; p++)
        if (*p == '/') *p = '\\';
    swprintf(wcmd, sizeof wcmd / sizeof *wcmd, L"\"%ls\"", wexe);
    STARTUPINFOW si;
    memset(&si, 0, sizeof si);
    si.cb = sizeof si;
    if (!CreateProcessW(wexe, wcmd, NULL, NULL, FALSE, 0, NULL, wdir, &si, pi)) return 0;
    CloseHandle(pi->hThread);
    return 1;
}

int sh4_start_original(const char *dir) {
    PROCESS_INFORMATION pi;
    char exe[700];
    if (!start_original(dir, &pi, exe, sizeof exe)) return 0;
    CloseHandle(pi.hProcess);
    rt_log("launcher: started the copy's own %s", exe);
    return 1;
}

int sh4_run_original(const char *dir) {
    PROCESS_INFORMATION pi;
    char exe[700];
    if (!start_original(dir, &pi, exe, sizeof exe)) return -1;
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 0;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hProcess);
    rt_log("launcher: the copy's own %s exited with code %lu", exe, (unsigned long)code);
    return (int)code;
}

/* ---- PCSX2: where the PlayStation 2 release is actually playable -------------------------------------- */

static int pcsx2_path(char *out, size_t n) {
    static const char *const rel[] = {"Programs\\PCSX2\\pcsx2-qt.exe", "PCSX2\\pcsx2-qt.exe",
                                      "PCSX2\\pcsx2.exe"};
    static const char *const envs[] = {"LOCALAPPDATA", "ProgramFiles", "ProgramFiles(x86)"};
    for (size_t e = 0; e < sizeof envs / sizeof *envs; e++) {
        const char *root = getenv(envs[e]);
        if (!root || !*root) continue;
        for (size_t r = 0; r < sizeof rel / sizeof *rel; r++) {
            snprintf(out, n, "%s\\%s", root, rel[r]);
            if (is_file(out)) return 1;
        }
    }
    {
        char found[700];
        if (SearchPathA(NULL, "pcsx2-qt.exe", NULL, (DWORD)sizeof found, found, NULL) && is_file(found)) {
            snprintf(out, n, "%s", found);
            return 1;
        }
        if (SearchPathA(NULL, "pcsx2.exe", NULL, (DWORD)sizeof found, found, NULL) && is_file(found)) {
            snprintf(out, n, "%s", found);
            return 1;
        }
    }
    out[0] = 0;
    return 0;
}

int sh4_pcsx2_found(void) {
    char exe[700];
    return pcsx2_path(exe, sizeof exe);
}

int sh4_open_ps2(const char *path) {
    char exe[700], cmd[1500];
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    if (!pcsx2_path(exe, sizeof exe)) return 0;
    snprintf(cmd, sizeof cmd, "\"%s\" \"%s\"", exe, path);
    memset(&si, 0, sizeof si);
    si.cb = sizeof si;
    memset(&pi, 0, sizeof pi);
    if (!CreateProcessA(NULL, cmd, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) return 0;
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    rt_log("launcher: opened the PlayStation 2 disc in %s", exe);
    return 1;
}

int sh4_open_folder(const char *path) {
    wchar_t wp[900];
    if (!path || !*path) return 0;
    if (!MultiByteToWideChar(CP_ACP, 0, path, -1, wp, (int)(sizeof wp / sizeof *wp))) return 0;
    return (INT_PTR)ShellExecuteW(NULL, L"open", wp, NULL, NULL, SW_SHOWNORMAL) > 32;
}
#elif defined(__ANDROID__)
/* ---- Android: the game folders on the device. There is no desktop shell here: no file dialogs, Wine or PCSX2. ------- */

static int android_name_is_game(const char *s) {
    char low[256];
    size_t n = strlen(s);
    if (n >= sizeof low) n = sizeof low - 1;
    for (size_t i = 0; i < n; i++) low[i] = s[i] >= 'A' && s[i] <= 'Z' ? (char)(s[i] + 32) : s[i];
    low[n] = 0;
    return strstr(low, "silent") || strstr(low, "sh4") || strstr(low, "hill") ? 1 : 0;
}

static void android_add_dir(char dirs[][512], int *n, int max, const char *path) {
    struct stat a, b;
    for (int i = 0; i < *n; i++) {
        if (!strcmp(dirs[i], path)) return;
        if (stat(dirs[i], &a) == 0 && stat(path, &b) == 0 && a.st_ino && a.st_dev == b.st_dev && a.st_ino == b.st_ino)
            return;  /* /sdcard and /storage/emulated/0 name the same folder */
    }
    if (*n >= max) return;
    snprintf(dirs[*n], 512, "%s", path);
    (*n)++;
}

/* A copy directly in root, inside a child whose name looks like the game (a wrapper folder allowed), or inside
 * Download/Downloads. The rest of shared storage is not walked: that would take too long on a phone. */
static void android_scan_root(const char *root, char dirs[][512], int *n, int max) {
    char p[700], found[700];
    if (*n >= max || !is_dir(root)) return;
    if (game_here(root)) {
        android_add_dir(dirs, n, max, root);
        return;
    }
    DIR *d = opendir(root);
    if (!d) return;
    struct dirent *e;
    while ((e = readdir(d)) && *n < max) {
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
        snprintf(p, sizeof p, "%s/%s", root, e->d_name);
        if (!is_dir(p)) continue;
        if (android_name_is_game(e->d_name)) {
            if (find_game_below(p, 1, found, sizeof found)) android_add_dir(dirs, n, max, found);
        } else if (!SDL_strcasecmp(e->d_name, "Download") || !SDL_strcasecmp(e->d_name, "Downloads")) {
            DIR *dd = opendir(p);
            if (!dd) continue;
            struct dirent *c;
            while ((c = readdir(dd)) && *n < max) {
                if (!strcmp(c->d_name, ".") || !strcmp(c->d_name, "..") || !android_name_is_game(c->d_name)) continue;
                char q[900];
                if (snprintf(q, sizeof q, "%s/%s", p, c->d_name) >= (int)sizeof q) continue;
                if (find_game_below(q, 1, found, sizeof found)) android_add_dir(dirs, n, max, found);
            }
            closedir(dd);
        }
    }
    closedir(d);
}

int sh4_find_game_dirs(char dirs[][512], int max) {
    char p[700];
    int n = 0;
    if (max <= 0) return 0;
    const char *ext = SDL_AndroidGetExternalStoragePath();
    if (ext && *ext) android_scan_root(ext, dirs, &n, max);
    android_scan_root("/storage/emulated/0", dirs, &n, max);
    android_scan_root("/sdcard", dirs, &n, max);
    DIR *sd = opendir("/storage");
    if (sd) {
        struct dirent *e;
        while ((e = readdir(sd)) && n < max) {
            if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..") || !strcmp(e->d_name, "emulated") ||
                !strcmp(e->d_name, "self"))
                continue;
            if (snprintf(p, sizeof p, "/storage/%s", e->d_name) < (int)sizeof p) android_scan_root(p, dirs, &n, max);
        }
        closedir(sd);
    }
    return n;
}

int sh4_start_original(const char *dir) { (void)dir; return 0; }
int sh4_run_original(const char *dir) { (void)dir; return -1; }
int sh4_pcsx2_found(void) { return 0; }
int sh4_open_ps2(const char *path) { (void)path; return 0; }
int sh4_open_folder(const char *path) { (void)path; return 0; }
int sh4_pick_folder(const char *start, char *out, size_t n) { (void)start; (void)out; (void)n; return 0; }
int sh4_pick_game_file(const char *start, char *out, size_t n) { (void)start; (void)out; (void)n; return 0; }
int sh4_pick_game_archive(const char *start, char *out, size_t n) { (void)start; (void)out; (void)n; return 0; }
int sh4_pick_archive(const char *start, char *out, size_t n) { (void)start; (void)out; (void)n; return 0; }
int sh4_confirm(const char *title, const char *text) { (void)title; (void)text; return 0; }
#else
/* ---- macOS / Linux: the copy's own game through Wine, POSIX saves link, system dialogs -------------------- */

extern char **environ;

static char **child_env(void) {
    static char *env[512];
    static int ready;
    if (!ready) {
        size_t i = 0;
        for (char **e = environ; *e && i + 1 < sizeof env / sizeof *env; e++) {
            /* Never feed the port's bundled SDL libraries to a system dialog program. */
            if (!strncmp(*e, "LD_LIBRARY_PATH=", 16) || !strncmp(*e, "LD_PRELOAD=", 11)) continue;
            env[i++] = *e;
        }
        env[i] = NULL;
        ready = 1;
    }
    return env;
}

static int in_path(const char *tool, char *out, size_t n) {
    const char *path = getenv("PATH");
    if (!path) return 0;
    while (*path) {
        const char *end = strchr(path, ':');
        size_t len = end ? (size_t)(end - path) : strlen(path);
        if (len && snprintf(out, n, "%.*s/%s", (int)len, path, tool) < (int)n && is_file(out) && access(out, X_OK) == 0)
            return 1;
        if (!end) break;
        path = end + 1;
    }
    return 0;
}

static int copy_tree(const char *src, const char *dst) {
    struct stat st;
    if (!src || stat(src, &st)) return 0;
    if ((st.st_mode & S_IFMT) == S_IFDIR) {
        DIR *d = opendir(src);
        struct dirent *e;
        if (!d) return 0;
        mkdir(dst, 0755);
        int ok = 1;
        while ((e = readdir(d))) {
            char a[700], b[700];
            if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
            snprintf(a, sizeof a, "%s/%s", src, e->d_name);
            snprintf(b, sizeof b, "%s/%s", dst, e->d_name);
            if (!copy_tree(a, b)) { ok = 0; break; }
        }
        closedir(d);
        return ok;
    }
    FILE *in = fopen(src, "rb"), *out = in ? fopen(dst, "wb") : NULL;
    if (!in || !out) { if (in) fclose(in); if (out) fclose(out); return 0; }
    char buf[65536];
    size_t n;
    int ok = 1;
    while ((n = fread(buf, 1, sizeof buf, in)) > 0)
        if (fwrite(buf, 1, n, out) != n) { ok = 0; break; }
    if (ferror(in)) ok = 0;
    fclose(in);
    if (fclose(out)) ok = 0;
    return ok;
}

#ifdef __APPLE__
/* Runs argv with stdout captured (first non-empty line in out, trimmed). env has no bundled library path. */
static int run_capture(char *const argv[], char *out, size_t n) {
    int fd[2];
    pid_t p;
    int got = 0;
    out[0] = 0;
    if (pipe(fd)) return 0;
    p = fork();
    if (p < 0) { close(fd[0]); close(fd[1]); return 0; }
    if (p == 0) {
        close(fd[0]);
        dup2(fd[1], 1);
        close(fd[1]);
        execve(argv[0], argv, child_env());
        _exit(127);
    }
    close(fd[1]);
    FILE *f = fdopen(fd[0], "r");
    if (f) {
        char line[1024];
        while (fgets(line, sizeof line, f)) {
            size_t l = strlen(line);
            while (l && (line[l - 1] == '\n' || line[l - 1] == '\r' || line[l - 1] == ' ' || line[l - 1] == '\t')) line[--l] = 0;
            char *s = line;
            while (*s == ' ' || *s == '\t') s++;
            if (!*s) continue;
            snprintf(out, n, "%s", s);
            got = 1;
            break;
        }
        fclose(f);
    } else
        close(fd[0]);
    int st = 0;
    while (waitpid(p, &st, 0) < 0 && errno == EINTR) {}
    if (!got) out[0] = 0;
    return got;
}
#endif

#ifdef __APPLE__
#define APPLE_FOLDER_SCRIPT                                                                                         \
    "on run argv\n"                                                                                                 \
    "  set p to \"Where is Silent Hill 4? Pick the folder that holds SILENT HILL 4.exe and data/\"\n"               \
    "  if (count of argv) > 0 then\n"                                                                               \
    "    set f to choose folder with prompt p default location (POSIX file (item 1 of argv))\n"                    \
    "  else\n"                                                                                                      \
    "    set f to choose folder with prompt p\n"                                                                    \
    "  end if\n"                                                                                                    \
    "  return POSIX path of f\n"                                                                                    \
    "end run\n"
#define APPLE_FILE_SCRIPT                                                                                           \
    "on run argv\n"                                                                                                 \
    "  set p to (item 1 of argv)\n"                                                                                 \
    "  if (count of argv) > 2 then\n"                                                                               \
    "    set f to choose file with prompt p default location (POSIX file (item 3 of argv))\n"                      \
    "  else\n"                                                                                                      \
    "    set f to choose file with prompt p\n"                                                                      \
    "  end if\n"                                                                                                    \
    "  return POSIX path of f\n"                                                                                    \
    "end run\n"
#define APPLE_CONFIRM_SCRIPT                                                                                        \
    "on run argv\n"                                                                                                 \
    "  set t to item 1 of argv\n"                                                                                   \
    "  set m to item 2 of argv\n"                                                                                   \
    "  set r to display dialog m with title t buttons {\"No\", \"Yes\"} default button \"Yes\" cancel button \"No\" with icon caution\n" \
    "  return button returned of r\n"                                                                              \
    "end run\n"
#endif

/* The folder and file dialogs: macOS's own (osascript); other systems have none here. */
static int pick_path(const char *title, const char *start, int want_dir, const char *filter, char *out, size_t n) {
    (void)filter;
    out[0] = 0;
#ifdef __APPLE__
    const char *at = start && *start && is_dir(start) ? start : NULL;
    char exe[1024];
    if (!in_path("osascript", exe, sizeof exe)) {
        rt_log("launcher: no file dialog: osascript is missing");
        return 0;
    }
    char *argv[8];
    int a = 0;
    argv[a++] = exe;
    argv[a++] = (char *)"-e";
    if (want_dir) {
        argv[a++] = (char *)APPLE_FOLDER_SCRIPT;
        if (at) argv[a++] = (char *)at;
    } else {
        argv[a++] = (char *)APPLE_FILE_SCRIPT;
        argv[a++] = (char *)title;
        argv[a++] = (char *)title;
        if (at) argv[a++] = (char *)at;
    }
    argv[a] = NULL;
    if (!run_capture(argv, out, n)) return 0;
    size_t l = strlen(out);
    while (l > 1 && out[l - 1] == '/') out[--l] = 0;
    return out[0] != 0;
#else
    (void)title; (void)start; (void)want_dir;
    rt_log("launcher: no file dialog on this system");
    return 0;
#endif
}

int sh4_pick_folder(const char *start, char *out, size_t n) {
    return pick_path("Where is Silent Hill 4? Pick the folder that holds SILENT HILL 4.exe and data/", start, 1, NULL, out, n);
}
int sh4_pick_game_file(const char *start, char *out, size_t n) {
    return pick_path("SILENT HILL 4.exe, or a disc image", start, 0, "*.exe *.iso *.bin *.cue", out, n);
}
int sh4_pick_game_archive(const char *start, char *out, size_t n) {
    return pick_path("A pre-installed game download (.zip)", start, 0, "*.zip", out, n);
}
int sh4_pick_archive(const char *start, char *out, size_t n) {
    return pick_path("A mod archive", start, 0, "*.zip", out, n);
}

int sh4_confirm(const char *title, const char *text) {
#ifdef __APPLE__
    char exe[1024], out[64];
    if (in_path("osascript", exe, sizeof exe)) {
        char *argv[] = {exe, (char *)"-e", (char *)APPLE_CONFIRM_SCRIPT, (char *)title, (char *)text, NULL};
        if (run_capture(argv, out, sizeof out)) return !strcasecmp(out, "Yes");
    }
#endif
    rt_log("launcher: no question dialog available for: %s", title);
    return 0;
}

/* Make <data>/save and link <dir>/save to it, copying an existing save folder first (POSIX symlink). */
static int redirect_saves_posix(const char *dir, const char *data) {
    char target[900], link[900], parent[900];
    struct stat st;
    snprintf(target, sizeof target, "%s/save", data);
    snprintf(parent, sizeof parent, "%s", target);
    for (char *p = parent + 1; *p; p++)
        if (*p == '/') { *p = 0; mkdir(parent, 0755); *p = '/'; }
    mkdir(target, 0755);
    snprintf(link, sizeof link, "%s/save", dir);
    if (lstat(link, &st) == 0) {
        if (S_ISLNK(st.st_mode)) return 1;  /* already linked */
        if (!S_ISDIR(st.st_mode)) {
            rt_log("[saves] %s is not a folder, saves stay where they are", link);
            return 0;
        }
        if (!copy_tree(link, target)) {
            rt_log("[saves] cannot copy %s to %s, saves stay in the copy", link, target);
            return 0;
        }
        if (!rm_tree(link) || symlink(target, link)) {
            mkdir(link, 0755);
            copy_tree(target, link);
            rt_log("[saves] cannot link %s to %s, saves stay in the copy", link, target);
            return 0;
        }
        rt_log("[saves] moved %s to %s and linked it", link, target);
        return 1;
    }
    if (symlink(target, link)) {
        rt_log("[saves] cannot link %s to %s, saves stay in the copy", link, target);
        return 0;
    }
    rt_log("[saves] %s -> %s", link, target);
    return 1;
}

/* Wine on macOS: on PATH, or in the application bundles the WineHQ casks install. */
static int wine_path(char *out, size_t n) {
    if (in_path("wine", out, n) || in_path("wine64", out, n) || in_path("wine-stable", out, n)) return 1;
#ifdef __APPLE__
    static const char *const apps[] = {"Wine Stable.app", "Wine Devel.app", "Wine Staging.app"};
    const char *home = getenv("HOME");
    for (int where = 0; where < 2; where++) {
        char root[700], p[1200];
        if (where == 0) snprintf(root, sizeof root, "/Applications");
        else if (home && *home) snprintf(root, sizeof root, "%s/Applications", home);
        else continue;
        for (size_t a = 0; a < sizeof apps / sizeof *apps; a++)
            for (int w = 0; w < 2; w++) {
                snprintf(p, sizeof p, "%s/%s/Contents/Resources/wine/bin/%s", root, apps[a], w ? "wine64" : "wine");
                if (is_file(p) && access(p, X_OK) == 0) {
                    snprintf(out, n, "%s", p);
                    return 1;
                }
            }
    }
#endif
    out[0] = 0;
    return 0;
}

/* Starts the copy's own executable with Wine. wait=0 detaches, wait=1 returns its exit code (-1 on failure). */
static int start_wine(const char *dir, int wait, char *exe, size_t exen) {
    char name[260], wine[1024];
    if (!dir || !*dir || !find_in(dir, "SILENT HILL 4.exe", name, sizeof name)) return wait ? -1 : 0;
    if (g_data_dir[0]) redirect_saves_posix(dir, g_data_dir);
    snprintf(exe, exen, "%s/%s", dir, name);
    if (!wine_path(wine, sizeof wine)) {
        rt_log("launcher: Wine is not installed (wine, wine64 or Wine.app), cannot start the copy's own %s", exe);
        return wait ? -1 : 0;
    }
    rt_log("launcher: starting the copy's own %s with %s", exe, wine);
    pid_t p = fork();
    if (p < 0) return wait ? -1 : 0;
    if (p == 0) {
        if (chdir(dir)) _exit(127);
        char *argv[] = {wine, exe, NULL};
        execve(wine, argv, environ);
        _exit(127);
    }
    if (!wait) return 1;
    int st = 0;
    while (waitpid(p, &st, 0) < 0 && errno == EINTR) {}
    if (WIFEXITED(st)) return WEXITSTATUS(st);
    return -1;
}

int sh4_start_original(const char *dir) {
    char exe[900];
    return start_wine(dir, 0, exe, sizeof exe);
}

int sh4_run_original(const char *dir) {
    char exe[900];
    return start_wine(dir, 1, exe, sizeof exe);
}

static int posix_pcsx2(char *out, size_t n) {
    return in_path("pcsx2-qt", out, n) || in_path("pcsx2", out, n);
}

int sh4_pcsx2_found(void) {
    char exe[1024];
    return posix_pcsx2(exe, sizeof exe);
}

int sh4_open_ps2(const char *path) {
    char exe[1024];
    if (!posix_pcsx2(exe, sizeof exe)) return 0;
    pid_t p = fork();
    if (p < 0) return 0;
    if (p == 0) {
        char *argv[] = {exe, (char *)path, NULL};
        execve(exe, argv, environ);
        _exit(127);
    }
    rt_log("launcher: opened the PlayStation 2 disc in %s", exe);
    return 1;
}

int sh4_open_folder(const char *path) {
    char exe[1024];
#ifdef __APPLE__
    const char *tool = "open";
#else
    const char *tool = "xdg-open";
#endif
    if (!path || !*path || !in_path(tool, exe, sizeof exe)) return 0;
    pid_t p = fork();
    if (p < 0) return 0;
    if (p == 0) {
        char *argv[] = {exe, (char *)path, NULL};
        execve(exe, argv, child_env());
        _exit(127);
    }
    return 1;
}
#endif

/* ---- the shell's dialogs ---- */

#ifdef _WIN32
static void wide_from(const char *in, wchar_t *out, size_t n) { MultiByteToWideChar(CP_UTF8, 0, in, -1, out, (int)n); }
static void narrow_from(const wchar_t *in, char *out, size_t n) { WideCharToMultiByte(CP_UTF8, 0, in, -1, out, (int)n, NULL, NULL); }

int sh4_pick_folder(const char *start, char *out, size_t n) {
    wchar_t wstart[700], wout[700];
    BROWSEINFOW bi;
    LPITEMIDLIST id;
    int got = 0;
    out[0] = 0;
    CoInitialize(NULL);
    wide_from(start && *start ? start : "", wstart, 700);
    memset(&bi, 0, sizeof bi);
    bi.hwndOwner = NULL;
    bi.pszDisplayName = wout;
    bi.lpszTitle = L"Pick the folder that holds SILENT HILL 4.exe";
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
    bi.lpfn = NULL;
    id = SHBrowseForFolderW(&bi);
    if (id && SHGetPathFromIDListW(id, wout)) {
        narrow_from(wout, out, n);
        got = 1;
    }
    if (id) CoTaskMemFree(id);
    CoUninitialize();
    return got;
}

static int open_dialog(const char *title, const char *filter, char *out, size_t n) {
    OPENFILENAMEA ofn;
    char file[700] = "";
    out[0] = 0;
    memset(&ofn, 0, sizeof ofn);
    ofn.lStructSize = sizeof ofn;
    ofn.lpstrFilter = filter;
    ofn.lpstrFile = file;
    ofn.nMaxFile = sizeof file;
    ofn.lpstrTitle = title;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (!GetOpenFileNameA(&ofn)) return 0;
    snprintf(out, n, "%s", file);
    return 1;
}

int sh4_pick_game_file(const char *start, char *out, size_t n) {
    (void)start;
    return open_dialog("SILENT HILL 4.exe, or a disc image",
                       "Silent Hill 4 (SILENT HILL 4.exe)\0*.exe\0Disc images (*.iso;*.bin;*.cue)\0*.iso;*.bin;*.cue\0"
                       "All files\0*.*\0\0", out, n);
}

int sh4_pick_game_archive(const char *start, char *out, size_t n) {
    (void)start;
    return open_dialog("A pre-installed game download (.zip)", "Game downloads (*.zip)\0*.zip\0All files\0*.*\0\0",
                       out, n);
}

int sh4_pick_archive(const char *start, char *out, size_t n) {
    (void)start;
    return open_dialog("A mod archive", "Mod archives (*.zip)\0*.zip\0All files\0*.*\0\0", out, n);
}

int sh4_confirm(const char *title, const char *text) {
    return MessageBoxA(NULL, text, title, MB_ICONQUESTION | MB_YESNO) == IDYES;
}
#endif
