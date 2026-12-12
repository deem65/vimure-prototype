#include <iostream>
#include <stdexcept>
#include <windows.h>
#include "prot2.hh"

int main() try {
	v_hotkeys   hotkeys{};
	v_com       com{ COINIT_MULTITHREADED };
	v_settings  settings{};
	v_graphics  graphics{};
	v_media     media{ settings };
	v_interface api{ &graphics, &media };
	v_lua       lua{ &settings, &api };

	while (auto hk = hotkeys.wait()) {
		switch (hk.value()) {
		case hk_init:  
			api.init();  
			break;
		case hk_start: 
			api.start(); 
			break;
		case hk_stop:  
			api.stop();  
			break;
		}
	}

} catch (const std::exception& e) {
	std::cerr << e.what() << std::endl;
	return 1;
}
