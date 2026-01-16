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

#include "video_encode_resource.h"

#if defined(TCC_VPU_V3_INCLUDE)
#include "ver_vpu_v3.h"
#else
#include "ver_vpu_legacy.h"
#endif


VE_RESOURCE_T *ve_res_create_resource(VideoEncoder_Codec_E eCodec, VE_RESOURCE_TYPE_T eVEType)
{
	VE_RESOURCE_T *ptRes = VER_MALLOC(sizeof(VE_RESOURCE_T));
	bool bRet = true;

	if (ptRes != NULL) {
		ptRes->eCodec 	= eCodec;
		ptRes->eType 	= eVEType;

		if (eVEType == VE_TYPE_VPU_LEGACY) {
		#if defined(TCC_VPU_LEGACY_INCLUDE)
			bRet = ver_vpu_leg_create_resource(ptRes, eCodec);
		#endif
		} else if(eVEType == VE_TYPE_VPU_V3) {
		#if defined(TCC_VPU_V3_INCLUDE)
			bRet = ver_vpu_v3_create_resource(ptRes, eCodec);
		#endif
		} else {
			VER_ERR_MSG("[%s(%d) [ERROR] Unsupported Type \n", __func__, __LINE__);
			bRet = false;
		}
	} else {
		VER_ERR_MSG("[%s(%d) [ERROR] INIT \n", __func__, __LINE__);
	}

	if (bRet == false) {
		VER_ERR_MSG("[%s(%d) ve_res_destory_resource \n", __func__, __LINE__);
		ve_res_destory_resource(ptRes);
		ptRes = NULL;
	}

	return ptRes;
}

void ve_res_destory_resource(VE_RESOURCE_T *ptResource)
{
	if (ptResource != NULL) {
		if (ptResource->eType == VE_TYPE_VPU_LEGACY) {
		#if defined(TCC_VPU_LEGACY_INCLUDE)
			ver_vpu_leg_destory_resource(ptResource);
		#endif
		} else if (ptResource->eType == VE_TYPE_VPU_V3) {
		#if defined(TCC_VPU_V3_INCLUDE)
			ver_vpu_v3_destory_resource(ptResource);
		#endif
		} else {
			VER_ERR_MSG("[%s(%d) not supported \n", __func__, __LINE__);
		}

		VER_FREE(ptResource);
	}
}

int ve_res_init_resource(VE_RESOURCE_T *ptResource, const VideoEncoder_InitConfig_T *ptInit)
{
	int ret = -1;

	if ((ptResource != NULL) && (ptInit != NULL)) {
		if (ptResource->eType == VE_TYPE_VPU_LEGACY) {
		#if defined(TCC_VPU_LEGACY_INCLUDE)
			ret = ver_vpu_leg_init_resource(ptResource, ptInit);
		#endif
		} else if (ptResource->eType == VE_TYPE_VPU_V3) {
		#if defined(TCC_VPU_V3_INCLUDE)
			ret = ver_vpu_v3_init_resource(ptResource, ptInit);
		#endif
		} else {
			VER_ERR_MSG("[%s(%d) not supported \n", __func__, __LINE__);
		}
	}

	return ret;
}

void ve_res_deinit_resource(VE_RESOURCE_T *ptResource)
{
	if (ptResource != NULL) {
		if (ptResource->eType == VE_TYPE_VPU_LEGACY) {
		#if defined(TCC_VPU_LEGACY_INCLUDE)
			ver_vpu_leg_deinit_resource(ptResource);
		#endif
		} else if (ptResource->eType == VE_TYPE_VPU_V3) {
		#if defined(TCC_VPU_V3_INCLUDE)
			ver_vpu_v3_deinit_resource(ptResource);
		#endif
		} else {
			VER_ERR_MSG("[%s(%d) not supported \n", __func__, __LINE__);
		}
	}
}

int ve_res_set_seq_header(VE_RESOURCE_T *ptResource, VideoEncoder_Set_Header_Result_T *ptHeader)
{
	int ret = 0;

	if (ptResource != NULL) {
		if (ptResource->eType == VE_TYPE_VPU_LEGACY) {
		#if defined(TCC_VPU_LEGACY_INCLUDE)
			ret = ver_vpu_leg_set_seq_header(ptResource, ptHeader);
		#endif
		} else if (ptResource->eType == VE_TYPE_VPU_V3) {
		#if defined(TCC_VPU_V3_INCLUDE)
			ret = ver_vpu_v3_set_seq_header(ptResource, ptHeader);
		#endif
		} else {
			VER_ERR_MSG("[%s(%d) not supported \n", __func__, __LINE__);
		}
	}

	return ret;
}

int ve_res_encode(VE_RESOURCE_T *ptResource, VideoEncoder_Encode_Input_T *ptEncode, VideoEncoder_Encode_Result_T *ptEncodeResult)
{
	int ret = -1;

	if (ptResource != NULL) {
		if (ptResource->eType == VE_TYPE_VPU_LEGACY) {
		#if defined(TCC_VPU_LEGACY_INCLUDE)
			ret = ver_vpu_leg_encode(ptResource, ptEncode, ptEncodeResult);
		#endif
		} else if (ptResource->eType == VE_TYPE_VPU_V3) {
		#if defined(TCC_VPU_V3_INCLUDE)
			ret = ver_vpu_v3_encode(ptResource, ptEncode, ptEncodeResult);
		#endif
		} else {
			VER_ERR_MSG("[%s(%d) not supported \n", __func__, __LINE__);
		}
	}

	return ret;
}