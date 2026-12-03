#include <d3d11.h>
#include <dxgi1_2.h>
#include <wrl/client.h>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")

#include "vimure-prototype.h"
using Microsoft::WRL::ComPtr;

bool graphics::init() {
	ComPtr<IDXGIFactory1> factory;
	if (!util::log(CreateDXGIFactory1(IID_PPV_ARGS(&factory)), "dxgi factory creation"))
		return false;

	ComPtr<IDXGIAdapter1> adapter;
	if (!util::log(factory->EnumAdapters1(0, &adapter), "get adapter"))
		return false;

	ComPtr<IDXGIOutput> output;
	if (!util::log(adapter->EnumOutputs(0, &output), "get display output"))
		return false;

	ComPtr<ID3D11Device> device;
	ComPtr<ID3D11DeviceContext> immediate;
	if (!util::log(D3D11CreateDevice(adapter.Get(), D3D_DRIVER_TYPE_UNKNOWN, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &device, nullptr, &immediate), "d3d11 device creation"))
		return false;

	ComPtr<IDXGIOutput1> output1;
	if (!util::log(output.As(&output1), "get output1 as output"))
		return false;

	ComPtr<IDXGIOutputDuplication> duplication;
	if (!util::log(output1->DuplicateOutput(device.Get(), &duplication), "dulplicate output1"))
		return false;

	return true;
}
