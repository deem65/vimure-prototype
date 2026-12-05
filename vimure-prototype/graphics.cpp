#include <d3d11.h>
#include <dxgi1_2.h>
#include <wrl/client.h>

#include "vimure-prototype.h"

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")

using Microsoft::WRL::ComPtr;

class frame_t {
public:
	DXGI_OUTDUPL_FRAME_INFO info{};

	D3D11_TEXTURE2D_DESC acquired_desc{};
	D3D11_TEXTURE2D_DESC copied_desc{};

	ComPtr<IDXGIOutputDuplication>* duplication;

	inline bool check() const {
		return util::hr_to_bool(success);
	}

	frame_t(ComPtr<IDXGIOutputDuplication>& duplication, ComPtr<IDXGIResource>& copy, UINT timeout_ms) {
		success = duplication->AcquireNextFrame(timeout_ms, &info, &copy);
		this->duplication = &duplication;

	}
	~frame_t() {
		if (util::hr_to_bool(success))
			(*duplication)->ReleaseFrame();
	}

private: 
	HRESULT success{};
};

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
	frame_t frame{duplication, acquired_rsc, timeout_ms};

	if (!util::log(frame.check(), "acquired frame"))
		return false;

	if (!util::log(acquired_rsc.As(&acquired_tex), "get texture as resource"))
		return false;

	acquired_tex->GetDesc(&frame.acquired_desc);
	frame.copied_desc = frame.acquired_desc;

	frame.copied_desc.Usage = D3D11_USAGE_DEFAULT;
	frame.copied_desc.CPUAccessFlags = 0;
	frame.copied_desc.MiscFlags = 0;

	if (!util::log(device->CreateTexture2D(&frame.copied_desc, nullptr, &copied_tex), "created copied_tex"))
		return false;

	immediate->CopyResource(copied_tex.Get(), acquired_tex.Get());
	util::log(true, "copied texture");

	return true;
}

bool graphics::tape() {
	return false; // unimplemenetd
}