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


#include "vdr_vpu_legacy.h"

#include "decoder_plugin.h"
#include "decoder_plugin_video.h"
#include "decoder_plugin_interface.h"


typedef struct VD_VPU_LEGACY_T
{
	DEC_PLUGIN_IF_H hPlugin_IF;
	DEC_PLUGIN_H hPlugin;
	DecoderPluginDesc_T *ptPluginDesc;
} VD_VPU_LEGACY_T;


bool vdr_vpu_leg_create_resource(VD_RESOURCE_T *ptResource, VideoDecoder_Codec_E eCodec)
{
	bool bRet = true;

	char strPluginName[VDR_STR_LEN] = "\n";

	if (ptResource != NULL) {
		switch (eCodec) {
			case VideoDecoder_Codec_MPEG2:
				VDR_SNPRINT(strPluginName, VDR_STR_LEN, VDR_MPG2);
				break;
			case VideoDecoder_Codec_MPEG4:
				VDR_SNPRINT(strPluginName, VDR_STR_LEN, VDR_MPG4);
				break;
			case VideoDecoder_Codec_H263:
				VDR_SNPRINT(strPluginName, VDR_STR_LEN, VDR_H263);
				break;
			case VideoDecoder_Codec_H264:
				VDR_SNPRINT(strPluginName, VDR_STR_LEN, VDR_H264);
				break;
		#if defined(TCC_HEVC_INCLUDE) || defined(TCC_VPU_4K_D2_INCLUDE)
			case VideoDecoder_Codec_H265:
				VDR_SNPRINT(strPluginName, VDR_STR_LEN, VDR_H265);
				break;
		#endif
		#if defined(TCC_VP9_INCLUDE) || defined(TCC_VPU_4K_D2_INCLUDE)
			case VideoDecoder_Codec_VP9:
				VDR_SNPRINT(strPluginName, VDR_STR_LEN, VDR_VP9);
				break;
		#endif
			case VideoDecoder_Codec_VP8:
				VDR_SNPRINT(strPluginName, VDR_STR_LEN, VDR_VP8);
				break;
			case VideoDecoder_Codec_MJPEG:
				VDR_SNPRINT(strPluginName, VDR_STR_LEN, VDR_MJPEG);
				break;
			default:
				bRet = false;
				break;
		}

		//VDR_MSG("[%s(%d) Plugin Name: %s(%d) \n", __func__, __LINE__, strPluginName, eCodec);

		if (bRet == true) {
			VD_VPU_LEGACY_T *ptVpuLegacy = VDR_MALLOC(sizeof(VD_VPU_LEGACY_T));

			if (ptVpuLegacy != NULL) {
				ptVpuLegacy->hPlugin_IF = decoder_plugin_interface_Load(strPluginName, &ptVpuLegacy->ptPluginDesc);

				if (ptVpuLegacy->hPlugin_IF == NULL) {
					VDR_ERR_MSG("[%s(%d) [ERROR] Unsupported: %d \n", __func__, __LINE__, (int)eCodec);
					bRet = false;
				} else {
					ptVpuLegacy->hPlugin = ptVpuLegacy->ptPluginDesc->open();

					if (ptVpuLegacy->hPlugin == NULL) {
						VDR_ERR_MSG("[%s(%d) [ERROR] LOAD \n", __func__, __LINE__);

						decoder_plugin_interface_Unload(ptVpuLegacy->hPlugin_IF);
						ptVpuLegacy->hPlugin_IF = NULL;

						bRet = false;
					} else {
						ptResource->ptResourceContext = ptVpuLegacy;
					}
				}

				if (bRet == false) {
					VDR_FREE(ptVpuLegacy);
					ptVpuLegacy = NULL;
				}
			}
		}
	} else {
		bRet = false;
	}

	return bRet;
}

void vdr_vpu_leg_destory_resource(VD_RESOURCE_T *ptResource)
{
	if (ptResource != NULL) {
		if (ptResource->ptResourceContext != NULL) {
			VD_VPU_LEGACY_T *ptVpuLegacy = NULL;

			VDR_CAST(ptVpuLegacy, ptResource->ptResourceContext);
			if (ptVpuLegacy->ptPluginDesc != NULL) {
				(void)ptVpuLegacy->ptPluginDesc->close(ptVpuLegacy->hPlugin);
			}

			if (ptVpuLegacy->hPlugin_IF != NULL) {
				decoder_plugin_interface_Unload(ptVpuLegacy->hPlugin_IF);
			}

			VDR_FREE(ptResource->ptResourceContext);
		}
	}
}

bool vdr_vpu_leg_init_resource(VD_RESOURCE_T *ptResource, const VideoDecoder_InitConfig_T *ptInit)
{
	bool ret = false;

	if (ptResource != NULL) {
		int iVal = 0;
		VD_VPU_LEGACY_T *ptVpuLegacy = NULL;
		DP_Video_Config_Init_T tInitConfig = {0, };

		VDR_CAST(ptVpuLegacy, ptResource->ptResourceContext);

		if (ptInit->tCompressMode.eMode == VideoDecoder_FrameBuffer_CompressMode_MapConverter) {
			tInitConfig.bCompressed = true;
		}

		iVal = ptVpuLegacy->ptPluginDesc->init(ptVpuLegacy->hPlugin, &tInitConfig);

		if (iVal != 0) {
			ret = false;
		}

		iVal = ptVpuLegacy->ptPluginDesc->set(ptVpuLegacy->hPlugin, DP_Video_Config_Set_VPU_Clock, NULL);

		if (iVal != 0) {
			ret = false;
		}

		if (ptInit->eCodec != ptResource->eCodec) {
			VDR_ERR_MSG("[%s(%d) [ERROR] CODEC: %d, %d \n", __func__, __LINE__, (int)ptInit->eCodec, (int)ptResource->eCodec);
		}
	}

	return ret;
}

void vdr_vpu_leg_deinit_resource(VD_RESOURCE_T *ptResource)
{
	if (ptResource != NULL) {
		VD_VPU_LEGACY_T *ptVpuLegacy = NULL;

		VDR_CAST(ptVpuLegacy, ptResource->ptResourceContext);
		(void)ptVpuLegacy->ptPluginDesc->deinit(ptVpuLegacy->hPlugin);
	}
}

int vdr_vpu_leg_decode(VD_RESOURCE_T *ptResource, const VideoDecoder_StreamInfo_T *ptStream, VideoDecoder_DecodingResult_T *ptDecodingResult)
{
	int iVal = 0;

	if ((ptResource != NULL) && (ptStream != NULL) && (ptDecodingResult != NULL)) {
		VD_VPU_LEGACY_T *ptVpuLegacy = NULL;
		DP_Video_DecodingResult_T tLegacyResult = {0, };

		VDR_CAST(ptVpuLegacy, ptResource->ptResourceContext);

		iVal = ptVpuLegacy->ptPluginDesc->decode(ptVpuLegacy->hPlugin, ptStream->uiStreamLen, ptStream->pucStream, &tLegacyResult);

		ptDecodingResult->ulResult 			= tLegacyResult.ulResult;
		ptDecodingResult->iIntanceIdx 		= tLegacyResult.iIntanceIdx;
		ptDecodingResult->bIsFrameOut 		= tLegacyResult.bIsFrameOut;
		ptDecodingResult->bIsInsertClock 	= tLegacyResult.bIsInsertClock;
		ptDecodingResult->bIsInsertFrame 	= tLegacyResult.bIsInsertFrame;
		ptDecodingResult->iDecodingStatus 	= tLegacyResult.iDecodingStatus;
		ptDecodingResult->iOutputStatus 	= tLegacyResult.iOutputStatus;
		ptDecodingResult->iDecodedIdx 		= tLegacyResult.iDecodedIdx;
		ptDecodingResult->iDispOutIdx 		= tLegacyResult.iDispOutIdx;
		ptDecodingResult->bField 			= tLegacyResult.bField;
		ptDecodingResult->bInterlaced 		= tLegacyResult.bInterlaced;
		ptDecodingResult->bOddFieldFirst 	= tLegacyResult.bOddFieldFirst;
		ptDecodingResult->fAspectRatio 		= tLegacyResult.fAspectRatio;
		ptDecodingResult->uiWidth 			= tLegacyResult.uiWidth;
		ptDecodingResult->uiHeight 			= tLegacyResult.uiHeight;
		ptDecodingResult->uiCropLeft 		= tLegacyResult.uiCropLeft;
		ptDecodingResult->uiCropRight  		= tLegacyResult.uiCropRight;
		ptDecodingResult->uiCropTop 		= tLegacyResult.uiCropTop;
		ptDecodingResult->uiCropBottom 		= tLegacyResult.uiCropBottom;
		ptDecodingResult->uiCropWidth 		= tLegacyResult.uiCropWidth;
		ptDecodingResult->uiCropHeight 		= tLegacyResult.uiCropHeight;
		ptDecodingResult->iSourceFormat 	= tLegacyResult.iSourceFormat;

		for (int i = 0; i < (int)VideoDecoder_Addr_MAX; i++) {
			for (int j = 0; j < (int)VideoDecoder_Comp_MAX; j++) {
				ptDecodingResult->pucDispOut[i][j] = tLegacyResult.pucDispOut[i][j];
			}
		}

		if (ptResource->tCompressMode.eMode == VideoDecoder_FrameBuffer_CompressMode_MapConverter) {
			#if 1
			(void)memcpy(&ptDecodingResult->tMapConvInfo, &tLegacyResult.tMapConverterInfo, sizeof(VideoDecoder_MapConverter_Info_T));
			#else
			ptDecodingResult->tMapConvInfo.llCompressedY[VideoDecoder_Addr_PA] 		= tLegacyResult.tMapConverterInfo.llCompressedY[VideoDecoder_Addr_PA];
			ptDecodingResult->tMapConvInfo.llCompressedY[VideoDecoder_Addr_K_VA] 	= tLegacyResult.tMapConverterInfo.llCompressedY[VideoDecoder_Addr_K_VA];

			ptDecodingResult->tMapConvInfo.llCompressedCb[VideoDecoder_Addr_PA] 	= tLegacyResult.tMapConverterInfo.llCompressedCb[VideoDecoder_Addr_PA];
			ptDecodingResult->tMapConvInfo.llCompressedCb[VideoDecoder_Addr_K_VA] 	= tLegacyResult.tMapConverterInfo.llCompressedCb[VideoDecoder_Addr_K_VA];

			ptDecodingResult->tMapConvInfo.llFbcYOffsetAddr[VideoDecoder_Addr_PA] 	= tLegacyResult.tMapConverterInfo.llFbcYOffsetAddr[VideoDecoder_Addr_PA];
			ptDecodingResult->tMapConvInfo.llFbcYOffsetAddr[VideoDecoder_Addr_K_VA] = tLegacyResult.tMapConverterInfo.llFbcYOffsetAddr[VideoDecoder_Addr_K_VA];

			ptDecodingResult->tMapConvInfo.llFbcCOffsetAddr[VideoDecoder_Addr_PA] 	= tLegacyResult.tMapConverterInfo.llFbcCOffsetAddr[VideoDecoder_Addr_PA];
			ptDecodingResult->tMapConvInfo.llFbcCOffsetAddr[VideoDecoder_Addr_K_VA] = tLegacyResult.tMapConverterInfo.llFbcCOffsetAddr[VideoDecoder_Addr_K_VA];

			ptDecodingResult->tMapConvInfo.uiCompressionTableLumaSize 				= tLegacyResult.tMapConverterInfo.uiCompressionTableLumaSize;
			ptDecodingResult->tMapConvInfo.uiCompressionTableChromaSize 			= tLegacyResult.tMapConverterInfo.uiCompressionTableChromaSize;

			ptDecodingResult->tMapConvInfo.uiLumaStride 							= tLegacyResult.tMapConverterInfo.uiLumaStride;
			ptDecodingResult->tMapConvInfo.uiChromaStride 							= tLegacyResult.tMapConverterInfo.uiChromaStride;

			ptDecodingResult->tMapConvInfo.uiLumaBitDepth 							= tLegacyResult.tMapConverterInfo.uiLumaBitDepth;
			ptDecodingResult->tMapConvInfo.uiChromaBitDepth 						= tLegacyResult.tMapConverterInfo.uiChromaBitDepth;

			ptDecodingResult->tMapConvInfo.uiFrameEndian 							= tLegacyResult.tMapConverterInfo.uiFrameEndian;
			#endif
		}
	}

	return iVal;
}

void vdr_vpu_leg_decode_flush(VD_RESOURCE_T *ptResource)
{
	if (ptResource != NULL) {
		VD_VPU_LEGACY_T *ptVpuLegacy = NULL;

		VDR_CAST(ptVpuLegacy, ptResource->ptResourceContext);

		ptVpuLegacy->ptPluginDesc->set(ptVpuLegacy->hPlugin, DP_Video_Config_Set_Flush, NULL);
	}
}

bool vdr_vpu_leg_decode_seq_header(VD_RESOURCE_T *ptResource, const VideoDecoder_SequenceHeaderInputParam_T *ptParam)
{
	bool bRet = true;

	if ((ptResource != NULL) && (ptParam != NULL)) {
		int iVal = 0;
		VD_VPU_LEGACY_T *ptVpuLegacy = NULL;

		DP_Video_Config_ExtraFrameCount_T tExtraFrameCount;
		DP_Video_Config_SequenceHeader_T tSequenceHeader;

		VDR_CAST(ptVpuLegacy, ptResource->ptResourceContext);

		if (ptParam->uiNumOutputFrames < (UINT32_MAX / 2U)) {
			tExtraFrameCount.iExtraFrameCount = (int)DEFAULT_FRAME_BUF_CNT + (int)ptParam->uiNumOutputFrames;
		} else {
			tExtraFrameCount.iExtraFrameCount = (int)DEFAULT_FRAME_BUF_CNT;
		}

		iVal = ptVpuLegacy->ptPluginDesc->set(ptVpuLegacy->hPlugin, DP_Video_Config_Set_ExtraFrameCount, &tExtraFrameCount);

		if (iVal != 0) {
			bRet = false;
		} else {
			if (ptParam->uiStreamLen < (UINT32_MAX / 2U)) {
				tSequenceHeader.iStreamLen 	= (int)ptParam->uiStreamLen;
				tSequenceHeader.pucStream 	= ptParam->pucStream;

				iVal = ptVpuLegacy->ptPluginDesc->set(ptVpuLegacy->hPlugin, DP_Video_Config_Set_SequenceHeader, &tSequenceHeader);
				VDR_MSG("[%s(%d) iExtraFrameCount: %d,  iStreamLen: %d \n", __func__, __LINE__, tExtraFrameCount.iExtraFrameCount, tSequenceHeader.iStreamLen);

				if (iVal != 0) {
					bRet = false;
				}
			} else {
				bRet = false;
			}
		}
	}

	return bRet;
}

int vdr_vpu_leg_release_frame(VD_RESOURCE_T *ptResource, int iDisplayIndex)
{
	int ret = 0;

	if (ptResource != NULL) {
		VD_VPU_LEGACY_T *ptVpuLegacy = NULL;

		DP_Video_Config_ReleaseFrame_T tReleaseFrame = {0, };

		VDR_CAST(ptVpuLegacy, ptResource->ptResourceContext);

		tReleaseFrame.iDisplayIndex = iDisplayIndex;
		ret = ptVpuLegacy->ptPluginDesc->set(ptVpuLegacy->hPlugin, DP_Video_Config_Set_ReleaseFrame, &tReleaseFrame);
	}

	return ret;
}

unsigned int vdr_vpu_leg_CbCrInterleaveMode(VD_RESOURCE_T *ptResource)
{
	unsigned int ret = 0U;

	if (ptResource != NULL) {
		DP_Video_Config_CbCrInterleaveMode_T tCbCrInterleaveMode = {0, };
		VD_VPU_LEGACY_T *ptVpuLegacy = NULL;

		VDR_CAST(ptVpuLegacy, ptResource->ptResourceContext);

		(void)ptVpuLegacy->ptPluginDesc->get(ptVpuLegacy->hPlugin, DP_Video_Config_Get_CbCrInterleaveMode, &tCbCrInterleaveMode);
		ret = (unsigned int)tCbCrInterleaveMode.bCbCrInterleaveMode;
	}

	return ret;
}