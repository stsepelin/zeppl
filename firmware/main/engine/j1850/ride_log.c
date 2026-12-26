#include "ride_log.h"
#include "ride_log_format.h"

#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/stream_buffer.h"
#include "freertos/task.h"
#include "sd_mount.h"

#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>  // fsync

#if CONFIG_VROD_RIDE_LOG_DUMP
#include "driver/uart_vfs.h"
#include "esp_vfs_common.h"
#endif

static const char *TAG = "ridelog";

// The card mount (LDO + slot-0 attach to esp_hosted's controller) lives in the
// shared storage/sd_mount.c, so the ride log and the SD map share one mount.
#define MOUNT_POINT SD_MOUNT_POINT

// One VPW line worst case is ~150 chars; round up with room for the newline.
#define RL_LINE_MAX 176
// Byte ring from the sniffer and discrete-lane tasks to the flush task. ~10 s of
// dense traffic; whole lines are dropped (counted) rather than truncated when
// it fills, so a stall never corrupts a line.
#define STREAM_SZ 16384
#define CHUNK_SZ  1024
#define SYNC_US   (1000 * 1000)  // fsync + storage-stat cadence: 1 s

typedef enum { CMD_NONE = 0, CMD_START, CMD_STOP } cmd_t;

static volatile ride_log_state_t s_state = RIDE_LOG_UNINIT;
static volatile cmd_t            s_cmd;
static StreamBufferHandle_t      s_stream;
static SemaphoreHandle_t         s_tx_lock;  // a stream buffer allows only one writer
static FILE                     *s_file;

static portMUX_TYPE     s_mux = portMUX_INITIALIZER_UNLOCKED;
static ride_log_stats_t s_stats;  // mirror read by the bench UI, guarded by s_mux

static void set_state(ride_log_state_t st)
{
    portENTER_CRITICAL(&s_mux);
    if (st == RIDE_LOG_RECORDING)
        s_stats.session++;
    s_state       = st;
    s_stats.state = st;
    portEXIT_CRITICAL(&s_mux);
}

// Boot-time durability check: log every persisted ride_NNN.log with its byte
// size so a bench power-off test can be verified from the serial log, without
// pulling the card. Runs once, on the first successful mount.
static void log_existing_sessions(void)
{
    DIR *d = opendir(MOUNT_POINT);
    if (!d)
        return;
    int            count = 0;
    struct dirent *e;
    while ((e = readdir(d)) != NULL) {
        int n = -1;
        if (sscanf(e->d_name, "ride_%d.log", &n) != 1)
            continue;
        char path[48];
        snprintf(path, sizeof(path), MOUNT_POINT "/%s", e->d_name);
        struct stat st;
        long        size = (stat(path, &st) == 0) ? (long)st.st_size : -1;
        ESP_LOGI(TAG, "  session %s: %ld bytes", e->d_name, size);
        count++;
    }
    closedir(d);
    ESP_LOGI(TAG, "existing sessions on card: %d", count);
}

int ride_log_purge(void)
{
    if (s_state == RIDE_LOG_RECORDING || !sd_is_mounted())
        return -1;  // don't delete under an open file, or with no card
    DIR *d = opendir(MOUNT_POINT);
    if (!d)
        return -1;
    int            deleted = 0;
    struct dirent *e;
    while ((e = readdir(d)) != NULL) {
        int n = -1;
        if (sscanf(e->d_name, "ride_%d.log", &n) != 1)
            continue;
        char path[48];
        snprintf(path, sizeof(path), MOUNT_POINT "/%s", e->d_name);
        if (unlink(path) == 0)
            deleted++;
    }
    closedir(d);
    ESP_LOGI(TAG, "purged %d ride log(s)", deleted);
    return deleted;
}

#if CONFIG_VROD_RIDE_LOG_DUMP
// Serial retrieval: print every ride_NNN.log to the console framed by markers,
// so the files can be pulled over UART without removing the card. Silences the
// async ESP_LOG stream and disables CR->CRLF expansion for the duration so the
// bytes between the markers are an exact copy of each file. Reconstructed by
// tools/ride_log_pull.py.
static void ride_log_dump_all(void)
{
    esp_log_level_set("*", ESP_LOG_NONE);
    uart_vfs_dev_port_set_tx_line_endings(CONFIG_ESP_CONSOLE_UART_NUM, ESP_LINE_ENDINGS_LF);

    DIR *d = opendir(MOUNT_POINT);
    if (!d)
        return;
    struct dirent *e;
    while ((e = readdir(d)) != NULL) {
        int n = -1;
        if (sscanf(e->d_name, "ride_%d.log", &n) != 1)
            continue;
        char path[48];
        snprintf(path, sizeof(path), MOUNT_POINT "/%s", e->d_name);
        struct stat st;
        if (stat(path, &st) != 0)
            continue;
        FILE *fp = fopen(path, "rb");
        if (!fp)
            continue;
        printf("\n===RIDELOG BEGIN %s %ld===\n", e->d_name, (long)st.st_size);
        char   buf[1024];
        size_t got;
        while ((got = fread(buf, 1, sizeof(buf), fp)) > 0)
            fwrite(buf, 1, got, stdout);
        fclose(fp);
        printf("\n===RIDELOG END %s===\n", e->d_name);
        fflush(stdout);
    }
    closedir(d);
    printf("\n===RIDELOG DONE===\n");
    fflush(stdout);
}
#endif

static bool mount_card(void)
{
    if (sd_mount() != ESP_OK)
        return false;
    // One-shot boot durability check, on the first successful mount.
    static bool logged;
    if (!logged) {
        log_existing_sessions();
        logged = true;
    }
    return true;
}

// Next free /sdcard/ride_NNN.log index (highest existing + 1, else 0).
static int next_index(void)
{
    DIR *d = opendir(MOUNT_POINT);
    if (!d)
        return 0;
    int            best = -1;
    struct dirent *e;
    while ((e = readdir(d)) != NULL) {
        int n = -1;
        if (sscanf(e->d_name, "ride_%d.log", &n) == 1 && n > best)
            best = n;
    }
    closedir(d);
    return best + 1;
}

static void update_storage_stats(void)
{
    struct statvfs vfs;
    if (statvfs(MOUNT_POINT, &vfs) != 0)
        return;
    uint64_t total = (uint64_t)vfs.f_blocks * vfs.f_frsize;
    uint64_t avail = (uint64_t)vfs.f_bavail * vfs.f_frsize;
    portENTER_CRITICAL(&s_mux);
    s_stats.mb_total = (uint32_t)(total / (1024 * 1024));
    s_stats.mb_used  = (uint32_t)((total - avail) / (1024 * 1024));
    portEXIT_CRITICAL(&s_mux);
}

static void do_start(void)
{
    if (s_state == RIDE_LOG_RECORDING)
        return;
    if (!mount_card()) {
        set_state(RIDE_LOG_NO_CARD);
        return;
    }
    int  idx = next_index();
    char path[48];
    snprintf(path, sizeof(path), MOUNT_POINT "/ride_%03d.log", idx);
    FILE *fp = fopen(path, "w");
    if (!fp) {
        ESP_LOGE(TAG, "open %s failed", path);
        set_state(RIDE_LOG_ERROR);
        return;
    }
    s_file = fp;
    xSemaphoreTake(s_tx_lock, portMAX_DELAY);
    xStreamBufferReset(s_stream);
    xSemaphoreGive(s_tx_lock);
    portENTER_CRITICAL(&s_mux);
    s_stats.frames    = 0;
    s_stats.discretes = 0;
    s_stats.dropped   = 0;
    portEXIT_CRITICAL(&s_mux);

    char   hdr[80];
    int    n = ride_log_format_header((uint32_t)idx, esp_timer_get_time() / 1000, hdr, sizeof(hdr));
    size_t hn = (n > 0 && (size_t)n < sizeof(hdr) - 1) ? (size_t)n : sizeof(hdr) - 1;
    hdr[hn++] = '\n';
    fwrite(hdr, 1, hn, fp);

    update_storage_stats();
    set_state(RIDE_LOG_RECORDING);
    ESP_LOGI(TAG, "recording -> %s", path);
}

static void do_stop(void)
{
    if (s_file) {
        char   chunk[CHUNK_SZ];
        size_t got;
        while ((got = xStreamBufferReceive(s_stream, chunk, sizeof(chunk), 0)) > 0)
            fwrite(chunk, 1, got, s_file);
        fflush(s_file);
        fsync(fileno(s_file));
        fclose(s_file);
        s_file = NULL;
        update_storage_stats();
        ESP_LOGI(TAG, "session closed (%lu frames, %lu dropped)", (unsigned long)s_stats.frames,
                 (unsigned long)s_stats.dropped);
    }
    set_state(sd_is_mounted() ? RIDE_LOG_IDLE : RIDE_LOG_NO_CARD);
}

static void flush_task(void *arg)
{
    (void)arg;
    char    chunk[CHUNK_SZ];
    int64_t last_sync = esp_timer_get_time();

    for (;;) {
        cmd_t c = s_cmd;
        s_cmd   = CMD_NONE;
        if (c == CMD_START)
            do_start();
        else if (c == CMD_STOP)
            do_stop();

        size_t got = xStreamBufferReceive(s_stream, chunk, sizeof(chunk), pdMS_TO_TICKS(200));
        if (got > 0 && s_file) {
            if (fwrite(chunk, 1, got, s_file) != got) {
                ESP_LOGE(TAG, "SD write failed - stopping (card full?)");
                fclose(s_file);
                s_file = NULL;
                set_state(RIDE_LOG_ERROR);
                continue;
            }
        }
        int64_t now = esp_timer_get_time();
        if (s_file && now - last_sync > SYNC_US) {
            fflush(s_file);
            fsync(fileno(s_file));
            update_storage_stats();
            last_sync = now;
        }
    }
}

void ride_log_init(void)
{
    s_stream  = xStreamBufferCreate(STREAM_SZ, 1);
    s_tx_lock = xSemaphoreCreateMutex();
    if (!s_stream || !s_tx_lock) {
        ESP_LOGE(TAG, "stream buffer alloc failed - ride log disabled");
        set_state(RIDE_LOG_ERROR);
        return;
    }
    set_state(mount_card() ? RIDE_LOG_IDLE : RIDE_LOG_NO_CARD);
#if CONFIG_VROD_RIDE_LOG_DUMP
    // Retrieval build: stream the stored logs out the console, then leave the
    // gauge running normally (recording still works if a REC is pressed).
    if (sd_is_mounted())
        ride_log_dump_all();
#endif
    // Low priority: SD writes must yield to the sniffer, producer, and audio.
    // Generous stack — FATFS fopen/fwrite/statvfs/opendir are stack-heavy.
    xTaskCreatePinnedToCore(flush_task, "ridelog", 8192, NULL, 3, NULL, 0);
}

void ride_log_start(void)
{
    s_cmd = CMD_START;
}

void ride_log_stop(void)
{
    s_cmd = CMD_STOP;
}

void ride_log_toggle(void)
{
    s_cmd = (s_state == RIDE_LOG_RECORDING) ? CMD_STOP : CMD_START;
}

// Queue one formatted line of n characters and bump its counter. The space
// check and the send are one step under the lock, so a line is written whole or
// dropped whole even when both producers log at once.
static void enqueue_line(char *line, size_t cap, int n, uint32_t *counter)
{
    if (n <= 0)
        return;
    size_t len  = ((size_t)n < cap - 1) ? (size_t)n : cap - 1;
    line[len++] = '\n';

    xSemaphoreTake(s_tx_lock, portMAX_DELAY);
    bool recording = s_state == RIDE_LOG_RECORDING;
    bool fits      = recording && xStreamBufferSpacesAvailable(s_stream) >= len;
    if (fits)
        xStreamBufferSend(s_stream, line, len, 0);
    xSemaphoreGive(s_tx_lock);

    if (!recording)
        return;
    portENTER_CRITICAL(&s_mux);
    if (fits)
        (*counter)++;
    else
        s_stats.dropped++;
    portEXIT_CRITICAL(&s_mux);
}

void ride_log_frame(const j1850_frame_t *f)
{
    if (s_state != RIDE_LOG_RECORDING)
        return;

    char line[RL_LINE_MAX];
    int  n = ride_log_format_line(f, esp_timer_get_time() / 1000, line, sizeof(line));
    enqueue_line(line, sizeof(line), n, &s_stats.frames);
}

void ride_log_discrete(const char *lane, int gpio, int raw, bool logical)
{
    if (s_state != RIDE_LOG_RECORDING)
        return;

    char line[RL_LINE_MAX];
    int  n = ride_log_format_discrete(lane, gpio, raw, logical, esp_timer_get_time() / 1000, line,
                                      sizeof(line));
    enqueue_line(line, sizeof(line), n, &s_stats.discretes);
}

void ride_log_get_stats(ride_log_stats_t *out)
{
    portENTER_CRITICAL(&s_mux);
    *out = s_stats;
    portEXIT_CRITICAL(&s_mux);
}
