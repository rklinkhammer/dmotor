#!/usr/bin/env python3
"""Host regression for the actual IDF connection-monitor C source.

Pass the generated build/usb_connection_fix/usb_serial_jtag_connection_monitor.c.
Hardware/RTOS calls are stubbed; the source's detector and startup code run intact.
The unpatched pinned SDK source must fail the isolated-miss regression.
"""
import pathlib
import re
import subprocess
import sys
import tempfile

source = pathlib.Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory(prefix='dmotor-usb-test-') as directory:
    root = pathlib.Path(directory)
    for header in re.findall(r'^#include "([^"]+)"', source.read_text(), re.M):
        path = root / header
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text('/* mocked by harness */\n')
    harness = r'''
#include <assert.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#define IRAM_ATTR
#define CONFIG_USJ_NO_AUTO_LS_ON_CONNECTION 0
#define USB_SERIAL_JTAG_LL_PHY_DEPENDS_ON_BBPLL 1
#define USB_SERIAL_JTAG_INTR_SOF 2
#define pdMS_TO_TICKS(ms) (ms)
#define ESP_SYSTEM_INIT_FN(name, ...) int name(void)
static struct { struct { uint32_t sof_frame_index; } fram_num; } USB_SERIAL_JTAG;
static uint32_t raw;
static bool race;
static int consumers;
static uint32_t usb_serial_jtag_ll_get_intraw_mask(void) { return raw; }
static void usb_serial_jtag_ll_clr_intsts_mask(uint32_t mask) {
    (void)mask;
    if (race) {
        USB_SERIAL_JTAG.fram_num.sof_frame_index =
            (USB_SERIAL_JTAG.fram_num.sof_frame_index + 1) & 2047;
    }
    raw = 0;
}
static void rtc_clk_bbpll_add_consumer(void) { ++consumers; }
static void rtc_clk_bbpll_remove_consumer(void) { --consumers; }
static int esp_register_freertos_tick_hook(void (*fn)(void)) { (void)fn; return 0; }
#include "SOURCE"
static void tick(bool frame) {
    raw = frame ? USB_SERIAL_JTAG_INTR_SOF : 0;
    if (frame) USB_SERIAL_JTAG.fram_num.sof_frame_index =
        (USB_SERIAL_JTAG.fram_num.sof_frame_index + 1) & 2047;
    usb_serial_jtag_sof_tick_hook();
}
int main(void) {
    assert(usb_serial_jtag_conn_status_init() == 0);
    assert(usb_serial_jtag_is_connected() && consumers == 1);
    // Repeated isolated missed samples must not accumulate into disconnects.
    for (int i = 0; i < 10000; ++i) {
        tick(false);
        assert(usb_serial_jtag_is_connected());
        tick(true);
        assert(usb_serial_jtag_is_connected());
    }
    // SOF arriving between read and clear: frame progress must preserve connection.
    // More than 2048 samples also exercises frame-counter rollover.
    race = true;
    for (int i = 0; i < 4096; ++i) {
        tick(false);
        assert(usb_serial_jtag_is_connected());
    }
    race = false;
    // Three missing ticks tolerated; fourth stops, without changing threshold.
    for (int i = 0; i < 3; ++i) { tick(false); assert(usb_serial_jtag_is_connected()); }
    tick(false);
    assert(!usb_serial_jtag_is_connected() && consumers == 0);
    for (int i = 0; i < 20; ++i) tick(false);
    assert(consumers == 0);
    tick(true);
    assert(usb_serial_jtag_is_connected() && consumers == 1);
    puts("USB monitor: isolated misses, SOF race/wrap, sustained loss and reconnect PASS");
}
'''.replace('SOURCE', str(source))
    (root / 'test.c').write_text(harness)
    subprocess.run(['cc', '-std=c11', '-Wall', '-Wextra', '-Werror', '-I', str(root), str(root / 'test.c'), '-o', str(root / 'test')], check=True)
    subprocess.run([str(root / 'test')], check=True)
