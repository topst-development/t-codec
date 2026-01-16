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


#include "encoder_plugin.h"
#include "encoder_plugin_video.h"
#include "encoder_plugin_interface.h"

#include "ver_vpu_legacy.h"


typedef struct VE_VPU_LEGACY_T
{
	TENC_PLUGIN_IF_H hPlugin_IF;
	TENC_PLUGIN_H hPlugin;

	EncoderPluginDesc_T *ptPluginDesc;
} VE_VPU_LEGACY_T;


bool ver_vpu_leg_create_resource(VE_RESOURCE_T *ptResource, VideoEncoder_Codec_E eCodec)
{
	bool bRet = true;

	char strPluginName[VER_STR_LEN] = "\n";

	if (ptResource != NULL) {
		switch (eCodec) {
			case VideoEncoder_Codec_H264:
				VER_SNPRINT(strPluginName, VER_STR_LEN, VER_H264);
				break;
		#if defined(TCC_VPU_4K_E1_INCLUDE)
			case VideoEncoder_Codec_H265:
				VER_SNPRINT(strPluginName, VER_STR_LEN, VER_H265);
				break;
		#endif
			case VideoEncoder_Codec_JPEG:
				VER_SNPRINT(strPluginName, VER_STR_LEN, VER_MJPEG);
				break;
			default:
			#if 0
				VER_ERR_MSG("[%s(%d) [ERROR] Not Supported \n", __func__, __LINE__);
				ret = VideoEncoder_Error_NotSupportedCodec;
			#else
				VER_SNPRINT(strPluginName, VER_STR_LEN, "dummy");
				bRet = false;
			#endif
				break;
		}

		if (bRet == true) {
			VE_VPU_LEGACY_T *ptVpuLegacy = VER_MALLOC(sizeof(VE_VPU_LEGACY_T));

			if (ptVpuLegacy != NULL) {
				ptVpuLegacy->hPlugin_IF = encoder_plugin_interface_Load(strPluginName, &ptVpuLegacy->ptPluginDesc);

				if (ptVpuLegacy->hPlugin_IF == NULL) {
					VER_ERR_MSG("[%s(%d) [ERROR] Unsupported \n", __func__, __LINE__);
					bRet = false;
				} else {
					ptVpuLegacy->hPlugin = ptVpuLegacy->ptPluginDesc->open();

					if (ptVpuLegacy->hPlugin == NULL) {
						VER_ERR_MSG("[%s(%d) [ERROR] LOAD \n", __func__, __LINE__);

						encoder_plugin_interface_Unload(ptVpuLegacy->hPlugin_IF);
						ptVpuLegacy->hPlugin_IF = NULL;

						bRet = false;
					} else {
						ptResource->ptResourceContext = ptVpuLegacy;
					}
				}
			}

			if (bRet == false) {
				if (ptVpuLegacy->hPlugin_IF != NULL) {
					VER_FREE(ptVpuLegacy->hPlugin_IF);
				}

				if (ptVpuLegacy->hPlugin != NULL) {
					VER_FREE(ptVpuLegacy->hPlugin);
				}

				VER_FREE(ptVpuLegacy);
			}
		}
	} else {
		bRet = false;
	}

	return bRet;
}

void ver_vpu_leg_destory_resource(VE_RESOURCE_T *ptResource)
{
	if (ptResource != NULL) {
		VE_VPU_LEGACY_T *ptVpuLegacy = NULL;

		if (ptResource->ptResourceContext != NULL) {
			VER_CAST(ptVpuLegacy, ptResource->ptResourceContext);

			if (ptVpuLegacy->ptPluginDesc != NULL) {
				(void)ptVpuLegacy->ptPluginDesc->close(ptVpuLegacy->hPlugin);
			}

			if (ptVpuLegacy->hPlugin_IF != NULL) {
				encoder_plugin_interface_Unload(ptVpuLegacy->hPlugin_IF);
			}

			VER_FREE(ptResource->ptResourceContext);
		}
	}
}

int ver_vpu_leg_init_resource(VE_RESOURCE_T *ptResource, const VideoEncoder_InitConfig_T *ptInit)
{
	int ret = -1;

	if ((ptResource != NULL) && (ptInit != NULL)) {
		if (ptResource->eType == VE_TYPE_VPU_LEGACY) {
			VE_VPU_LEGACY_T *ptVpuLegacy = NULL;
			TENC_PLUGIN_INIT_T tInit = {0, };

			tInit.iWidth 				= ptInit->iImageWidth;
			tInit.iHeight 				= ptInit->iImageHeight;

			tInit.iFrameRate 			= ptInit->iFrameRate;
			tInit.iKeyFrameInterval 	= ptInit->iKeyFrameInterval;
			tInit.iBitRate 				= ptInit->iBitRate;

			tInit.iSliceMode 			= ptInit->iSliceMode;
			tInit.iSliceSizeUnit 		= ptInit->iSliceSizeUnit;
			tInit.iSliceSize 			= ptInit->iSliceSize;

			VER_CAST(ptVpuLegacy, ptResource->ptResourceContext);
			ret = (int)ptVpuLegacy->ptPluginDesc->init(ptVpuLegacy->hPlugin, &tInit);
		}
	}

	return ret;
}

void ver_vpu_leg_deinit_resource(VE_RESOURCE_T *ptResource)
{
	if (ptResource != NULL) {
		if (ptResource->eType == VE_TYPE_VPU_LEGACY) {
			VE_VPU_LEGACY_T *ptVpuLegacy = NULL;

			VER_CAST(ptVpuLegacy, ptResource->ptResourceContext);
			(void)ptVpuLegacy->ptPluginDesc->deinit(ptVpuLegacy->hPlugin);
		}
	}
}

int ver_vpu_leg_set_seq_header(VE_RESOURCE_T *ptResource, VideoEncoder_Set_Header_Result_T *ptHeader)
{
	int ret = -1;

	if (ptResource != NULL) {
		if (ptResource->eType == VE_TYPE_VPU_LEGACY) {
			EP_Video_SequenceHeader_Result_T tSequenceHeader = {0, };
			VE_VPU_LEGACY_T *ptVpuLegacy = NULL;

			VER_CAST(ptVpuLegacy, ptResource->ptResourceContext);
			ret = (int)ptVpuLegacy->ptPluginDesc->set(ptVpuLegacy->hPlugin, EP_Video_Config_Set_SequenceHeader, &tSequenceHeader);

			ptHeader->iHeaderSize 	= tSequenceHeader.iHeaderSize;
			ptHeader->pucBuffer 	= tSequenceHeader.pucBuffer;
		}
	}

	return ret;
}

int ver_vpu_leg_encode(VE_RESOURCE_T *ptResource, VideoEncoder_Encode_Input_T *ptEncode, VideoEncoder_Encode_Result_T *ptEncodeResult)
{
	int ret = -1;

	if (ptResource != NULL) {
		if (ptResource->eType == VE_TYPE_VPU_LEGACY) {
			EP_Video_Encode_Result_T tEncodeResult = {0, };
			VE_VPU_LEGACY_T *ptVpuLegacy = NULL;

			VER_CAST(ptVpuLegacy, ptResource->ptResourceContext);

			ret = (int)ptVpuLegacy->ptPluginDesc->encode(ptVpuLegacy->hPlugin, ptEncode, &tEncodeResult);

			ptEncodeResult->iFrameSize 			= tEncodeResult.iFrameSize;
			ptEncodeResult->pucBuffer 			= tEncodeResult.pucBuffer;
			ptEncodeResult->ePictureType 		= (VideoEncoder_Codec_Picture_E)tEncodeResult.eType;
		}
	}

	return ret;
}