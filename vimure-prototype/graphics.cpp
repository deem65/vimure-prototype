#include <d3d11.h>
#include <dxgi1_2.h>
#include <wrl/client.h>

#include "vimure-prototype.h"

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")

using Microsoft::WRL::ComPtr;

bool graphics::init() {
	if (!util::log(CreateDXGIFactory1(IID_PPV_ARGS(&factory)), "dxgi factory creation"))
		return false;

	if (!util::log(factory->EnumAdapters1(0, &adapter), "get adapter"))
		return false;

	if (!util::log(adapter->EnumOutputs(0, &output), "get display output"))
		return false;

	if (!util::log(D3D11CreateDevice(adapter.Get(), D3D_DRIVER_TYPE_UNKNOWN, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &device, nullptr, &immediate), "d3d11 device creation"))
		return false;

	if (!util::log(output.As(&output1), "get output1 as output"))
		return false;

	if (!util::log(output1->DuplicateOutput(device.Get(), &duplication), "dulplicate output1"))
		return false;

	return true;
}

bool graphics::acquire_next() {
	DXGI_OUTDUPL_FRAME_INFO frame_info{};

	D3D11_TEXTURE2D_DESC acquired_desc{};
	D3D11_TEXTURE2D_DESC copied_desc;

	if (!util::log(duplication->AcquireNextFrame(timeout_ms, &frame_info, &acquired_rsc), "acquire next frame"))
		return false;

	if (!util::log(acquired_rsc.As(&acquired_tex), "get texture as resource"))
		return false;

	acquired_tex->GetDesc(&acquired_desc);
	copied_desc = acquired_desc;

	copied_desc.Usage = D3D11_USAGE_DEFAULT;
	copied_desc.CPUAccessFlags = 0;
	copied_desc.MiscFlags = 0;

	if (!util::log(device->CreateTexture2D(&copied_desc, nullptr, &copied_tex), "created copied_tex"))
		return false;

	// copy

	// release frame if any stage fails

	return true;
}

bool graphics::tape() {
	return false; // unimplemenetd
}