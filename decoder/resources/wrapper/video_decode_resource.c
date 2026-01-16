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


#include "decoder_plugin.h"
#include "decoder_plugin_video.h"
#include "decoder_plugin_interface.h"

#if defined(TCC_VPU_V3_INCLUDE)
#include "vdr_vpu_v3.h"
#include "vdr_sw.h"
#else
#include "vdr_vpu_legacy.h"
#endif

#include "video_decode_resource.h"

#if defined(ENABLE_SOURCE_DUMP)
static int gsDecoderID = 0;
#endif

VD_RESOURCE_T *vd_res_create_resource(VideoDecoder_Codec_E eCodec, VD_RESOURCE_TYPE_T eVDType)
{
	VD_RESOURCE_T *ptRes = NULL;
	bool bRet = true;

	ptRes = VDR_MALLOC(sizeof(VD_RESOURCE_T));

	if (ptRes != NULL) {
		ptRes->eCodec 	= eCodec;
		ptRes->eType 	= eVDType;

		if (eVDType == VD_TYPE_VPU_LEGACY) {
		#if defined(TCC_VPU_LEGACY_INCLUDE)
			bRet = vdr_vpu_leg_create_resource(ptRes, eCodec);
		#else
			bRet = false;
		#endif
		} else if (eVDType == VD_TYPE_VPU_V3) {
		#if defined(TCC_VPU_V3_INCLUDE)
			bRet = vdr_vpu_v3_create_resource(ptRes, eCodec);
		#else
			bRet = false;
		#endif
		} else if (eVDType == VD_TYPE_VPU_SW) {
			bRet = vdr_sw_create_resource(ptRes, eCodec);
		} else {
			VDR_ERR_MSG("[%s(%d) [ERROR] Unsupported Type: %d \n", __func__, __LINE__, (int)eVDType);
			bRet = false;
		}

#if defined(ENABLE_SOURCE_DUMP)
		{
			char str_env_srcdump[] = "ENV_TCODEC_SRC_DUMP"; //0:dump disable, 1:dump with only data, 2:dump with size(4byte), data(size)
			char* strSrcDump = NULL;

			strSrcDump = getenv(str_env_srcdump);
			if (strSrcDump != NULL)
			{
				ptRes->src_dump_type = atoi(strSrcDump);
				if (ptRes->src_dump_type > 0)
				{
					memset(ptRes->src_dump_name, 0x00, 64);
					snprintf(ptRes->src_dump_name, 64, "/tmp/dec_%02d_input_dump.bin", gsDecoderID);
					ptRes->src_dump = fopen(ptRes->src_dump_name, "wb"); //new start
					fclose(ptRes->src_dump);
					ptRes->src_dump = NULL;
					VDR_ERR_MSG("[%s:%d] res type:%d, dec input dump:%s, dump_type:%d, env:%s\n", __func__, __LINE__, eVDType, ptRes->src_dump_name, ptRes->src_dump_type, strSrcDump);
					gsDecoderID++;
				}
			}
		}
#endif

	} else {
		VDR_ERR_MSG("[%s(%d) [ERROR] INIT \n", __func__, __LINE__);
	}

	if (bRet == false) {
		vd_res_destory_resource(ptRes);
		ptRes = NULL;
	}

	return ptRes;
}

void vd_res_destory_resource(VD_RESOURCE_T *ptResource)
{
	if (ptResource != NULL) {
		if (ptResource->ptResourceContext != NULL) {
#if defined(ENABLE_SOURCE_DUMP)
			{
				VDR_ERR_MSG("[%s:%d] dec input dump, fp:0x%x\n", __func__, __LINE__, ptResource->src_dump);
				if (ptResource->src_dump != NULL)
				{
					fclose(ptResource->src_dump);
					ptResource->src_dump = NULL;
					VDR_ERR_MSG("[%s:%d] dec input dump closed\n", __func__, __LINE__);
				}
			}
#endif
			if (ptResource->eType == VD_TYPE_VPU_LEGACY) {
			#if defined(TCC_VPU_LEGACY_INCLUDE)
				vdr_vpu_leg_destory_resource(ptResource);
			#endif
			} else if (ptResource->eType == VD_TYPE_VPU_V3) {
			#if defined(TCC_VPU_V3_INCLUDE)
				vdr_vpu_v3_destory_resource(ptResource);
			#endif
			} else if (ptResource->eType == VD_TYPE_VPU_SW) {
				vdr_sw_destory_resource(ptResource);
			} else {
				VDR_ERR_MSG("[%s(%d) [ERROR] Unsupported Type \n", __func__, __LINE__);
			}
		}

		VDR_FREE(ptResource);
		ptResource = NULL;
	}
}

bool vd_res_init_resource(VD_RESOURCE_T *ptResource, const VideoDecoder_InitConfig_T *ptInit)
{
	bool ret = false;

	if (ptResource != NULL) {
		ptResource->tCompressMode.eMode = ptInit->tCompressMode.eMode;

		if (ptResource->eType == VD_TYPE_VPU_LEGACY) {
		#if defined(TCC_VPU_LEGACY_INCLUDE)
			ret = vdr_vpu_leg_init_resource(ptResource, ptInit);
		#endif
		} else if (ptResource->eType == VD_TYPE_VPU_V3) {
		#if defined(TCC_VPU_V3_INCLUDE)
			ret = vdr_vpu_v3_init_resource(ptResource, ptInit);
		#endif
		} else if (ptResource->eType == VD_TYPE_VPU_SW) {
				vdr_sw_init_resource(ptResource, ptInit);
		} else {
			VDR_ERR_MSG("[%s(%d) [ERROR] Unsupported Type \n", __func__, __LINE__);
			ret = false;
		}
	}

	return ret;
}

void vd_res_deinit_resource(VD_RESOURCE_T *ptResource)
{
	if (ptResource != NULL) {
		if (ptResource->eType == VD_TYPE_VPU_LEGACY) {
		#if defined(TCC_VPU_LEGACY_INCLUDE)
			vdr_vpu_leg_deinit_resource(ptResource);
		#endif
		} else if (ptResource->eType == VD_TYPE_VPU_V3) {
		#if defined(TCC_VPU_V3_INCLUDE)
			vdr_vpu_v3_deinit_resource(ptResource);
		#endif
		} else if (ptResource->eType == VD_TYPE_VPU_SW) {
				vdr_sw_deinit_resource(ptResource);
		} else {
			VDR_ERR_MSG("[%s(%d) [ERROR] Unsupported Type \n", __func__, __LINE__);
		}
	}
}

int vd_res_decode(VD_RESOURCE_T *ptResource, const VideoDecoder_StreamInfo_T *ptStream, VideoDecoder_DecodingResult_T *ptDecodingResult)
{
	int iVal = 0;

	if (ptResource != NULL) {
#if defined(ENABLE_SOURCE_DUMP)
		if (ptResource->src_dump_type > 0)
		{
			ptResource->src_dump = fopen(ptResource->src_dump_name, "ab");
			if (ptResource->src_dump != NULL)
			{
				if (ptResource->src_dump_type == 2)
				{
					//write size
					fwrite(&ptStream->uiStreamLen, 4, 1, ptResource->src_dump);
				}

				VDR_ERR_MSG("[%s:%d] src dump, data size:%d\n", __func__, __LINE__, ptStream->uiStreamLen);
				fwrite(ptStream->pucStream, ptStream->uiStreamLen, 1, ptResource->src_dump);
				fclose(ptResource->src_dump);
				ptResource->src_dump = NULL;
			}
		}
#endif

		if (ptResource->eType == VD_TYPE_VPU_LEGACY) {
		#if defined(TCC_VPU_LEGACY_INCLUDE)
			iVal = vdr_vpu_leg_decode(ptResource, ptStream, ptDecodingResult);
		#endif
		} else if (ptResource->eType == VD_TYPE_VPU_V3) {
		#if defined(TCC_VPU_V3_INCLUDE)
			iVal = vdr_vpu_v3_decode(ptResource, ptStream, ptDecodingResult);
		#endif
		} else if (ptResource->eType == VD_TYPE_VPU_SW) {
			iVal = vdr_sw_decode(ptResource, ptStream, ptDecodingResult);
		} else {
			VDR_ERR_MSG("[%s(%d) [ERROR] Unsupported Type \n", __func__, __LINE__);
			iVal = -1;
		}
	}

	return iVal;
}

void vd_res_decode_flush(VD_RESOURCE_T *ptResource)
{
	if (ptResource != NULL) {
		if (ptResource->eType == VD_TYPE_VPU_LEGACY) {
		#if defined(TCC_VPU_LEGACY_INCLUDE)
			vdr_vpu_leg_decode_flush(ptResource);
		#endif
		} else if (ptResource->eType == VD_TYPE_VPU_V3) {
		#if defined(TCC_VPU_V3_INCLUDE)
			vdr_vpu_v3_decode_flush(ptResource);
		#endif
		} else if (ptResource->eType == VD_TYPE_VPU_SW) {
			vdr_sw_decode_flush(ptResource);
		} else {
			VDR_ERR_MSG("[%s(%d) [ERROR] Unsupported Type \n", __func__, __LINE__);
		}
	}
}

bool vd_res_decode_seq_header(VD_RESOURCE_T *ptResource, const VideoDecoder_SequenceHeaderInputParam_T *ptParam)
{
	bool bRet = true;

	if (ptResource != NULL) {
#if defined(ENABLE_SOURCE_DUMP)
		if (ptResource->src_dump_type > 0)
		{
			ptResource->src_dump = fopen(ptResource->src_dump_name, "ab");
			if (ptResource->src_dump != NULL)
			{
				if (ptResource->src_dump_type == 2)
				{
					//write size
					fwrite(&ptParam->uiStreamLen, 4, 1, ptResource->src_dump);
				}

				VDR_ERR_MSG("[%s:%d] seqheader src dump, data size:%d\n", __func__, __LINE__, ptParam->uiStreamLen);
				fwrite(ptParam->pucStream, ptParam->uiStreamLen, 1, ptResource->src_dump);
				fclose(ptResource->src_dump);
				ptResource->src_dump = NULL;
			}
		}
#endif

		if (ptResource->eType == VD_TYPE_VPU_LEGACY) {
		#if defined(TCC_VPU_LEGACY_INCLUDE)
			bRet = vdr_vpu_leg_decode_seq_header(ptResource, ptParam);
		#endif
		} else if (ptResource->eType == VD_TYPE_VPU_V3) {
		#if defined(TCC_VPU_V3_INCLUDE)
			bRet = vdr_vpu_v3_decode_seq_header(ptResource, ptParam);
		#endif
		} else if (ptResource->eType == VD_TYPE_VPU_SW) {
			bRet = vdr_sw_decode_seq_header(ptResource, ptParam);
		} else {
			VDR_ERR_MSG("[%s(%d) [ERROR] Unsupported Type \n", __func__, __LINE__);
			bRet = false;
		}
	}

	return bRet;
}

int vd_res_release_frame(VD_RESOURCE_T *ptResource, int iDisplayIndex)
{
	int ret = 0;

	if (ptResource != NULL) {
		if (ptResource->eType == VD_TYPE_VPU_LEGACY) {
		#if defined(TCC_VPU_LEGACY_INCLUDE)
			ret = vdr_vpu_leg_release_frame(ptResource, iDisplayIndex);
		#endif
		} else if (ptResource->eType == VD_TYPE_VPU_V3) {
		#if defined(TCC_VPU_V3_INCLUDE)
			ret = vdr_vpu_v3_release_frame(ptResource, iDisplayIndex);
		#endif
		} else if (ptResource->eType == VD_TYPE_VPU_SW) {
			ret = vdr_sw_release_frame(ptResource, iDisplayIndex);
		} else {
			VDR_ERR_MSG("[%s(%d) [ERROR] Unsupported Type \n", __func__, __LINE__);
			ret = -1;
		}
	}

	return ret;
}

unsigned int vd_res_get_CbCrInterleaveMode(VD_RESOURCE_T *ptResource)
{
	unsigned int ret = 0U;

	if (ptResource != NULL) {
		if (ptResource->eType == VD_TYPE_VPU_LEGACY) {
		#if defined(TCC_VPU_LEGACY_INCLUDE)
			ret = vdr_vpu_leg_CbCrInterleaveMode(ptResource);
		#endif
		} else if (ptResource->eType == VD_TYPE_VPU_V3) {
		#if defined(TCC_VPU_V3_INCLUDE)
			ret = 0U; //false
		#endif
		} else if (ptResource->eType == VD_TYPE_VPU_SW) {
			ret = vdr_sw_CbCrInterleaveMode(ptResource);
		} else {
			VDR_ERR_MSG("[%s(%d) [ERROR] Unsupported Type \n", __func__, __LINE__);
			ret = 0U;
		}
	}

	return ret;
}