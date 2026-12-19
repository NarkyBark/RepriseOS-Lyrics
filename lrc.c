/* SPDX-License-Identifier: GPL-3.0-only */
#include "lrc.h"

#ifdef __arm__
#include "rv_libc.h"
#else
#include <string.h>
#endif

static void copy_str(char *dst, const char *src, size_t cap)
{
    size_t i = 0;

    if (!dst || cap == 0U)
        return;
    if (src) {
        while (src[i] && i + 1U < cap) {
            dst[i] = src[i];
            i++;
        }
    }
    dst[i] = '\0';
}

static size_t append_str(char *dst, size_t at, size_t cap, const char *src)
{
    if (!src || !dst || cap == 0U)
        return at;
    while (*src && at + 1U < cap)
        dst[at++] = *src++;
    dst[at] = '\0';
    return at;
}

static size_t utf8_cp_bytes(uint32_t cp)
{
    if (cp < 0x80U)
        return 1U;
    if (cp < 0x800U)
        return 2U;
    return 3U;
}

static void write_utf8_cp(uint32_t cp, char *out)
{
    if (cp < 0x80U) {
        out[0] = (char)cp;
    } else if (cp < 0x800U) {
        out[0] = (char)(0xC0U | (cp >> 6));
        out[1] = (char)(0x80U | (cp & 0x3FU));
    } else {
        out[0] = (char)(0xE0U | (cp >> 12));
        out[1] = (char)(0x80U | ((cp >> 6) & 0x3FU));
        out[2] = (char)(0x80U | (cp & 0x3FU));
    }
}

static int next_utf8_cp(const uint8_t *s, size_t len, size_t *pos, uint32_t *out_cp)
{
    size_t i = *pos;
    uint8_t b0 = s[i];

    if (b0 < 0x80U) {
        *pos = i + 1U;
        *out_cp = b0;
        return 1;
    }
    if (b0 >= 0xC2U && b0 <= 0xDFU) {
        if (i + 2U <= len && (s[i + 1U] & 0xC0U) == 0x80U) {
            *pos = i + 2U;
            *out_cp = ((uint32_t)(b0 & 0x1FU) << 6) | (uint32_t)(s[i + 1U] & 0x3FU);
            return 1;
        }
    } else if (b0 >= 0xE0U && b0 <= 0xEFU) {
        if (i + 3U <= len && (s[i + 1U] & 0xC0U) == 0x80U &&
            (s[i + 2U] & 0xC0U) == 0x80U) {
            uint32_t cp = ((uint32_t)(b0 & 0x0FU) << 12) |
                          ((uint32_t)(s[i + 1U] & 0x3FU) << 6) |
                          (uint32_t)(s[i + 2U] & 0x3FU);
            if (cp >= 0x800U && (cp < 0xD800U || cp > 0xDFFFU)) {
                *pos = i + 3U;
                *out_cp = cp;
                return 1;
            }
        }
    } else if (b0 >= 0xF0U && b0 <= 0xF4U) {
        if (i + 4U <= len && (s[i + 1U] & 0xC0U) == 0x80U &&
            (s[i + 2U] & 0xC0U) == 0x80U && (s[i + 3U] & 0xC0U) == 0x80U) {
            uint32_t cp = ((uint32_t)(b0 & 0x07U) << 18) |
                          ((uint32_t)(s[i + 1U] & 0x3FU) << 12) |
                          ((uint32_t)(s[i + 2U] & 0x3FU) << 6) |
                          (uint32_t)(s[i + 3U] & 0x3FU);
            if (cp >= 0x10000U && cp <= 0x10FFFFU) {
                *pos = i + 4U;
                *out_cp = cp;
                return 1;
            }
        }
    }

    *pos = i + 1U;
    return 0;
}

static uint32_t compose_nfd(uint32_t base, uint32_t comb)
{
    static const struct {
        uint16_t base;
        uint16_t comb;
        uint16_t precomposed;
    } nfd_map[] = {
        {'A', 0x0300U, 0x00C0U}, {'E', 0x0300U, 0x00C8U}, {'I', 0x0300U, 0x00CCU},
        {'O', 0x0300U, 0x00D2U}, {'U', 0x0300U, 0x00D9U}, {'a', 0x0300U, 0x00E0U},
        {'e', 0x0300U, 0x00E8U}, {'i', 0x0300U, 0x00ECU}, {'o', 0x0300U, 0x00F2U},
        {'u', 0x0300U, 0x00F9U},
        {'A', 0x0301U, 0x00C1U}, {'E', 0x0301U, 0x00C9U}, {'I', 0x0301U, 0x00CDU},
        {'O', 0x0301U, 0x00D3U}, {'U', 0x0301U, 0x00DAU}, {'Y', 0x0301U, 0x00DDU},
        {'a', 0x0301U, 0x00E1U}, {'e', 0x0301U, 0x00E9U}, {'i', 0x0301U, 0x00EDU},
        {'o', 0x0301U, 0x00F3U}, {'u', 0x0301U, 0x00FAU}, {'y', 0x0301U, 0x00FDU},
        {'A', 0x0302U, 0x00C2U}, {'E', 0x0302U, 0x00CAU}, {'I', 0x0302U, 0x00CEU},
        {'O', 0x0302U, 0x00D4U}, {'U', 0x0302U, 0x00DBU}, {'a', 0x0302U, 0x00E2U},
        {'e', 0x0302U, 0x00EAU}, {'i', 0x0302U, 0x00EEU}, {'o', 0x0302U, 0x00F4U},
        {'u', 0x0302U, 0x00FBU},
        {'A', 0x0303U, 0x00C3U}, {'N', 0x0303U, 0x00D1U}, {'O', 0x0303U, 0x00D5U},
        {'a', 0x0303U, 0x00E3U}, {'n', 0x0303U, 0x00F1U}, {'o', 0x0303U, 0x00F5U},
        {'A', 0x0306U, 0x0102U}, {'a', 0x0306U, 0x0103U},
        {0x0418U, 0x0306U, 0x0419U}, {0x0438U, 0x0306U, 0x0439U},
        {'A', 0x0308U, 0x00C4U}, {'E', 0x0308U, 0x00CBU}, {'I', 0x0308U, 0x00CFU},
        {'O', 0x0308U, 0x00D6U}, {'U', 0x0308U, 0x00DCU}, {'Y', 0x0308U, 0x0178U},
        {'a', 0x0308U, 0x00E4U}, {'e', 0x0308U, 0x00EBU}, {'i', 0x0308U, 0x00EFU},
        {'o', 0x0308U, 0x00F6U}, {'u', 0x0308U, 0x00FCU}, {'y', 0x0308U, 0x00FFU},
        {0x0415U, 0x0308U, 0x0401U}, {0x0435U, 0x0308U, 0x0451U},
        {'A', 0x030AU, 0x00C5U}, {'a', 0x030AU, 0x00E5U},
        {'S', 0x0326U, 0x0218U}, {'s', 0x0326U, 0x0219U},
        {'T', 0x0326U, 0x021AU}, {'t', 0x0326U, 0x021BU},
        {'C', 0x0327U, 0x00C7U}, {'c', 0x0327U, 0x00E7U},
        {'S', 0x0327U, 0x015EU}, {'s', 0x0327U, 0x015FU},
        {'T', 0x0327U, 0x0162U}, {'t', 0x0327U, 0x0163U},
    };

    if (base == 0U || comb < 0x0300U || comb > 0x0327U)
        return 0U;
    for (size_t i = 0U; i < sizeof(nfd_map) / sizeof(nfd_map[0]); i++) {
        if (nfd_map[i].base == base && nfd_map[i].comb == comb)
            return nfd_map[i].precomposed;
    }
    return 0U;
}

/* RetailOS UI text decodes BMP UTF-8 without GPOS combining marks and stops on
 * 4-byte sequences, so normalize NFD pairs to NFC and drop BOMs/non-BMP cps. */
size_t lrc_sanitize_utf8(char *dst, size_t dst_cap, const char *src, size_t src_len)
{
    size_t pos = 0U;
    size_t at = 0U;
    size_t prev_at = 0U;
    uint32_t prev_cp = 0U;
    const uint8_t *s = (const uint8_t *)src;

    if (!dst || dst_cap == 0U)
        return 0U;
    if (!s || src_len == 0U) {
        dst[0] = '\0';
        return 0U;
    }

    while (pos < src_len && s[pos] != 0U) {
        uint32_t cp = 0U;
        if (!next_utf8_cp(s, src_len, &pos, &cp)) {
            prev_cp = 0U;
            continue;
        }
        if (cp == 0xFEFFU)
            continue;
        /* RetailOS's UTF-8 decoder returns 0 on 4-byte sequences, truncating lines. */
        if (cp > 0xFFFFU) {
            prev_cp = 0U;
            continue;
        }
        uint32_t composed = compose_nfd(prev_cp, cp);
        if (composed != 0U) {
            size_t need = utf8_cp_bytes(composed);
            if (prev_at + need < dst_cap) {
                write_utf8_cp(composed, dst + prev_at);
                at = prev_at + need;
                prev_cp = composed;
            }
            continue;
        }
        if (cp >= 0x0300U && cp <= 0x036FU) {
            prev_cp = 0U;
            continue;
        }
        size_t need = utf8_cp_bytes(cp);
        if (at + need >= dst_cap)
            break;
        prev_at = at;
        prev_cp = cp;
        write_utf8_cp(cp, dst + at);
        at += need;
    }

    dst[at] = '\0';
    return at;
}

void lrc_state_reset(struct lrc_state *st)
{
    if (!st)
        return;
    st->line_count = 0;
    st->row_count = 0;
    st->current_line = LRC_LINE_NONE;
    st->scroll_offset_px = 0;
    st->target_scroll_offset_px = 0;
    st->manual_scroll_ticks = 0;
    st->has_synced_timestamps = 0;
}

static size_t utf8_char_bytes(const char *s)
{
    uint8_t c = (uint8_t)s[0];
    if (c == 0U)
        return 0U;
    if ((c & 0x80U) == 0U)
        return 1U;
    size_t n = 1U;
    if ((c & 0xE0U) == 0xC0U)
        n = 2U;
    else if ((c & 0xF0U) == 0xE0U)
        n = 3U;
    else if ((c & 0xF8U) == 0xF0U)
        n = 4U;
    for (size_t i = 1U; i < n; i++) {
        if (((uint8_t)s[i] & 0xC0U) != 0x80U)
            return 1U;
    }
    return n;
}

static uint32_t glyph_width_px(const char *s, size_t bytes)
{
    if (bytes > 1U)
        return 12U;
    char c = s[0];
    if (c == ' ')
        return 4U;
    if (c == 'i' || c == 'l' || c == 'I' || c == '!' || c == '.' ||
        c == ',' || c == ':' || c == ';' || c == '\'' || c == '|' ||
        c == 'j' || c == 't' || c == 'f' || c == 'r' || c == '(' || c == ')') {
        return 5U;
    }
    if (c == 'W' || c == 'M' || c == '@' || c == '%' || c == '&')
        return 11U;
    if (c >= 'A' && c <= 'Z')
        return 9U;
    return 8U;
}

uint32_t lrc_build_wrap(struct lrc_state *st, uint32_t max_px)
{
    return lrc_wrap_measured(st, max_px, NULL);
}

uint32_t lrc_wrap_measured(struct lrc_state *st, uint32_t max_px, lrc_measure_fn measure)
{
    if (!st)
        return 0U;
    if (max_px < 40U)
        max_px = 40U;

    st->row_count = 0U;
    for (uint32_t i = 0U; i < st->line_count && st->row_count < LRC_MAX_ROWS; i++) {
        const char *text = st->lines[i].text;
        st->line_first_row[i] = (uint16_t)st->row_count;
        st->line_row_count[i] = 0U;

        if (text[0] == '\0') {
            st->rows[st->row_count++] = (struct lrc_row){
                .line_idx = (uint16_t)i,
                .offset = 0U,
                .len = 0U,
            };
            st->line_row_count[i] = 1U;
            continue;
        }

        size_t pos = 0U;
        while (text[pos] != '\0' && st->row_count < LRC_MAX_ROWS) {
            while (text[pos] == ' ')
                pos++;
            if (text[pos] == '\0')
                break;

            size_t start = pos;
            size_t cur = start;
            size_t last_space_end = 0U;
            size_t last_space_next = 0U;
            uint32_t width_px = 0U;

            while (text[cur] != '\0') {
                size_t cb = utf8_char_bytes(text + cur);
                uint32_t gw = measure ? measure(text, text + cur, cb) : glyph_width_px(text + cur, cb);
                if (width_px + gw > max_px && cur > start)
                    break;
                width_px += gw;
                if (cb == 1U && text[cur] == ' ') {
                    last_space_end = cur;
                    last_space_next = cur + 1U;
                }
                cur += cb;
            }

            size_t seg_end = cur;
            size_t next_pos = cur;
            if (text[cur] != '\0' && last_space_end > start) {
                seg_end = last_space_end;
                next_pos = last_space_next;
                while (seg_end > start && text[seg_end - 1U] == ' ')
                    seg_end--;
            }

            size_t seg_len = seg_end - start;
            if (seg_len > 255U)
                seg_len = 255U;
            st->rows[st->row_count++] = (struct lrc_row){
                .line_idx = (uint16_t)i,
                .offset = (uint8_t)start,
                .len = (uint8_t)seg_len,
            };
            st->line_row_count[i]++;
            pos = next_pos;
        }

        if (st->line_row_count[i] == 0U && st->row_count < LRC_MAX_ROWS) {
            st->rows[st->row_count++] = (struct lrc_row){
                .line_idx = (uint16_t)i,
                .offset = 0U,
                .len = 0U,
            };
            st->line_row_count[i] = 1U;
        }
    }

    return st->row_count;
}

int32_t lrc_scroll_for_line(const struct lrc_state *st, uint32_t line_idx)
{
    if (!st || line_idx == LRC_LINE_NONE || line_idx >= st->line_count)
        return 0;
    uint32_t first = st->line_first_row[line_idx];
    uint32_t cnt = st->line_row_count[line_idx];
    if (cnt == 0U)
        return (int32_t)(line_idx * LRC_LINE_HEIGHT);
    uint32_t mid = first + (cnt - 1U) / 2U;
    return (int32_t)(mid * LRC_LINE_HEIGHT);
}

static const char *parse_timestamp(const char *ptr, uint32_t *out_ms)
{
    if (*ptr != '[')
        return NULL;
    ptr++;
    if (*ptr < '0' || *ptr > '9')
        return NULL;
    uint32_t min = 0;
    while (*ptr >= '0' && *ptr <= '9') {
        if (min <= 100000U)
            min = min * 10U + (uint32_t)(*ptr - '0');
        ptr++;
    }
    if (*ptr != ':')
        return NULL;
    ptr++;
    if (*ptr < '0' || *ptr > '9')
        return NULL;
    uint32_t sec = 0;
    while (*ptr >= '0' && *ptr <= '9') {
        if (sec <= 100000U)
            sec = sec * 10U + (uint32_t)(*ptr - '0');
        ptr++;
    }
    uint32_t frac_ms = 0;
    if (*ptr == '.' || *ptr == ':') {
        ptr++;
        uint32_t frac = 0;
        int digits = 0;
        while (*ptr >= '0' && *ptr <= '9') {
            if (digits < 6)
                frac = frac * 10U + (uint32_t)(*ptr - '0');
            digits++;
            ptr++;
        }
        if (digits == 1) {
            frac_ms = frac * 100U;
        } else if (digits == 2) {
            frac_ms = frac * 10U;
        } else if (digits >= 3) {
            int keep = digits < 6 ? digits : 6;
            while (keep > 3) {
                frac /= 10U;
                keep--;
            }
            frac_ms = frac;
        }
    }
    if (*ptr != ']')
        return NULL;
    *out_ms = (min * 60U + sec) * 1000U + frac_ms;
    return ptr + 1;
}

static int is_offset_tag(const char *s, const char *end)
{
    static const char tag[] = "[offset:";

    if ((size_t)(end - s) <= 8U)
        return 0;
    for (size_t i = 0; i < 8U; i++) {
        char c = s[i];
        if (c >= 'A' && c <= 'Z')
            c = (char)(c + ('a' - 'A'));
        if (c != tag[i])
            return 0;
    }
    return 1;
}

uint32_t lrc_parse(struct lrc_state *st, const char *content, uint32_t length)
{
    if (!st)
        return 0;
    lrc_state_reset(st);
    if (!content || length == 0U)
        return 0;

    int32_t global_offset_ms = 0;
    const char *p = content;
    const char *end = content + length;

    if (length >= 3U && (uint8_t)p[0] == 0xEFU && (uint8_t)p[1] == 0xBBU &&
        (uint8_t)p[2] == 0xBFU) {
        p += 3;
    }

    while (p < end && st->line_count < LRC_MAX_LINES) {
        while (p < end && (*p == ' ' || *p == '\t'))
            p++;
        if (p >= end)
            break;

        const char *line_start = p;
        while (p < end && *p != '\r' && *p != '\n')
            p++;
        const char *line_end = p;
        while (p < end && (*p == '\r' || *p == '\n'))
            p++;

        if (line_end == line_start)
            continue;

        if (is_offset_tag(line_start, line_end)) {
            const char *opt = line_start + 8;
            int32_t sign = 1;
            if (*opt == '+') {
                opt++;
            } else if (*opt == '-') {
                sign = -1;
                opt++;
            }
            int32_t val = 0;
            while (opt < line_end && *opt >= '0' && *opt <= '9') {
                if (val <= 10000000)
                    val = val * 10 + (*opt - '0');
                opt++;
            }
            global_offset_ms = sign * val;
            continue;
        }

        if (line_start[0] == '[' && line_start + 3 < line_end &&
            line_start[1] >= 'a' && line_start[1] <= 'z' &&
            line_start[2] >= 'a' && line_start[2] <= 'z' &&
            line_start[3] == ':') {
            continue;
        }

        uint32_t timestamps[8];
        uint32_t ts_count = 0;
        const char *cur = line_start;

        while (cur < line_end && *cur == '[' && ts_count < 8U) {
            uint32_t ts = 0;
            const char *after = parse_timestamp(cur, &ts);
            if (!after)
                break;
            timestamps[ts_count++] = ts;
            cur = after;
        }

        while (cur < line_end && (*cur == ' ' || *cur == '\t'))
            cur++;
        const char *text_start = cur;
        const char *text_end = line_end;
        while (text_end > text_start &&
               (text_end[-1] == ' ' || text_end[-1] == '\t' ||
                text_end[-1] == '\r' || text_end[-1] == '\n'))
            text_end--;

        size_t text_len = (size_t)(text_end - text_start);

        if (ts_count > 0U) {
            st->has_synced_timestamps = 1;
            for (uint32_t t = 0; t < ts_count && st->line_count < LRC_MAX_LINES; t++) {
                struct lrc_line *line = &st->lines[st->line_count++];
                int64_t adjusted = (int64_t)timestamps[t] + (int64_t)global_offset_ms;
                line->timestamp_ms = adjusted > 0 ? (uint32_t)adjusted : 0U;
                lrc_sanitize_utf8(line->text, LRC_MAX_LINE_LEN, text_start, text_len);
            }
        } else if (text_len > 0U) {
            struct lrc_line *line = &st->lines[st->line_count++];
            line->timestamp_ms = 0U;
            lrc_sanitize_utf8(line->text, LRC_MAX_LINE_LEN, text_start, text_len);
        }
    }

    if (st->has_synced_timestamps && st->line_count > 1U) {
        for (uint32_t i = 1U; i < st->line_count; i++) {
            struct lrc_line key = st->lines[i];
            int j = (int)i - 1;
            while (j >= 0 && st->lines[j].timestamp_ms > key.timestamp_ms) {
                st->lines[j + 1] = st->lines[j];
                j--;
            }
            st->lines[j + 1] = key;
        }
    }

    lrc_build_wrap(st, LRC_WRAP_WIDTH_PX);
    return st->line_count;
}

uint32_t lrc_find_active_line(const struct lrc_line *lines, uint32_t line_count,
                              uint32_t current_ms)
{
    if (!lines || line_count == 0U)
        return LRC_LINE_NONE;
    if (current_ms < lines[0].timestamp_ms)
        return LRC_LINE_NONE;

    uint32_t active = 0U;
    for (uint32_t i = 1U; i < line_count; i++) {
        if (lines[i].timestamp_ms <= current_ms)
            active = i;
        else
            break;
    }
    return active;
}

int lrc_update_playback(struct lrc_state *st, uint32_t current_ms)
{
    if (!st || !st->has_synced_timestamps || st->line_count == 0U)
        return 0;

    uint32_t active = lrc_find_active_line(st->lines, st->line_count, current_ms);
    if (active != st->current_line) {
        st->current_line = active;
        if (st->manual_scroll_ticks == 0U)
            st->target_scroll_offset_px = lrc_scroll_for_line(st, active);
        return 1;
    }
    return 0;
}

void lrc_sanitize_filename(char *dst, const char *src, size_t max_len)
{
    size_t i = 0U;

    if (!dst || max_len == 0U)
        return;
    if (src) {
        while (*src && i + 1U < max_len) {
            char c = *src++;
            if (c == '/' || c == '\\' || c == ':' || c == '*' || c == '?' ||
                c == '"' || c == '<' || c == '>' || c == '|') {
                c = '_';
            }
            dst[i++] = c;
        }
    }
    dst[i] = '\0';
}

size_t lrc_build_candidates(const char *artist, const char *title,
                            char out_paths[4][160])
{
    char clean_artist[64];
    char clean_title[64];
    size_t count = 0U;

    lrc_sanitize_filename(clean_artist, artist, sizeof(clean_artist));
    lrc_sanitize_filename(clean_title, title, sizeof(clean_title));

    if (clean_artist[0] && clean_title[0]) {
        size_t at = 0U;
        copy_str(out_paths[count], "Lyrics\\", 160U);
        at = 7U;
        at = append_str(out_paths[count], at, 160U, clean_artist);
        at = append_str(out_paths[count], at, 160U, " - ");
        at = append_str(out_paths[count], at, 160U, clean_title);
        append_str(out_paths[count], at, 160U, ".lrc");
        count++;
    }

    if (clean_title[0]) {
        size_t at = 0U;
        copy_str(out_paths[count], "Lyrics\\", 160U);
        at = 7U;
        at = append_str(out_paths[count], at, 160U, clean_title);
        append_str(out_paths[count], at, 160U, ".lrc");
        count++;
    }

    if (clean_artist[0] && clean_title[0]) {
        size_t at = 0U;
        out_paths[count][0] = '\0';
        at = append_str(out_paths[count], at, 160U, clean_artist);
        at = append_str(out_paths[count], at, 160U, " - ");
        at = append_str(out_paths[count], at, 160U, clean_title);
        append_str(out_paths[count], at, 160U, ".lrc");
        count++;
    }

    if (clean_title[0]) {
        size_t at = 0U;
        out_paths[count][0] = '\0';
        at = append_str(out_paths[count], at, 160U, clean_title);
        append_str(out_paths[count], at, 160U, ".lrc");
        count++;
    }

    return count;
}

