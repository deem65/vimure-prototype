#include <d3d11.h>
#include <dxgi1_2.h>
#include <wrl/client.h>

#include "vimure-prototype.h"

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
		this->duplication = &duplication;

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

	if (!util::log(D3D11CreateDevice(adapter.Get(), D3D_DRIVER_TYPE_UNKNOWN, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &device, nullptr, &immediate), "d3d11 device creation"))
		return false;

	if (!util::log(output.As(&output1), "get output1 as output"))
		return false;

    if (!util::log(output->GetDesc(&output_desc), "get output desc"))
        return false;

    init_src_desc();

	if (!util::log(output1->DuplicateOutput(device.Get(), &duplication), "dulplicate output1"))
		return false;

    if (!util::log(device.As(&video_device), "get video device as device"))
        return false;

    if (!util::log(immediate.As(&video_context), "get video context as context"))
        return false;

    if (!util::log(conv_init(), "INIT: converter"))
        return false;
    
	return true;
}

bool VGraphics::next() {
	VDuplicationWrapper dup{duplication, acquired_rsc, timeout_ms};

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

    D3D11_VIDEO_PROCESSOR_INPUT_VIEW_DESC input_desc{};
    input_desc.ViewDimension = D3D11_VPIV_DIMENSION_TEXTURE2D;

    ComPtr<ID3D11VideoProcessorInputView> input_view;

    if (video_device->CreateVideoProcessorInputView(copied_tex.Get(), vp_enum.Get(), &input_desc, &input_view) < 0)
        return false;

    D3D11_VIDEO_PROCESSOR_STREAM stream{};
    stream.Enable = TRUE;
    stream.pInputSurface = input_view.Get();

    if (!util::log(video_context->VideoProcessorBlt(video_processor.Get(), nv12_view.Get(), output_frame_index++, 1, &stream), "bgra to nv12 conversion"))
        return false;

    return true;
}

bool VGraphics::tape() {
	return false; // unimplemenetd
}

bool VGraphics::conv_init()
{
    D3D11_VIDEO_PROCESSOR_CONTENT_DESC content{};
    init_content_desc(content);

    if (!util::log(video_device->CreateVideoProcessorEnumerator(&content, &vp_enum), "create video processor enumerator"))
        return false;

    UINT input_flags{};
    UINT output_flags{};

    if (!util::log(vp_enum->CheckVideoProcessorFormat(src.Format, &input_flags), "check BGRA support"))
        return false;

    if (!util::log(vp_enum->CheckVideoProcessorFormat(DXGI_FORMAT_NV12, &output_flags), "check NV12 support"))
        return false;

    if (!(input_flags & D3D11_VIDEO_PROCESSOR_FORMAT_SUPPORT_INPUT) ||
        !(output_flags & D3D11_VIDEO_PROCESSOR_FORMAT_SUPPORT_OUTPUT))
        return false;

    D3D11_VIDEO_PROCESSOR_CAPS caps{};

    if (!util::log(vp_enum->GetVideoProcessorCaps(&caps), "get video processor capabilities"))
        return false;

    if (caps.RateConversionCapsCount == 0)
        return false;

    if (!util::log(video_device->CreateVideoProcessor(vp_enum.Get(), 0, &video_processor), "create video processor"))
        return false;

    D3D11_TEXTURE2D_DESC dst{};
    init_dst_desc(dst);

    if (!util::log(device->CreateTexture2D(&dst, nullptr, &nv12_texture), "create NV12 texture"))
        return false;

    D3D11_VIDEO_PROCESSOR_OUTPUT_VIEW_DESC output_desc{};
    output_desc.ViewDimension = D3D11_VPOV_DIMENSION_TEXTURE2D;

    if (!util::log(video_device->CreateVideoProcessorOutputView(nv12_texture.Get(), vp_enum.Get(), &output_desc, &nv12_view), "create NV12 output view"))
        return false;

    video_context->VideoProcessorSetStreamFrameFormat(video_processor.Get(), 0, D3D11_VIDEO_FRAME_FORMAT_PROGRESSIVE);

    RECT rect{ 0, 0, static_cast<LONG>(src.Width), static_cast<LONG>(src.Height) };

    video_context->VideoProcessorSetStreamSourceRect(video_processor.Get(), 0, TRUE, &rect);
    video_context->VideoProcessorSetStreamDestRect(video_processor.Get(), 0, TRUE, &rect);
    video_context->VideoProcessorSetOutputTargetRect(video_processor.Get(), TRUE, &rect);
    video_context->VideoProcessorSetStreamAutoProcessingMode(video_processor.Get(), 0, FALSE);

    return true;
}

void VGraphics::init_dst_desc(D3D11_TEXTURE2D_DESC& dst)
{
    dst.Width = src.Width;
    dst.Height = src.Height;
    dst.MipLevels = 1;
    dst.ArraySize = 1;
    dst.Format = DXGI_FORMAT_NV12;
    dst.SampleDesc.Count = 1;
    dst.Usage = D3D11_USAGE_DEFAULT;
    dst.BindFlags = D3D11_BIND_RENDER_TARGET;
}

void VGraphics::init_content_desc(D3D11_VIDEO_PROCESSOR_CONTENT_DESC& content)
{
    content.InputFrameFormat = D3D11_VIDEO_FRAME_FORMAT_PROGRESSIVE;
    content.InputFrameRate = { 60, 1 };
    content.InputWidth = src.Width;
    content.InputHeight = src.Height;
    content.OutputFrameRate = { 60, 1 };
    content.OutputWidth = src.Width;
    content.OutputHeight = src.Height;
    content.Usage = D3D11_VIDEO_USAGE_PLAYBACK_NORMAL;
}

void VGraphics::init_src_desc()
{
    RECT rect = output_desc.DesktopCoordinates;

    src.Width = rect.right - rect.left;
    src.Height = rect.bottom - rect.top;
    src.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
}