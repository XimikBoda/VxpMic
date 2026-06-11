#include "vmsys.h"
#include "vmio.h"
#include "vmgraph.h"
#include "vmchset.h"
#include "vmstdlib.h"
#include "vm4res.h"
#include "vmres.h"
#include "vmpromng.h"
#include "vmtimer.h"
#include "string.h"
#include <mic.h>

extern "C" {
#include "fix_fft.h"
}

VMINT		layer_hdl[2];	// layer handle array. 
VMUINT8* layer_buf = 0;

VMINT screen_w = 0;
VMINT screen_h = 0;

void handle_sysevt(VMINT message, VMINT param); // system events 
void handle_keyevt(VMINT event, VMINT keycode); // key events 
void handle_penevt(VMINT event, VMINT x, VMINT y); // pen events

void tick(int tid) {
	VMINT16 buf[256] = {};
	VMINT16 imag[256] = {};
	
	int bytes_read = mic_read((VMUINT8*)buf, 256 * 2, 0);
	if (bytes_read < 256 * 2) return;

	VMINT32 sum = 0;
	for (int i = 0; i < 256; i++) sum += buf[i];
	VMINT16 avg = sum / 256;
	for (int i = 0; i < 256; i++) buf[i] -= avg;

	fix_fft(buf, imag, 8, 0);

	memmove(layer_buf, layer_buf + 2, (screen_w * screen_h - 1) * 2);

	VMUINT16* screen_buf16 = (VMUINT16*)layer_buf;

	for (int y = 0; y < screen_h; y++) {

		int inverted_y = (screen_h - 1) - y;

		int fft_bin = (inverted_y * 128) / screen_h;

		int re = buf[fft_bin] < 0 ? -buf[fft_bin] : buf[fft_bin];
		int im = imag[fft_bin] < 0 ? -imag[fft_bin] : imag[fft_bin];

		int max = re > im ? re : im;
		int min = re < im ? re : im;
		int magnitude = max + (min >> 1);

		int intensity = magnitude << 4;
		if (intensity > 255) intensity = 255;

		VMUINT16 color;
		if (intensity < 30) {
			color = VM_COLOR_BLACK; 
		}
		else if (intensity < 128) {
			color = VM_COLOR_888_TO_565(0, intensity * 2, 0);
		}
		else {
			color = VM_COLOR_888_TO_565(intensity, 255 - intensity, 0);
		}

		screen_buf16[screen_w - 1 + y * screen_w] = color;
	}

	vm_graphic_flush_layer(layer_hdl, 1);
}

void mic_handler(mic_event_t event) {}

void vm_main(void) {
	layer_hdl[0] = -1;
	screen_w = vm_graphic_get_screen_width();
	screen_h = vm_graphic_get_screen_height();

	layer_hdl[0] = vm_graphic_create_layer(0, 0, screen_w, screen_h, -1);
	//layer_hdl[1] = vm_graphic_create_layer(0, 0, screen_w, screen_h, -1);
	layer_buf = vm_graphic_get_layer_buffer(layer_hdl[0]);
	vm_graphic_set_clip(0, 0, screen_w, screen_h);

	vm_graphic_set_font(VM_SMALL_FONT);
	
	vm_reg_sysevt_callback(handle_sysevt);
	vm_reg_keyboard_callback(handle_keyevt);
	vm_reg_pen_callback(handle_penevt);

	mic_init();
	mic_start(MIC_FORMAT_PCM_8K, mic_handler);

	vm_create_timer_ex(1000/30, tick);
}

void handle_sysevt(VMINT message, VMINT param) {
#ifdef		SUPPORT_BG
	switch (message) {
	case VM_MSG_CREATE:
		break;
	case VM_MSG_PAINT:
		layer_hdl[0] = vm_graphic_create_layer(0, 0, screen_w, screen_h, -1);

		layer_buf = vm_graphic_get_layer_buffer(layer_hdl[0]);
		
		vm_graphic_set_clip(0, 0, screen_w, screen_h);
		
		draw_hello();
		break;
	case VM_MSG_HIDE:	
		if( layer_hdl[0] != -1 )
		{
			vm_graphic_delete_layer(layer_hdl[0]);
			layer_hdl[0] = -1;
		}
		break;
	case VM_MSG_QUIT:
		if( layer_hdl[0] != -1 )
		{
			vm_graphic_delete_layer(layer_hdl[0]);
			layer_hdl[0] = -1;
		}
		mic_deinit();
		break;
	}
#else
	switch (message) {
	case VM_MSG_CREATE:
	case VM_MSG_ACTIVE:
		
		break;
		
	case VM_MSG_PAINT:
		break;
		
	case VM_MSG_INACTIVE:
		break;	
	case VM_MSG_QUIT:
		mic_deinit();
		break;	
	}
#endif
}

void handle_keyevt(VMINT event, VMINT keycode) {
}

void handle_penevt(VMINT event, VMINT x, VMINT y) {
}