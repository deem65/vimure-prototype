#include <iostream>
#include <string>	
#include <type_traits>

#include <windows.h>

#include "prot2.hh"

int main() {
	VSettings settings{};
	VFlags flags{};

	util::log(RegisterHotKey(nullptr, hk_stop, MOD_ALT | MOD_NOREPEAT, 'D'), "hotkey-clip registration");
	util::log(RegisterHotKey(nullptr, hk_start, MOD_ALT | MOD_NOREPEAT, 'S'), "hotkey-test registration");
	util::log(RegisterHotKey(nullptr, hk_init, MOD_ALT | MOD_SHIFT | MOD_NOREPEAT, 'A'), "hotkey-init registration");

	VCOM com{ COINIT_MULTITHREADED };
	if (!com.check()) {
		std::cerr << "failed to initialize com. (are you on windows?)\n\n";
		return 1;
	}

	VGraphics graphics{};
	VMedia media{ settings, graphics.copied_tex };
	VInterface api{};

	MSG wmsg{};

	while (true) {
		BOOL res = GetMessageW(&wmsg, nullptr, 0, 0);

		if (res == -1)
			return 1;

		if (res == 0)
			break;

		if (wmsg.message == WM_HOTKEY) {
			switch (wmsg.wParam) {
			case hk_init: 
				util::log(init(&flags, &graphics, &media), "INIT: vimure");
				break;
			case hk_start:
				api.start(&graphics, &media);
				break;
			case hk_stop:
				api.stop();
				break;
			}
		}
	}
}

bool init(VFlags* flags, VGraphics* g, VMedia* m) {
	if (flags->vimure_init)
		return false;

	if (!util::log(g->init(), "INIT: graphics"))
		return false;
	if (!util::log(m->init(g->device.Get()), "INIT: media"))
		return false;

	flags->vimure_init = true;
	return true;
}

void exec(VFlags* flags, VGraphics* g, VMedia* m) {
	if (!flags->vimure_init) {
		std::cerr << "vimure not initialized. call init()\n";
		return;
	}
	VInterface api{};

	api.start(g, m);

	while (flags->vimure_exec) {
		if (!util::log(g->next(), "ABSTRACT: next"))
			break;
		if (!util::log(g->conv(), "ABSTRACT: convert"))
			break;

		m->encode(g->nv12_texture); // unimplemented.. lol
	}

	flags->vimure_exec = false;
}