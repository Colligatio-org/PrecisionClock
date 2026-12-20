// SPDX-License-Identifier: GPL-3.0-or-later
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/keysym.h>
#include <X11/extensions/shape.h>
#include <cairo/cairo.h>
#include <cairo/cairo-xlib.h>
#include <pango/pangocairo.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <pthread.h>
#include <time.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <string>
#include <vector>
#include <algorithm>

#define APP_VERSION "v2.1.1"
#define NTP_TIMEOUT_MS 800
#define NTP_TO_UNIX_SEC 2208988800ULL
#define HOTKEY_MOD (ControlMask | Mod1Mask)

struct Config {
    int width = 320;
    int height = 100;
    int winX = 200;
    int winY = 200;
    int is_locked = 1;
    int is_topmost = 1;
    int hour_24 = 1;
    int show_ms = 1;
    int ntp_enabled = 1;
    int time_offset = 0;
    int opacity = 180;
    char color[16] = "#FFFFFF";
    char font[64] = "Monospace";
    char ntp_host[128] = "ntp.ntsc.ac.cn";
    char tz[64] = "Local";
};
static Config g_config;
static volatile unsigned long long g_offsetMs = 0;
static volatile int g_sync_status = 0;
static volatile unsigned g_rtt_ms = 0;
static volatile int g_sync_running = 0;
static char g_config_path[512];

static long long now_ms() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (long long)tv.tv_sec * 1000LL + tv.tv_usec / 1000;
}

static std::string to_lower(const char* s) {
    std::string r = s ? s : "";
    for (char& c : r) if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
    return r;
}

static bool ieq(const char* a, const char* b) { return to_lower(a) == to_lower(b); }

static const char* map_tz(const char* tz) {
    std::string u = to_lower(tz);
    if (u == "est" || u == "edt" || u == "nyc" || u == "newyork" || u == "america/new_york") return "America/New_York";
    if (u == "pst" || u == "pdt" || u == "la" || u == "sf" || u == "losangeles" || u == "america/los_angeles") return "America/Los_Angeles";
    if (u == "cst" || u == "cdt" || u == "chicago" || u == "america/chicago") return "America/Chicago";
    if (u == "mst" || u == "mdt" || u == "denver" || u == "america/denver") return "America/Denver";
    if (u == "gmt" || u == "bst" || u == "london" || u == "uk" || u == "europe/london") return "Europe/London";
    if (u == "cet" || u == "cest" || u == "paris" || u == "berlin" || u == "europe/berlin") return "Europe/Berlin";
    if (u == "eet" || u == "eest" || u == "athens" || u == "europe/athens") return "Europe/Athens";
    if (u == "msk" || u == "moscow" || u == "europe/moscow") return "Europe/Moscow";
    if (u == "jst" || u == "tokyo" || u == "jp" || u == "asia/tokyo") return "Asia/Tokyo";
    if (u == "kst" || u == "seoul" || u == "asia/seoul") return "Asia/Seoul";
    if (u == "cn" || u == "cst_cn" || u == "shanghai" || u == "beijing" || u == "asia/shanghai") return "Asia/Shanghai";
    if (u == "hkt" || u == "hk" || u == "asia/hong_kong") return "Asia/Hong_Kong";
    if (u == "sgt" || u == "sg" || u == "asia/singapore") return "Asia/Singapore";
    if (u == "ist" || u == "india" || u == "asia/kolkata") return "Asia/Kolkata";
    if (u == "aest" || u == "aedt" || u == "sydney" || u == "australia/sydney") return "Australia/Sydney";
    if (u == "nzst" || u == "nzdt" || u == "auckland" || u == "pacific/auckland") return "Pacific/Auckland";
    if (u == "kathmandu" || u == "asia/kathmandu") return "Asia/Kathmandu";
    if (u == "sao_paulo" || u == "america/sao_paulo") return "America/Sao_Paulo";
    if (u == "dubai" || u == "asia/dubai") return "Asia/Dubai";
    if (u == "rome" || u == "europe/rome") return "Europe/Rome";
    if (u == "cairo" || u == "africa/cairo") return "Africa/Cairo";
    if (u == "vancouver" || u == "america/vancouver") return "America/Vancouver";
    if (u == "chatham" || u == "pacific/chatham") return "Pacific/Chatham";
    if (u == "utc" || u == "z" || u == "gmt+0" || u == "gmt-0" || u == "utc+0" || u == "utc-0") return "UTC";
    return tz;
}

static bool tz_exists(const char* zone) {
    if (!zone || !*zone) return false;
    if (strcmp(zone, "UTC") == 0) return true;
    char path[512];
    snprintf(path, sizeof(path), "/usr/share/zoneinfo/%s", zone);
    struct stat st;
    return stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

static void apply_tz_env(const char* zone, struct tm* out, time_t t) {
    const char* old = getenv("TZ");
    std::string saved = old ? old : "";
    if (zone && *zone && strcmp(zone, "Local") != 0) setenv("TZ", zone, 1); else unsetenv("TZ");
    tzset();
    localtime_r(&t, out);
    if (!saved.empty()) setenv("TZ", saved.c_str(), 1); else unsetenv("TZ");
    tzset();
}

static int get_zone_offset_min(const char* zone, time_t t, bool* ok) {
    const char* mapped = map_tz(zone);
    if (!tz_exists(mapped)) { *ok = false; return 0; }
    struct tm lt;
    apply_tz_env(mapped, &lt, t);
    time_t local = timegm(&lt);
    *ok = true;
    return (int)((local - t) / 60);
}

static int get_local_offset_min(time_t t) {
    struct tm lt;
    localtime_r(&t, &lt);
    time_t local = timegm(&lt);
    return (int)((local - t) / 60);
}

static bool parse_gmt_offset(const char* s, int* out_min) {
    std::string u = to_lower(s);
    if (u.rfind("gmt", 0) != 0 && u.rfind("utc", 0) != 0) return false;
    if (u.size() == 3) { *out_min = 0; return true; }
    char sign = u[3];
    if (sign != '+' && sign != '-') return false;
    int h = atoi(u.c_str() + 4);
    *out_min = (sign == '-' ? -1 : 1) * h * 60;
    return true;
}

static bool parse_time_arg(const char* s, int* minutes, bool* is_now) {
    if (ieq(s, "now")) { *is_now = true; *minutes = 0; return true; }
    *is_now = false;
    std::string u = to_lower(s);
    bool pm = u.find("pm") != std::string::npos || u.find("p.m.") != std::string::npos;
    bool am = u.find("am") != std::string::npos || u.find("a.m.") != std::string::npos;
    int h = 0, m = 0;
    if (sscanf(u.c_str(), "%d:%d", &h, &m) < 2) {
        if (sscanf(u.c_str(), "%d", &h) != 1) return false;
        m = 0;
    }
    if (pm && h != 12) h += 12;
    if (am && h == 12) h = 0;
    if (h < 0 || h > 23 || m < 0 || m > 59) return false;
    *minutes = h * 60 + m;
    return true;
}

static const char* HELP_TEXT =
"=== PrecisionClock " APP_VERSION " (Linux) ===\n\n"
"Commands:\n"
"  PrecisionClock --help      Show this help\n"
"  PrecisionClock --version   Show version\n"
"  PrecisionClock --shell     Enter interactive shell\n"
"\n"
"Timezone Conversion:\n"
"  PrecisionClock 3pm EST to PST\n"
"  PrecisionClock now tokyo in london\n"
"  PrecisionClock time EST\n"
"\n"
"Output Modes:\n"
"  PrecisionClock -1          Print current time\n"
"  PrecisionClock -1 --iso    Print ISO 8601\n"
"  PrecisionClock -1 --json   Print JSON\n"
"  PrecisionClock -1 --ts      Print Unix seconds\n"
"  PrecisionClock -1 --ts-ms   Print Unix milliseconds\n"
"\n"
"Options:\n"
"  --ntp-on / --ntp-off       Enable or disable NTP sync\n"
"  --host <host>              Set NTP host\n"
"  --tz <zone>                Display timezone (Local or IANA)\n"
"  --12h / --24h              Hour format\n"
"  --offset <seconds>         Manual offset\n";

static int tz_convert(int argc, char** argv) {
    if (argc < 3) return -1;
    time_t now = time(NULL);
    struct tm nowLocal;
    localtime_r(&now, &nowLocal);
    int localMin = nowLocal.tm_hour * 60 + nowLocal.tm_min;
    int localOff = get_local_offset_min(now);

    if (argc == 3 && ieq(argv[1], "time")) {
        const char* tz = argv[2];
        int off = 0;
        int gmt = 0;
        if (parse_gmt_offset(tz, &gmt)) off = gmt;
        else {
            bool ok = false;
            off = get_zone_offset_min(tz, now, &ok);
            if (!ok) return -1;
        }
        int total = ((localMin - localOff + off) % 1440 + 1440) % 1440;
        printf("%02d:%02d %s\n", total / 60, total % 60, tz);
        fflush(stdout);
        return 0;
    }

    int sep = -1;
    for (int i = 1; i < argc; i++) {
        if (ieq(argv[i], "to") || ieq(argv[i], "in")) { sep = i; break; }
    }
    if (sep == -1 || sep + 1 >= argc) return -1;
    const char* timeStr = argv[1];
    const char* fromTz = NULL;
    const char* toTz = argv[sep + 1];
    if (ieq(argv[2], "from")) { if (sep >= 4) fromTz = argv[3]; }
    else if (ieq(argv[2], "in")) { fromTz = NULL; }
    else { if (sep >= 3) fromTz = argv[2]; }

    int offFrom = localOff;
    if (fromTz) {
        int gmt = 0;
        if (parse_gmt_offset(fromTz, &gmt)) offFrom = gmt;
        else {
            bool ok = false;
            offFrom = get_zone_offset_min(fromTz, now, &ok);
            if (!ok) return -1;
        }
    }
    int offTo = 0;
    {
        int gmt = 0;
        if (parse_gmt_offset(toTz, &gmt)) offTo = gmt;
        else {
            bool ok = false;
            offTo = get_zone_offset_min(toTz, now, &ok);
            if (!ok) return -1;
        }
    }

    int totalMin = 0;
    bool isNow = false;
    if (ieq(timeStr, "now")) {
        isNow = true;
        totalMin = localMin - localOff + offFrom;
    } else {
        if (!parse_time_arg(timeStr, &totalMin, &isNow)) return -1;
    }
    int raw = totalMin - offFrom + offTo;
    int dayShift = 0;
    while (raw < 0) { raw += 1440; dayShift--; }
    while (raw >= 1440) { raw -= 1440; dayShift++; }
    printf("%02d:%02d %s", raw / 60, raw % 60, toTz);
    if (isNow) printf(" (now)");
    if (dayShift == 1) printf(" (+1 day)");
    else if (dayShift == -1) printf(" (-1 day)");
    printf("\n");
    fflush(stdout);
    return 0;
}

struct NtpSource {
    const char* host;
    int ok;
    unsigned long long timeMs;
    unsigned rtt;
    pthread_t th;
    bool started;
};
static NtpSource g_sources[3];

static unsigned long long parse_ntp_ts(const unsigned char* p) {
    unsigned long long sec = ((unsigned long long)p[0] << 24) | ((unsigned long long)p[1] << 16) | ((unsigned long long)p[2] << 8) | p[3];
    unsigned long long fr = ((unsigned long long)p[4] << 24) | ((unsigned long long)p[5] << 16) | ((unsigned long long)p[6] << 8) | p[7];
    return (sec - NTP_TO_UNIX_SEC) * 1000ULL + (fr * 1000ULL) / 4294967296ULL;
}

static void* ntp_query_thread(void* arg) {
    NtpSource* res = (NtpSource*)arg;
    struct addrinfo hints;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_DGRAM;
    struct addrinfo* addr = NULL;
    if (getaddrinfo(res->host, "123", &hints, &addr) != 0) return NULL;
    int sock = socket(addr->ai_family, addr->ai_socktype, addr->ai_protocol);
    if (sock < 0) { freeaddrinfo(addr); return NULL; }
    struct timeval tv;
    tv.tv_sec = 0;
    tv.tv_usec = NTP_TIMEOUT_MS * 1000;
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    unsigned char packet[48];
    memset(packet, 0, sizeof(packet));
    packet[0] = 0x1B;
    long long start = now_ms();
    if (sendto(sock, packet, 48, 0, addr->ai_addr, addr->ai_addrlen) >= 0) {
        if (recvfrom(sock, packet, 48, 0, NULL, NULL) >= 48) {
            res->rtt = (unsigned)(now_ms() - start);
            res->timeMs = parse_ntp_ts(packet + 32);
            res->ok = 1;
        }
    }
    close(sock);
    freeaddrinfo(addr);
    return NULL;
}

static void* ntp_worker(void*) {
    g_sync_running = 1;
    if (!g_config.ntp_enabled) {
        g_offsetMs = 0;
        g_sync_status = 0;
        g_sync_running = 0;
        return NULL;
    }
    g_sources[0].host = g_config.ntp_host[0] ? g_config.ntp_host : "ntp.ntsc.ac.cn";
    g_sources[1].host = "time.cloudflare.com";
    g_sources[2].host = "time.google.com";
    for (int i = 0; i < 3; i++) {
        g_sources[i].ok = 0;
        g_sources[i].timeMs = 0;
        g_sources[i].rtt = 0;
        g_sources[i].started = (pthread_create(&g_sources[i].th, NULL, ntp_query_thread, &g_sources[i]) == 0);
    }
    for (int i = 0; i < 3; i++) {
        if (g_sources[i].started) pthread_join(g_sources[i].th, NULL);
    }
    unsigned long long times[3];
    unsigned rtts[3];
    int count = 0;
    for (int i = 0; i < 3; i++) {
        if (g_sources[i].ok) {
            times[count] = g_sources[i].timeMs;
            rtts[count] = g_sources[i].rtt;
            count++;
        }
    }
    if (count == 0) {
        g_sync_status = 0;
    } else if (count == 1) {
        g_offsetMs = (long long)(times[0] - (unsigned long long)now_ms());
        g_rtt_ms = rtts[0];
        g_sync_status = 1;
    } else {
        for (int i = 0; i < count - 1; i++) {
            for (int j = i + 1; j < count; j++) {
                if (times[i] > times[j]) {
                    std::swap(times[i], times[j]);
                    std::swap(rtts[i], rtts[j]);
                }
            }
        }
        unsigned long long maxDiff = times[count - 1] - times[0];
        if (maxDiff > 50ULL) {
            g_sync_status = 2;
        } else {
            g_offsetMs = (long long)(times[count / 2] - (unsigned long long)now_ms());
            g_rtt_ms = rtts[0];
            g_sync_status = 3;
        }
    }
    g_sync_running = 0;
    return NULL;
}

static void start_ntp_sync(bool detached) {
    pthread_t th;
    if (pthread_create(&th, NULL, ntp_worker, NULL) == 0) {
        if (detached) pthread_detach(th);
        else pthread_detach(th);
    }
}

static bool valid_tz_value(const char* tz) {
    if (!tz || !*tz || strcmp(tz, "Local") == 0) return true;
    int gmt = 0;
    if (parse_gmt_offset(tz, &gmt)) return true;
    const char* m = map_tz(tz);
    return tz_exists(m);
}

static void get_config_tm(time_t sec, struct tm* out) {
    if (!g_config.tz[0] || strcmp(g_config.tz, "Local") == 0) {
        localtime_r(&sec, out);
        return;
    }
    int gmt = 0;
    if (parse_gmt_offset(g_config.tz, &gmt)) {
        time_t shifted = sec + (time_t)gmt * 60;
        gmtime_r(&shifted, out);
        return;
    }
    apply_tz_env(map_tz(g_config.tz), out, sec);
}

static void format_now_output(const struct tm* st, int ms, bool use24, bool showMs, int mode,
                              unsigned long long ts, char* out, size_t outSize) {
    if (mode == 3) {
        snprintf(out, outSize, "{\n  \"time\": \"%04d-%02d-%02d %02d:%02d:%02d.%03d\",\n  \"timestamp\": %llu,\n  \"tz\": \"%s\"\n}\n",
                 st->tm_year + 1900, st->tm_mon + 1, st->tm_mday, st->tm_hour, st->tm_min, st->tm_sec, ms,
                 ts, g_config.tz);
    } else if (mode == 6) {
        snprintf(out, outSize, "%04d-%02d-%02dT%02d:%02d:%02d", st->tm_year + 1900, st->tm_mon + 1, st->tm_mday,
                 st->tm_hour, st->tm_min, st->tm_sec);
        if (showMs) snprintf(out + strlen(out), outSize - strlen(out), ".%03d", ms);
        strncat(out, "\n", outSize - strlen(out) - 1);
    } else if (mode == 5) {
        snprintf(out, outSize, "%llu\n", ts / 1000ULL);
    } else if (mode == 4) {
        snprintf(out, outSize, "%llu\n", ts);
    } else {
        bool datePart = (mode == 2);
        if (datePart) snprintf(out, outSize, "%04d-%02d-%02d ", st->tm_year + 1900, st->tm_mon + 1, st->tm_mday);
        size_t len = strlen(out);
        if (!use24) {
            int hr = st->tm_hour % 12;
            if (hr == 0) hr = 12;
            if (showMs) snprintf(out + len, outSize - len, "%02d:%02d:%02d.%03d %s\n", hr, st->tm_min, st->tm_sec, ms, st->tm_hour < 12 ? "AM" : "PM");
            else snprintf(out + len, outSize - len, "%02d:%02d:%02d %s\n", hr, st->tm_min, st->tm_sec, st->tm_hour < 12 ? "AM" : "PM");
        } else {
            if (showMs) snprintf(out + len, outSize - len, "%02d:%02d:%02d.%03d\n", st->tm_hour, st->tm_min, st->tm_sec, ms);
            else snprintf(out + len, outSize - len, "%02d:%02d:%02d\n", st->tm_hour, st->tm_min, st->tm_sec);
        }
    }
}

static int run_shell() {
    char line[512];
    while (1) {
        printf("PrecisionClock> ");
        fflush(stdout);
        if (!fgets(line, sizeof(line), stdin)) break;
        char* p = strchr(line, '\n');
        if (p) *p = 0;
        if (!strcmp(line, "exit") || !strcmp(line, "quit")) break;
        if (!strcmp(line, "help") || !strcmp(line, "--help")) { printf("%s\n", HELP_TEXT); continue; }
        if (!strcmp(line, "version") || !strcmp(line, "--version")) { printf("PrecisionClock %s\n\n", APP_VERSION); continue; }
        printf("Unknown command: %s\n\n", line);
    }
    return 0;
}

static Display* g_dpy = NULL;
static Window g_win = 0;
static Visual* g_visual = NULL;
static int g_depth = 0;
static Colormap g_cmap = 0;
static bool g_dragging = false;
static int g_dragOffX = 0, g_dragOffY = 0;
static KeyCode g_hotkey_code = 0;
static cairo_surface_t* g_surface = NULL;

static void update_input_shape(bool locked) {
    if (!g_dpy || !g_win) return;
    int ev, er, major, minor;
    if (!XShapeQueryExtension(g_dpy, &ev, &er)) return;
    if (locked) {
        XShapeCombineRectangles(g_dpy, g_win, ShapeInput, 0, 0, NULL, 0, ShapeSet, Unsorted);
    } else {
        XRectangle r;
        r.x = 0; r.y = 0;
        r.width = (unsigned short)g_config.width;
        r.height = (unsigned short)g_config.height;
        XShapeCombineRectangles(g_dpy, g_win, ShapeInput, 0, 0, &r, 1, ShapeSet, Unsorted);
    }
    XFlush(g_dpy);
}

static void render_widget() {
    if (!g_dpy || !g_win) return;
    if (!g_surface) g_surface = cairo_xlib_surface_create(g_dpy, g_win, g_visual, g_config.width, g_config.height);
    cairo_t* cr = cairo_create(g_surface);
    cairo_set_operator(cr, CAIRO_OPERATOR_CLEAR);
    cairo_paint(cr);
    cairo_set_operator(cr, CAIRO_OPERATOR_OVER);

    double alpha = g_config.opacity / 255.0;
    if (alpha < 0.05) alpha = 0.05;
    if (alpha > 1.0) alpha = 1.0;
    cairo_set_source_rgba(cr, 15.0 / 255.0, 18.0 / 255.0, 24.0 / 255.0, 0.55 * alpha);
    double radius = 10;
    double w = g_config.width, h = g_config.height;
    cairo_new_sub_path(cr);
    cairo_arc(cr, w - radius, radius, radius, -1.5708, 0);
    cairo_arc(cr, w - radius, h - radius, radius, 0, 1.5708);
    cairo_arc(cr, radius, h - radius, radius, 1.5708, 3.14159);
    cairo_arc(cr, radius, radius, radius, 3.14159, 4.71239);
    cairo_close_path(cr);
    cairo_fill(cr);

    if (!g_config.is_locked) {
        cairo_set_source_rgba(cr, 201.0 / 255.0, 162.0 / 255.0, 39.0 / 255.0, 0.9);
        cairo_set_line_width(cr, 2.0);
        cairo_rectangle(cr, 1, 1, w - 2, h - 2);
        cairo_stroke(cr);
    }

    long long msTotal = now_ms() + (long long)g_offsetMs + (long long)g_config.time_offset * 1000LL;
    time_t sec = (time_t)(msTotal / 1000);
    int ms = (int)(msTotal % 1000);
    struct tm tmval;
    get_config_tm(sec, &tmval);

    char timeStr[64];
    if (g_config.hour_24) {
        if (g_config.show_ms) snprintf(timeStr, sizeof(timeStr), "%02d:%02d:%02d.%03d", tmval.tm_hour, tmval.tm_min, tmval.tm_sec, ms);
        else snprintf(timeStr, sizeof(timeStr), "%02d:%02d:%02d", tmval.tm_hour, tmval.tm_min, tmval.tm_sec);
    } else {
        int hr = tmval.tm_hour % 12; if (hr == 0) hr = 12;
        if (g_config.show_ms) snprintf(timeStr, sizeof(timeStr), "%02d:%02d:%02d.%03d %s", hr, tmval.tm_min, tmval.tm_sec, ms, tmval.tm_hour < 12 ? "AM" : "PM");
        else snprintf(timeStr, sizeof(timeStr), "%02d:%02d:%02d %s", hr, tmval.tm_min, tmval.tm_sec, tmval.tm_hour < 12 ? "AM" : "PM");
    }

    PangoLayout* layout = pango_cairo_create_layout(cr);
    PangoFontDescription* desc = pango_font_description_from_string(g_config.font);
    double font_px = h * 0.34;
    if (font_px < 22) font_px = 22;
    pango_font_description_set_absolute_size(desc, font_px * PANGO_SCALE);
    pango_layout_set_font_description(layout, desc);
    pango_layout_set_text(layout, timeStr, -1);
    int tw, th;
    pango_layout_get_pixel_size(layout, &tw, &th);
    cairo_set_source_rgb(cr, 1, 1, 1);
    cairo_move_to(cr, (w - tw) / 2.0, (h - th) / 2.0);
    pango_cairo_show_layout(cr, layout);
    pango_font_description_free(desc);
    g_object_unref(layout);
    cairo_destroy(cr);
    cairo_surface_flush(g_surface);
    XFlush(g_dpy);
}

static void save_config_file() {
    FILE* f = fopen(g_config_path, "w");
    if (!f) return;
    fprintf(f, "width=%d\nheight=%d\nwinX=%d\nwinY=%d\nis_locked=%d\nis_topmost=%d\nhour_24=%d\nshow_ms=%d\nntp_enabled=%d\ntime_offset=%d\nopacity=%d\ncolor=%s\nfont=%s\nntp_host=%s\ntz=%s\n",
            g_config.width, g_config.height, g_config.winX, g_config.winY, g_config.is_locked, g_config.is_topmost,
            g_config.hour_24, g_config.show_ms, g_config.ntp_enabled, g_config.time_offset, g_config.opacity,
            g_config.color, g_config.font, g_config.ntp_host, g_config.tz);
    fclose(f);
}

static void load_config_file() {
    const char* home = getenv("HOME");
    if (!home) home = ".";
    snprintf(g_config_path, sizeof(g_config_path), "%s/.precisionclock.ini", home);
    FILE* f = fopen(g_config_path, "r");
    if (!f) return;
    char line[512];
    while (fgets(line, sizeof(line), f)) {
        char key[64], val[448];
        if (sscanf(line, "%63[^=]=%447[^\r\n]", key, val) != 2) continue;
        if (!strcmp(key, "width")) g_config.width = atoi(val);
        else if (!strcmp(key, "height")) g_config.height = atoi(val);
        else if (!strcmp(key, "winX")) g_config.winX = atoi(val);
        else if (!strcmp(key, "winY")) g_config.winY = atoi(val);
        else if (!strcmp(key, "is_locked")) g_config.is_locked = atoi(val);
        else if (!strcmp(key, "is_topmost")) g_config.is_topmost = atoi(val);
        else if (!strcmp(key, "hour_24")) g_config.hour_24 = atoi(val);
        else if (!strcmp(key, "show_ms")) g_config.show_ms = atoi(val);
        else if (!strcmp(key, "ntp_enabled")) g_config.ntp_enabled = atoi(val);
        else if (!strcmp(key, "time_offset")) g_config.time_offset = atoi(val);
        else if (!strcmp(key, "opacity")) g_config.opacity = atoi(val);
        else if (!strcmp(key, "color")) strncpy(g_config.color, val, sizeof(g_config.color) - 1);
        else if (!strcmp(key, "font")) strncpy(g_config.font, val, sizeof(g_config.font) - 1);
        else if (!strcmp(key, "ntp_host")) strncpy(g_config.ntp_host, val, sizeof(g_config.ntp_host) - 1);
        else if (!strcmp(key, "tz")) strncpy(g_config.tz, val, sizeof(g_config.tz) - 1);
    }
    fclose(f);
    if (g_config.width < 100) g_config.width = 320;
    if (g_config.height < 50) g_config.height = 100;
    if (g_config.opacity < 20) g_config.opacity = 20;
    if (g_config.opacity > 255) g_config.opacity = 255;
}

static int run_widget() {
    g_dpy = XOpenDisplay(NULL);
    if (!g_dpy) {
        fprintf(stderr, "Failed to open X display.\n");
        return 1;
    }
    int screen = DefaultScreen(g_dpy);
    Window root = RootWindow(g_dpy, screen);
    XVisualInfo vinfo;
    if (XMatchVisualInfo(g_dpy, screen, 32, TrueColor, &vinfo)) {
        g_visual = vinfo.visual;
        g_depth = 32;
        g_cmap = XCreateColormap(g_dpy, root, g_visual, AllocNone);
    } else {
        g_visual = DefaultVisual(g_dpy, screen);
        g_depth = DefaultDepth(g_dpy, screen);
        g_cmap = DefaultColormap(g_dpy, screen);
    }
    XSetWindowAttributes swa;
    memset(&swa, 0, sizeof(swa));
    swa.override_redirect = True;
    swa.background_pixel = 0;
    swa.border_pixel = 0;
    swa.colormap = g_cmap;
    swa.event_mask = ExposureMask | ButtonPressMask | ButtonReleaseMask | PointerMotionMask | StructureNotifyMask;
    unsigned long mask = CWOverrideRedirect | CWBackPixel | CWBorderPixel | CWColormap | CWEventMask;
    g_win = XCreateWindow(g_dpy, root, g_config.winX, g_config.winY, g_config.width, g_config.height, 0, g_depth, InputOutput,
                          g_visual, mask, &swa);
    XStoreName(g_dpy, g_win, "Precision Clock");
    Atom wm_state = XInternAtom(g_dpy, "_NET_WM_STATE", False);
    Atom above = XInternAtom(g_dpy, "_NET_WM_STATE_ABOVE", False);
    if (g_config.is_topmost) XChangeProperty(g_dpy, g_win, wm_state, XA_ATOM, 32, PropModeReplace, (unsigned char*)&above, 1);

    update_input_shape(g_config.is_locked != 0);
    g_hotkey_code = XKeysymToKeycode(g_dpy, XK_m);
    XGrabKey(g_dpy, g_hotkey_code, HOTKEY_MOD, root, True, GrabModeAsync, GrabModeAsync);
    XSelectInput(g_dpy, root, KeyPressMask);

    XMapWindow(g_dpy, g_win);
    XRaiseWindow(g_dpy, g_win);
    g_surface = cairo_xlib_surface_create(g_dpy, g_win, g_visual, g_config.width, g_config.height);
    render_widget();

    if (g_config.ntp_enabled) start_ntp_sync(true);
    int fd = ConnectionNumber(g_dpy);
    double lastRender = 0;
    while (1) {
        fd_set fds;
        FD_ZERO(&fds);
        FD_SET(fd, &fds);
        struct timeval tv;
        tv.tv_sec = 0;
        tv.tv_usec = g_config.show_ms ? 20000 : 200000;
        select(fd + 1, &fds, NULL, NULL, &tv);
        while (XPending(g_dpy)) {
            XEvent ev;
            XNextEvent(g_dpy, &ev);
            if (ev.type == KeyPress && ev.xkey.window == root) {
                if (ev.xkey.keycode == g_hotkey_code && (ev.xkey.state & HOTKEY_MOD) == HOTKEY_MOD) {
                    g_config.is_locked = !g_config.is_locked;
                    update_input_shape(g_config.is_locked != 0);
                    save_config_file();
                    render_widget();
                }
            } else if (ev.type == Expose) {
                render_widget();
            } else if (ev.type == ButtonPress && !g_config.is_locked) {
                if (ev.xbutton.button == Button1) {
                    g_dragging = true;
                    g_dragOffX = ev.xbutton.x_root - g_config.winX;
                    g_dragOffY = ev.xbutton.y_root - g_config.winY;
                    XRaiseWindow(g_dpy, g_win);
                }
            } else if (ev.type == ButtonRelease) {
                if (g_dragging) { g_dragging = false; save_config_file(); }
            } else if (ev.type == MotionNotify && g_dragging && !g_config.is_locked) {
                int nx = ev.xmotion.x_root - g_dragOffX;
                int ny = ev.xmotion.y_root - g_dragOffY;
                XMoveWindow(g_dpy, g_win, nx, ny);
                g_config.winX = nx;
                g_config.winY = ny;
            }
        }
        double now = (double)now_ms() / 1000.0;
        double interval = g_config.show_ms ? 0.02 : 1.0;
        if (now - lastRender >= interval) {
            render_widget();
            lastRender = now;
        }
    }
    return 0;
}

int main(int argc, char** argv) {
    load_config_file();
    bool is_cli = false;
    bool is_shell = false;
    bool req_date = false, req_iso = false, req_ts = false, req_ts_ms = false, req_json = false;

    for (int i = 1; i < argc; i++) {
        const char* a = argv[i];
        if (!strcmp(a, "--help") || !strcmp(a, "-h")) { printf("%s", HELP_TEXT); return 0; }
        if (!strcmp(a, "--version") || !strcmp(a, "-v")) { printf("PrecisionClock %s\n", APP_VERSION); return 0; }
    }
    for (int i = 1; i < argc; i++) {
        const char* a = argv[i];
        if (!strcmp(a, "--shell") || !strcmp(a, "-i") || !strcmp(a, "shell")) is_shell = true;
        else if (!strcmp(a, "--install") || !strcmp(a, "--uninstall")) {
            printf("Not supported on Linux.\n");
            return 1;
        }
        else if (!strcmp(a, "--quit")) {
            printf("No running widget found.\n");
            return 0;
        }
    }
    if (is_shell) return run_shell();

    for (int i = 1; i < argc; i++) {
        const char* a = argv[i];
        if (!strcmp(a, "-1") || !strcmp(a, "--once")) is_cli = true;
        else if (!strcmp(a, "--date")) req_date = true;
        else if (!strcmp(a, "--iso")) req_iso = true;
        else if (!strcmp(a, "--ts")) req_ts = true;
        else if (!strcmp(a, "--ts-ms")) req_ts_ms = true;
        else if (!strcmp(a, "--json")) req_json = true;
        else if (!strcmp(a, "--12h")) g_config.hour_24 = 0;
        else if (!strcmp(a, "--24h")) g_config.hour_24 = 1;
        else if (!strcmp(a, "--ms-on")) g_config.show_ms = 1;
        else if (!strcmp(a, "--ms-off")) g_config.show_ms = 0;
        else if (!strcmp(a, "--ntp-on")) g_config.ntp_enabled = 1;
        else if (!strcmp(a, "--ntp-off")) g_config.ntp_enabled = 0;
        else if (!strcmp(a, "--host") && i + 1 < argc) { strncpy(g_config.ntp_host, argv[++i], sizeof(g_config.ntp_host) - 1); }
        else if (!strcmp(a, "--offset") && i + 1 < argc) { g_config.time_offset = atoi(argv[++i]); }
        else if (!strcmp(a, "--tz") && i + 1 < argc) { strncpy(g_config.tz, argv[++i], sizeof(g_config.tz) - 1); }
        else if (!strcmp(a, "--opacity") && i + 1 < argc) { g_config.opacity = atoi(argv[++i]); if (g_config.opacity < 20) g_config.opacity = 20; if (g_config.opacity > 255) g_config.opacity = 255; }
        else if (!strcmp(a, "--color") && i + 1 < argc) { strncpy(g_config.color, argv[++i], sizeof(g_config.color) - 1); }
        else if (!strcmp(a, "--font") && i + 1 < argc) { strncpy(g_config.font, argv[++i], sizeof(g_config.font) - 1); }
        else if (!strcmp(a, "--size") && i + 1 < argc) {
            int w, h;
            if (sscanf(argv[++i], "%dx%d", &w, &h) == 2) { g_config.width = w; g_config.height = h; }
        }
    }

    if (!is_cli && argc >= 3) {
        int rc = tz_convert(argc, argv);
        if (rc == 0) return 0;
        fprintf(stderr, "Timezone conversion failed. Invalid syntax or unknown timezone.\n");
        return 1;
    }

    if (is_cli) {
        if (!valid_tz_value(g_config.tz)) {
            fprintf(stderr, "Unknown timezone: %s\n", g_config.tz);
            return 1;
        }
        if (g_config.ntp_enabled) { start_ntp_sync(true); usleep(500000); }
        long long msTotal = now_ms() + (long long)g_offsetMs + (long long)g_config.time_offset * 1000LL;
        time_t sec = (time_t)(msTotal / 1000);
        int ms = (int)(msTotal % 1000);
        struct tm tmval;
        get_config_tm(sec, &tmval);
        char out[1024] = {0};
        int mode = 0;
        if (req_json) mode = 3;
        else if (req_ts_ms) mode = 4;
        else if (req_ts) mode = 5;
        else if (req_iso) mode = 6;
        else if (req_date) mode = 2;
        format_now_output(&tmval, ms, g_config.hour_24 != 0, g_config.show_ms != 0, mode, (unsigned long long)msTotal, out, sizeof(out));
        fputs(out, stdout);
        return 0;
    }

    if (argc > 1) {
        fprintf(stderr, "Unknown arguments. Use --help for usage.\n");
        return 1;
    }

    return run_widget();
}
