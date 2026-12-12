#include <d3d11.h>
#include <dxgi1_2.h>
#include <wrl/client.h>

#include "prot2.hh"

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")

using Microsoft::WRL::ComPtr;

class VDuplicationWrapper {
public:
	DXGI_OUTDUPL_FRAME_INFO info{};

	D3D11_TEXTURE2D_DESC acquired_desc{};
	D3D11_TEXTURE2D_DESC copied_desc{};

	ComPtr<IDXGIOutputDuplication>* duplication;

	inline bool check() const {
		return util::hr_to_bool(success);
	}

	VDuplicationWrapper(ComPtr<IDXGIOutputDuplication>& duplication, ComPtr<IDXGIResource>& copy, UINT timeout_ms) {
		success = duplication->AcquireNextFrame(timeout_ms, &info, &copy);

        // com is a terrible terrible terrible api
        this->duplication = std::addressof(duplication);
	}
	~VDuplicationWrapper() {
		if (util::hr_to_bool(success))
			(*duplication)->ReleaseFrame();
	}

private: 
	HRESULT success{};
};

bool VGraphics::init() {
	if (!util::log(CreateDXGIFactory1(IID_PPV_ARGS(&factory)), "dxgi factory creation"))
		return false;

	if (!util::log(factory->EnumAdapters1(0, &adapter), "get adapter"))
		return false;

	if (!util::log(adapter->EnumOutputs(0, &output), "get display output"))
		return false;
    
    int flags = D3D11_CREATE_DEVICE_VIDEO_SUPPORT;
    if (!util::log(D3D11CreateDevice(adapter.Get(), D3D_DRIVER_TYPE_UNKNOWN, nullptr, flags, nullptr, 0, D3D11_SDK_VERSION, &device, nullptr, &immediate), "d3d11 device creation"))
		return false;

	if (!util::log(output.As(&output1), "get output1 as output"))
		return false;

    if (!util::log(output->GetDesc(&output_desc), "get output desc"))
        return false;

	if (!util::log(output1->DuplicateOutput(device.Get(), &duplication), "dulplicate output1"))
		return false;

    if (!util::log(device.As(&video_device), "get video device as device"))
        return false;

    if (!util::log(immediate.As(&video_context), "get video context as context"))
        return false;

    all_desc();
    if (!util::log(conv_init(), "INIT: converter"))
        return false;
    
	return true;
}

bool VGraphics::next() {
    VDuplicationWrapper dup{ duplication, acquired_rsc, timeout_ms };

	if (!util::log(dup.check(), "acquired frame"))
		return false;

	if (!util::log(acquired_rsc.As(&acquired_tex), "get texture as resource"))
		return false;

	acquired_tex->GetDesc(&dup.acquired_desc);
	dup.copied_desc = dup.acquired_desc;

	dup.copied_desc.Usage = D3D11_USAGE_DEFAULT;
	dup.copied_desc.CPUAccessFlags = 0;
	dup.copied_desc.MiscFlags = 0;
    dup.copied_desc.BindFlags = 0;

	if (!util::log(device->CreateTexture2D(&dup.copied_desc, nullptr, &copied_tex), "created copied_tex"))
		return false;

	immediate->CopyResource(copied_tex.Get(), acquired_tex.Get());
	util::log(true, "copied texture");

	return true;
}

bool VGraphics::conv() {
    if (!device || !immediate || !copied_tex)
        return false;

    copied_tex->GetDesc(&src);

    if (src.Format != DXGI_FORMAT_B8G8R8A8_UNORM || src.Width % 2 != 0 || src.Height % 2 != 0)
        return false;

    if (video_device->CreateVideoProcessorInputView(copied_tex.Get(), vp_enum.Get(), &input_desc, &input_view) < 0)
        return false;

    D3D11_VIDEO_PROCESSOR_STREAM stream{};
    stream.Enable = TRUE;
    stream.pInputSurface = input_view.Get();

    if (!util::log(video_context->VideoProcessorBlt(video_processor.Get(), nv12_view.Get(), output_frame_index++, 1, &stream), "bgra to nv12 conversion"))
        return false;

    return true;
}

bool VGraphics::copy(ComPtr<ID3D11Texture2D>& dest) {
    if (!device || !immediate || !nv12_texture)
        return false;

    // expensive
    ComPtr<ID3D11Texture2D> texture;

    if (device->CreateTexture2D(&dst, nullptr, &texture) < 0)
        return false;

    immediate->CopyResource(texture.Get(), nv12_texture.Get());

    dest = std::move(texture);

    return true;
}

bool VGraphics::tape() {
	return false; // unimplemenetd
}

bool VGraphics::conv_init() {
    if (!util::log(video_device->CreateVideoProcessorEnumerator(&vp_content, &vp_enum), "create video processor enumerator"))
        return false;

    if (!util::log(vp_enum->CheckVideoProcessorFormat(src.Format, &vp_input_flags), "check BGRA support"))
        return false;

    if (!util::log(vp_enum->CheckVideoProcessorFormat(DXGI_FORMAT_NV12, &vp_output_flags), "check NV12 support"))
        return false;

    bool vp_support = (vp_input_flags & 1) && (vp_output_flags & 2);
    if (!util::log(vp_support, "verified support"))
        return false;

    if (!util::log(vp_enum->GetVideoProcessorCaps(&vp_caps), "get video processor capabilities"))
        return false;

    bool vp_capable = !(vp_caps.RateConversionCapsCount == 0);
    if (!util::log(vp_capable, "verify vp capabilities"))
        return false;

    if (!util::log(video_device->CreateVideoProcessor(vp_enum.Get(), 0, &video_processor), "create video processor"))
        return false;

    if (!util::log(device->CreateTexture2D(&dst, nullptr, &nv12_texture), "create NV12 texture"))
        return false;

    if (!util::log(video_device->CreateVideoProcessorOutputView(nv12_texture.Get(), vp_enum.Get(), &vp_output_desc, &nv12_view), "create NV12 output view"))
        return false;

    RECT rect{ 0, 0, static_cast<LONG>(src.Width), static_cast<LONG>(src.Height) };
    video_context->VideoProcessorSetStreamFrameFormat(video_processor.Get(), 0, D3D11_VIDEO_FRAME_FORMAT_PROGRESSIVE);
    video_context->VideoProcessorSetStreamSourceRect(video_processor.Get(), 0, TRUE, &rect);
    video_context->VideoProcessorSetStreamDestRect(video_processor.Get(), 0, TRUE, &rect);
    video_context->VideoProcessorSetOutputTargetRect(video_processor.Get(), TRUE, &rect);
    video_context->VideoProcessorSetStreamAutoProcessingMode(video_processor.Get(), 0, FALSE);

    return true;
}

void VGraphics::all_desc() {
    src.Width = output_desc.DesktopCoordinates.right - output_desc.DesktopCoordinates.left;
    src.Height = output_desc.DesktopCoordinates.bottom - output_desc.DesktopCoordinates.top;
    src.Format = DXGI_FORMAT_B8G8R8A8_UNORM;

    dst.Width = src.Width;
    dst.Height = src.Height;
    dst.MipLevels = 1;
    dst.ArraySize = 1;
    dst.Format = DXGI_FORMAT_NV12;
    dst.SampleDesc.Count = 1;
    dst.Usage = D3D11_USAGE_DEFAULT;
    dst.BindFlags = D3D11_BIND_RENDER_TARGET;

    vp_output_desc.ViewDimension = D3D11_VPOV_DIMENSION_TEXTURE2D;
    vp_output_desc.Texture2D.MipSlice = 0;

    vp_content.InputFrameFormat = D3D11_VIDEO_FRAME_FORMAT_PROGRESSIVE;
    vp_content.InputFrameRate = { 60, 1 };
    vp_content.InputWidth = src.Width;
    vp_content.InputHeight = src.Height;
    vp_content.OutputFrameRate = { 60, 1 };
    vp_content.OutputWidth = src.Width;
    vp_content.OutputHeight = src.Height;
    vp_content.Usage = D3D11_VIDEO_USAGE_PLAYBACK_NORMAL;

    input_desc.FourCC = 0;
    input_desc.ViewDimension = D3D11_VPIV_DIMENSION_TEXTURE2D;
    input_desc.Texture2D.MipSlice = 0;
    input_desc.Texture2D.ArraySlice = 0;
}
