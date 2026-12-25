/* fn_read() and fn_write() through the real MS-DOS FUJINET.SYS transports, with a
 * fake driver that carries at most FN_MSDOS_IOCTL_MAX_DATA payload bytes each way. */
#include <stdio.h>
#include <string.h>
#include <i86.h>
#include "fn_internal.h"
#include "fn_msdos.h"
#include "fn_platform.h"

#define HANDLE 0x1234

void *fn_test_far_pointer;
static uint8_t stream[2048];    /* what the driver was given by Write */
static uint32_t stream_len;

int int86x(int number, union REGS *in, union REGS *out, struct SREGS *sregs)
{
    fn_msdos_ioctl_nio_call_t *call = fn_test_far_pointer;
    uint16_t i, n;
    uint32_t offset;

    (void)in;
    (void)sregs;
    memcpy(call->signature, FN_MSDOS_IOCTL_SIGNATURE, 4);
    call->nio_status = FN_OK;
    offset = FN_READ_LE32(call->data, 3);
    n = FN_READ_LE16(call->data, 7);

    if (call->nio_command == FN_CMD_READ) {
        if ((uint32_t)n + 12u > call->response_len) {   /* the reply does not fit */
            call->nio_status = FN_ERR_IO;
            call->response_len = 0;
        } else {
            memset(call->data, 0, 12);
            call->data[0] = 1;
            call->data[4] = HANDLE & 0xFF;
            call->data[5] = HANDLE >> 8;
            call->data[6] = (uint8_t)offset;
            call->data[7] = (uint8_t)(offset >> 8);
            call->data[10] = (uint8_t)n;
            call->data[11] = (uint8_t)(n >> 8);
            for (i = 0; i < n; ++i) call->data[12 + i] = (uint8_t)(offset + i);
            call->response_len = (uint16_t)(12 + n);
        }
    } else {                                            /* Write */
        memcpy(stream + offset, call->data + 9, n);
        stream_len = offset + n;
        memset(call->data, 0, 12);
        call->data[0] = 1;
        call->data[10] = (uint8_t)n;
        call->data[11] = (uint8_t)(n >> 8);
        call->response_len = 12;
    }

    out->x.cflag = 0;
    if (number == FN_MSDOS_F5_INT) out->x.ax = 'C';
    return 0;
}

static void open_session(void)
{
    memset(&_fn_sessions[0], 0, sizeof(_fn_sessions[0]));
    _fn_initialized = 1;
    _fn_sessions[0].active = 1;
    _fn_sessions[0].handle = HANDLE;
    _fn_sessions[0].proto_flags = FN_PROTO_FLAG_SEQUENTIAL_READ;
}

static int check(const char *what, uint16_t size, uint8_t result, uint16_t done, int data_ok)
{
    int ok = result == FN_OK && done == size && data_ok;
    printf("  %-5s %4u: %s (result %u, %u bytes)\n", what, (unsigned)size, ok ? "ok" : "FAIL",
           (unsigned)result, (unsigned)done);
    return !ok;
}

int main(void)
{
    static const uint16_t reads[] = { 499, 500, 501, 512, 1024 };
    static const uint16_t writes[] = { 502, 503, 504, 512, 1200 };
    static uint8_t buf[2048];
    uint8_t result, flags;
    uint16_t done, i, j;
    int failed = 0;

    fn_msdos_ioctl_set_drive(3);    /* no-op for INT F5 */
    for (i = 0; i < sizeof(reads) / sizeof(reads[0]); ++i) {
        open_session();
        memset(buf, 0, sizeof(buf));
        done = 0;
        result = fn_read(HANDLE, 0, buf, reads[i], &done, &flags);
        for (j = 0; j < done && buf[j] == (uint8_t)j; ++j) {}
        failed |= check("read", reads[i], result, done, j == done);
    }
    for (i = 0; i < sizeof(writes) / sizeof(writes[0]); ++i) {
        open_session();
        for (j = 0; j < writes[i]; ++j) buf[j] = (uint8_t)(j * 7);
        memset(stream, 0, sizeof(stream));
        stream_len = 0;
        done = 0;
        result = fn_write(HANDLE, 0, buf, writes[i], &done);
        failed |= check("write", writes[i], result, done,
                        stream_len == writes[i] && !memcmp(stream, buf, writes[i]));
    }
    puts(failed ? "MS-DOS transport limit tests FAILED" : "MS-DOS transport limit tests passed");
    return failed;
}
