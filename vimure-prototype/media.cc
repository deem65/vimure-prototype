#include <iostream>
#include <windows.h>
#include <mfapi.h>

#include "prot2.hh"

#pragma comment(lib, "mf.lib")
#pragma comment(lib, "mfplat.lib") 
#pragma comment(lib, "mfuuid.lib")
#pragma comment(lib, "uuid.lib")
#pragma comment(lib, "ole32.lib")

bool v_media::init(ID3D11Device* device) {
	if (!mf_init)
		return false;

	if (!util::log(MFCreateMediaType(&input_t), "create input media type"))
		return false;

	if (!util::log(input_t->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video), "assign major media type: video"))
		return false;

	if (!util::log(input_t->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_NV12), "assign sub media type: nv12"))
		return false;

	int h{}, w{};
	if (!util::log(util::res(h, w), "find user resolution"))
		return false;

	if (!util::log(MFSetAttributeSize(input_t.Get(), MF_MT_FRAME_SIZE, w, h), "set frame size"))
		return false;

	if (!util::log(MFSetAttributeRatio(input_t.Get(), MF_MT_FRAME_RATE, s.fps, 1), "set frame rate"))
		return false;

	MFT_REGISTER_TYPE_INFO input{ video, vid_input_format };
	MFT_REGISTER_TYPE_INFO output{ video, vid_output_format };

	IMFActivate** activate{ nullptr };
	UINT32 found{ 0 }; 

	if (!util::log(util::hr_to_bool(MFTEnumEx(encoder_id, enc_flags, &input, &output, &activate, &found)) && found > 0, "find available encoders"))
		return false;

	HRESULT hr = activate[0]->ActivateObject(IID_PPV_ARGS(&encoder));
	for (UINT32 i = 0; i < found; i++)
		activate[i]->Release();
	CoTaskMemFree(activate);

	if (!util::log(hr, "activated encoder and release others found"))
		return false;

	if (!util::log(input_t->SetUINT32(MF_MT_INTERLACE_MODE, 2), "set interlace mode: progressive"))
		return false;

	if (!util::log(MFCreateMediaType(&output_t), "create output media type"))
		return false;

	if (!util::log(output_t->SetUINT32(MF_MT_AVG_BITRATE, s.bitrate), "set bitrate"))
		return false;

	if (!util::log(output_t->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video), "assign major media type: video"))
		return false;

	if (!util::log(output_t->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_H264), "assign sub media type: h264"))
		return false;

	if (!util::log(output_t->SetUINT32(MF_MT_MPEG2_PROFILE, 100), "set h.264 profile: high"))
		return false;

	if (!util::log(output_t->SetUINT32(MF_MT_INTERLACE_MODE, 2), "set interlace mode: progressive"))
		return false;

	if (!util::log(MFSetAttributeSize(output_t.Get(), MF_MT_FRAME_SIZE, w, h), "set frame size"))
		return false;

	if (!util::log(MFSetAttributeRatio(output_t.Get(), MF_MT_FRAME_RATE, s.fps, 1), "set frame rate"))
		return false;

	if (!util::log(encoder->GetAttributes(&attributes), "get endoder attributes"))
		return false;
	
	if (!util::log(attributes->GetUINT32(MF_SA_D3D11_AWARE, &d3d11_aware), "retrieve encoder d3d11 aware"))
		return false;

	if (!util::log(static_cast<bool>(d3d11_aware), "check if d3d11 aware"))
		return false;

	if (!util::log(encoder->SetOutputType(0, output_t.Get(), 0), "set h.264 output type"))
		return false;
	
	UINT32 isAsync = 0;
	if (util::log(attributes->GetUINT32(MF_TRANSFORM_ASYNC, &isAsync), "check if async")) {
		if (isAsync) {
			if (!util::log(attributes->SetUINT32(MF_TRANSFORM_ASYNC_UNLOCK, TRUE), "unlock async encoder"))
				return false;
		}
	}

	if (!util::log(encoder->SetInputType(0, input_t.Get(), 0), "set nv12 output type"))
		return false;

	if (!util::log(MFCreateDXGIDeviceManager(&reset_token, &manager), "create dxgi device manager"))
		return false;

	// reset device associate device with manager. good name.
	if (!util::log(manager->ResetDevice(device, reset_token), "associate device with manager"))
		return false;

	ULONG_PTR p_manager = reinterpret_cast<ULONG_PTR>(manager.Get());
	if (!util::log(encoder->ProcessMessage(MFT_MESSAGE_SET_D3D_MANAGER, p_manager), "give encoder access to dxgi device manager"))
		return false;

	return true;
}

bool v_media::encode(ComPtr<ID3D11Texture2D>& texture) {
	return false;
}
