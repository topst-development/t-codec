/*******************************************************************************

*   Copyright (c) Telechips Inc.
*   TCC Version 1.0

This source code contains confidential information of Telechips.

Any unauthorized use without a written permission of Telechips including not
limited to re-distribution in source or binary form is strictly prohibited.

This source code is provided "AS IS" and nothing contained in this source code
shall constitute any express or implied warranty of any kind, including without
limitation, any warranty of merchantability, fitness for a particular purpose
or non-infringement of any patent, copyright or other third party intellectual
property right.
No warranty is made, express or implied, regarding the information's accuracy,
completeness, or performance.

In no event shall Telechips be liable for any claim, damages or other
liability arising from, out of or in connection with this source code or
the use in the source code.

This source code is provided subject to the terms of a Mutual Non-Disclosure
Agreement between Telechips and Company.
*
*******************************************************************************/


#if defined(TCC_VPU_V3_INCLUDE)
#include "venc_v3.h"
#endif

#include "ver_vpu_v3.h"


bool ver_vpu_v3_create_resource(VE_RESOURCE_T *ptResource, VideoEncoder_Codec_E eCodec)
{
	bool bRet = true;

	venc_info_t info;
	venc_handle_h venc_handle;

	char str_env_log_level[] = "ENV_VENC_TEST_LOG_LEVEL";
	char* strLogLevel = getenv(str_env_log_level);

	if (strLogLevel != NULL) {
		unsigned int loglevel = 0U;
		loglevel = atoi(strLogLevel);
		VER_MSG("[%s:%d] enc log level:%d, strLogLevel:%s\n", __FUNCTION__, __LINE__, loglevel, strLogLevel);
		venc_set_log_level(loglevel);
	}

	venc_handle = venc_alloc_instance(&info);
	if (venc_handle != NULL) {
		ptResource->ptResourceContext = venc_handle;
		bRet = true;
	} else {
		bRet = false;
	}

	return bRet;
}

void ver_vpu_v3_destory_resource(VE_RESOURCE_T *ptResource)
{
	if (ptResource != NULL) {
		venc_handle_h venc_handle;
		VER_CAST(venc_handle, ptResource->ptResourceContext);

		venc_release_instance(venc_handle);
	}
}

int ver_vpu_v3_init_resource(VE_RESOURCE_T *ptResource, const VideoEncoder_InitConfig_T *ptInit)
{
	int ret = -1;

	if ((ptResource != NULL) && (ptInit != NULL)) {
		if (ptResource->eType == VE_TYPE_VPU_V3) {
			enum venc_codec_id venc_codec = VENC_CODEC_NONE;
			venc_handle_h venc_handle;
			venc_init_t init_info;

			VER_CAST(venc_handle, ptResource->ptResourceContext);

			memset(&init_info, 0x00, sizeof(venc_init_t));

			switch(ptResource->eCodec) {
				case VideoEncoder_Codec_H264:
					venc_codec = VENC_CODEC_H264;
				break;

				case VideoEncoder_Codec_H265:
					venc_codec = VENC_CODEC_HEVC;
				break;

				case VideoEncoder_Codec_JPEG:
					venc_codec = VENC_CODEC_MJPG;
				break;

				default:
					venc_codec = VENC_CODEC_NONE;
				break;
			}

			init_info.codec = venc_codec;
			init_info.source_format = VENC_SOURCE_YUV420P;
			init_info.pic_width = ptInit->iImageWidth;
			init_info.pic_height = ptInit->iImageHeight;
			init_info.framerate = ptInit->iFrameRate;
			init_info.bitrateKbps = ptInit->iBitRate / 1024;
			init_info.key_interval = ptInit->iKeyFrameInterval;

			init_info.slice_mode = ptInit->iSliceMode;
			init_info.slice_size_mode = ptInit->iSliceSizeUnit;
			init_info.slice_size = ptInit->iSliceSize;

			ret = venc_init(venc_handle, &init_info);
		}
	}

	return ret;
}

void ver_vpu_v3_deinit_resource(VE_RESOURCE_T *ptResource)
{
	if (ptResource != NULL) {
		if (ptResource->eType == VE_TYPE_VPU_V3) {
			venc_handle_h venc_handle;
			VER_CAST(venc_handle, ptResource->ptResourceContext);

			(void)venc_close(venc_handle);
		}
	}
}

int ver_vpu_v3_set_seq_header(VE_RESOURCE_T *ptResource, VideoEncoder_Set_Header_Result_T *ptHeader)
{
	int ret = -1;

	if (ptResource != NULL) {
		if (ptResource->eType == VE_TYPE_VPU_V3) {
			venc_handle_h venc_handle;
			venc_seq_header_t header_info;

			VER_CAST(venc_handle, ptResource->ptResourceContext);

			memset(&header_info, 0x00, sizeof(venc_seq_header_t));

			ret = venc_put_seqheader(venc_handle, &header_info);
			if (ret == 0) {
				unsigned char* p = NULL;
				ptHeader->iHeaderSize = header_info.seq_header_out_size;
				ptHeader->pucBuffer = header_info.seq_header_out;
				p = ptHeader->pucBuffer;

				if (p == NULL) {
					VER_ERR_MSG("[%s(%d) venc_put_seqheader error, out:%p, size:%d\n", __func__, __LINE__, ptHeader->pucBuffer, ptHeader->iHeaderSize);
				}
			} else {
				ret = -1;
			}
		}
	}

	return ret;
}

int ver_vpu_v3_encode(VE_RESOURCE_T *ptResource, VideoEncoder_Encode_Input_T *ptEncode, VideoEncoder_Encode_Result_T *ptEncodeResult)
{
	int ret = -1;

	if (ptResource != NULL) {
		if (ptResource->eType == VE_TYPE_VPU_V3) {
			venc_handle_h venc_handle;
			venc_input_t input_info;
			venc_output_t output_info;

			VER_CAST(venc_handle, ptResource->ptResourceContext);

			memset(&input_info, 0x00, sizeof(venc_input_t));
			memset(&output_info, 0x00, sizeof(venc_output_t));

			input_info.input_y = ptEncode->pucVideoBuffer[VE_IN_Y];
			input_info.input_crcb[0] = ptEncode->pucVideoBuffer[VE_IN_U];
			input_info.input_crcb[1] = ptEncode->pucVideoBuffer[VE_IN_V];

			ret = venc_encode(venc_handle, &input_info, &output_info);

			if (ret == 0) {
				unsigned char* p = NULL;
				ptEncodeResult->pucBuffer = output_info.bitstream_out;
				ptEncodeResult->iFrameSize = output_info.bitstream_out_size;

				switch(output_info.pic_type) {
					case VENC_PICTYPE_I:
						ptEncodeResult->ePictureType = VideoEncoder_Codec_Picture_I;
					break;

					case VENC_PICTYPE_P:
						ptEncodeResult->ePictureType = VideoEncoder_Codec_Picture_P;
					break;

					default:
						ptEncodeResult->ePictureType = VideoEncoder_Codec_Picture_UnKnown;
					break;
				}

				p = ptEncodeResult->pucBuffer;
				if (p == NULL) {
					VER_ERR_MSG("[%s(%d) venc_encode error, out:%p, size:%d\n", __func__, __LINE__, ptEncodeResult->pucBuffer, ptEncodeResult->iFrameSize);
				}
			} else {
				ret = -1;
			}
		}
	}

	return ret;
}