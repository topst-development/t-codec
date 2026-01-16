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


#include "vdr_sw.h"
#include "vdec_v3.h"

#include <errno.h>

#include "decoder_plugin.h"
#include "decoder_plugin_video.h"
#include "decoder_plugin_interface.h"

#define ALIGN_BUFF(buf, mul) (((uint32_t)(buf) + ((uint32_t)(mul)-1u)) & ~((uint32_t)(mul)-1u))
#define ALIGN_LEN (4*1024)

typedef struct VD_SW_T
{
	DEC_PLUGIN_IF_H hPlugin_IF;
	DEC_PLUGIN_H hPlugin;
	DecoderPluginDesc_T *ptPluginDesc;

	vdec_handle_h vdec_handle;

	void *decoded_phyAddr[10];
	void *decoded_virtAddr[10];

	unsigned int uiWidth;
	unsigned int uiHeight;

	uint32_t decoded_buf_maxcnt;
	uint32_t decoded_buf_size;
	uint32_t decoded_buf_curIdx;

} VD_SW_T;

unsigned long * cdk_sys_malloc_virtual_addr(unsigned long * pPtr, unsigned int uiSize, vdec_handle_h vdec_handle)
{
	int memfd  = -1;
	unsigned long * map_ptr = MAP_FAILED;

	memfd = open("/dev/mem", O_RDWR | O_SYNC);

	if (memfd >= 0)
	{
		map_ptr = (void *)mmap(NULL, uiSize, PROT_READ | PROT_WRITE, MAP_SHARED, memfd, (off_t)(uintptr_t)pPtr);
		if (MAP_FAILED == map_ptr)
		{
			VDR_ERR_MSG("mmap failed. fd(%d), addr(0x%x), size(%d) err %d %s", memfd, pPtr, uiSize, errno, strerror(errno));
			return NULL;
		}
		VDR_MSG("mmap ok. fd(%d), addr(0x%x), size(%d)", memfd, pPtr, uiSize);
	}

	return (unsigned long *)(map_ptr);
}

unsigned int cdk_sys_free_virtual_addr(unsigned long* pPtr, unsigned int uiSize)
{
	int ret = 0;

	if((ret = munmap((unsigned long*)pPtr, uiSize)) < 0)
	{
		VDR_ERR_MSG("munmap failed. addr(0x%x), size(%d)", (uint32_t)pPtr, uiSize);
	}

	return ret;
}

bool vdr_sw_create_resource(VD_RESOURCE_T *ptResource, VideoDecoder_Codec_E eCodec)
{
	bool bRet = true;

#if defined(TCC_VPU_V3_INCLUDE)
	char strPluginName[VDR_STR_LEN] = "\n";

	vdec_info_t vdec_info;
	vdec_handle_h vdec_handle;

	if (ptResource != NULL) {
		switch (eCodec) {
			case VideoDecoder_Codec_WMV:
				VDR_SNPRINT(strPluginName, VDR_STR_LEN, VDR_WMV);
				break;
		default:
				bRet = false;
				break;
		}

		if (bRet == true) {
			VD_SW_T *ptSw = VDR_MALLOC(sizeof(VD_SW_T));

			if (ptSw != NULL) {
				ptSw->hPlugin_IF = decoder_plugin_interface_Load(strPluginName, &ptSw->ptPluginDesc);
				if (ptSw->hPlugin_IF == NULL) {
					VDR_ERR_MSG("[%s(%d) [ERROR] Unsupported: %d \n", __func__, __LINE__, (int)eCodec);
					bRet = false;
				} else {
					ptSw->hPlugin = ptSw->ptPluginDesc->open();

					if (ptSw->hPlugin == NULL) {
						VDR_ERR_MSG("[%s(%d) [ERROR] LOAD \n", __func__, __LINE__);

						decoder_plugin_interface_Unload(ptSw->hPlugin_IF);
						ptSw->hPlugin_IF = NULL;

						bRet = false;
					} else {
						ptResource->ptResourceContext = ptSw;
					}

					vdec_handle = vdec_alloc_instance(&vdec_info, VDEC_CODEC_MAX);
					if (vdec_handle != NULL) {
						ptSw->vdec_handle = vdec_handle;
						bRet = true;
					} else {
						bRet = false;
					}
				}

				if (bRet == false) {
					VDR_FREE(ptSw);
					ptSw = NULL;
				}
			}
		}
	} else {
		bRet = false;
	}
#else
	bRet = false;
#endif
	return bRet;
}

void vdr_sw_destory_resource(VD_RESOURCE_T *ptResource)
{
#if defined(TCC_VPU_V3_INCLUDE)
	if (ptResource != NULL) {
		if (ptResource->ptResourceContext != NULL) {
			int buf_idx;
			VD_SW_T *ptSw = NULL;

			VDR_CAST(ptSw, ptResource->ptResourceContext);

			for(buf_idx =0; buf_idx < ptSw->decoded_buf_maxcnt; buf_idx++) {
				cdk_sys_free_virtual_addr( ptSw->decoded_virtAddr[buf_idx], ptSw->decoded_buf_size);
				ptSw->decoded_virtAddr[buf_idx] = 0u;
			}

			vdec_release_instance(ptSw->vdec_handle);

			if (ptSw->ptPluginDesc != NULL) {
				(void)ptSw->ptPluginDesc->close(ptSw->hPlugin);
			}

			if (ptSw->hPlugin_IF != NULL) {
				decoder_plugin_interface_Unload(ptSw->hPlugin_IF);
			}

			VDR_FREE(ptResource->ptResourceContext);
		}
	}
#endif
}

bool vdr_sw_init_resource(VD_RESOURCE_T *ptResource, const VideoDecoder_InitConfig_T *ptInit)
{
	bool ret = false;
#if defined(TCC_VPU_V3_INCLUDE)
	if (ptResource != NULL) {
		int iVal = 0;
  		unsigned int buf_idx;

		VD_SW_T *ptSw = NULL;

		vdec_handle_h vdec_handle;
		vdec_mem_alloc_t inout_param;

		enum vdec_return vdec_ret = VDEC_RETURN_SUCCESS;

		VDR_CAST(ptSw, ptResource->ptResourceContext);
		VDR_CAST(vdec_handle, ptSw->vdec_handle);

		ptSw->uiWidth = ((ptInit->uiWidth + 15u) >> 4u) << 4u;
		ptSw->uiHeight = ((ptInit->uiHeight + 15u) >> 4u) << 4u;
		ptSw->decoded_buf_curIdx = 0;
		ptSw->decoded_buf_size = (ptSw->uiWidth) * (ptSw->uiHeight) * 1.5;
		ptSw->decoded_buf_size = ALIGN_BUFF(ptSw->decoded_buf_size, ALIGN_LEN);

		ptSw->decoded_buf_maxcnt = (int)DEFAULT_FRAME_BUF_CNT;

		inout_param.request_size = (ptSw->decoded_buf_size) * (ptSw->decoded_buf_maxcnt);

		if (vdec_alloc_memory(vdec_handle, &inout_param) < 0 ) {
			VDR_ERR_MSG( "[SW-WMV12,Err] vdec_vpu pInst->decoded[PA] alloc failed \n");
			ret = false;
			return ret;
		}

		for(buf_idx=0; buf_idx < ptSw->decoded_buf_maxcnt; buf_idx++)
		{
			ptSw->decoded_phyAddr[buf_idx] = inout_param.phy_addr + (ptSw->decoded_buf_size * buf_idx);

			ptSw->decoded_virtAddr[buf_idx] = (unsigned long *)cdk_sys_malloc_virtual_addr( (unsigned long *)ptSw->decoded_phyAddr[buf_idx], ptSw->decoded_buf_size, vdec_handle);
			if( ptSw->decoded_virtAddr[buf_idx] == 0u )
			{
				VDR_ERR_MSG( "[SW-WMV12,Err] vdec_vpu pInst->decoded_virtAddr[VA] alloc failed \n");
				ret = false;
				return ret;
			}

			//printf("OUT-Buffer %d ::   PA = %lx, VA = %lx, size = 0x%x!!\n",
			//	buf_idx, ptSw->decoded_phyAddr[buf_idx], ptSw->decoded_virtAddr[buf_idx],   ptSw->decoded_buf_size);
		}

		iVal = ptSw->ptPluginDesc->init(ptSw->hPlugin, ptInit);

		if (iVal != 0) {
			ret = false;
		}

		if (ptInit->eCodec != ptResource->eCodec) {
			VDR_ERR_MSG("[%s(%d) [ERROR] CODEC: %d, %d \n", __func__, __LINE__, (int)ptInit->eCodec, (int)ptResource->eCodec);
		}
	}
#endif

	return ret;
}

void vdr_sw_deinit_resource(VD_RESOURCE_T *ptResource)
{
	if (ptResource != NULL) {
		VD_SW_T *ptSw = NULL;

		VDR_CAST(ptSw, ptResource->ptResourceContext);
		(void)ptSw->ptPluginDesc->deinit(ptSw->hPlugin);
	}
}

int vdr_sw_decode(VD_RESOURCE_T *ptResource, const VideoDecoder_StreamInfo_T *ptStream, VideoDecoder_DecodingResult_T *ptDecodingResult)
{
	int iVal = 0;

	if ((ptResource != NULL) && (ptStream != NULL) && (ptDecodingResult != NULL)) {
		VD_SW_T *ptSw = NULL;
		VDR_CAST(ptSw, ptResource->ptResourceContext);

		unsigned int uiYPlaneSize = ptSw->uiWidth * ptSw->uiHeight;
		unsigned int uiUvPlaneSize = ptSw->uiWidth * ptSw->uiHeight / 4;

		ptDecodingResult->pucDispOut[VideoDecoder_Addr_PA][VideoDecoder_Comp_Y] = ptSw->decoded_phyAddr[ptSw->decoded_buf_curIdx];
		ptDecodingResult->pucDispOut[VideoDecoder_Addr_PA][VideoDecoder_Comp_U] = ptDecodingResult->pucDispOut[VideoDecoder_Addr_PA][VideoDecoder_Comp_Y] + uiYPlaneSize;
		ptDecodingResult->pucDispOut[VideoDecoder_Addr_PA][VideoDecoder_Comp_V] = ptDecodingResult->pucDispOut[VideoDecoder_Addr_PA][VideoDecoder_Comp_U] + uiUvPlaneSize;
		ptDecodingResult->pucDispOut[VideoDecoder_Addr_VA][VideoDecoder_Comp_Y] = ptSw->decoded_virtAddr[ptSw->decoded_buf_curIdx];
		ptDecodingResult->pucDispOut[VideoDecoder_Addr_VA][VideoDecoder_Comp_U] = ptDecodingResult->pucDispOut[VideoDecoder_Addr_VA][VideoDecoder_Comp_Y] + uiYPlaneSize;
		ptDecodingResult->pucDispOut[VideoDecoder_Addr_VA][VideoDecoder_Comp_V] = ptDecodingResult->pucDispOut[VideoDecoder_Addr_VA][VideoDecoder_Comp_U] + uiUvPlaneSize;

		iVal = ptSw->ptPluginDesc->decode(ptSw->hPlugin, ptStream->uiStreamLen, ptStream->pucStream, ptDecodingResult);

		ptSw->decoded_buf_curIdx++;

		if(ptSw->decoded_buf_curIdx >= ptSw->decoded_buf_maxcnt){
			ptSw->decoded_buf_curIdx = 0;
		}
	}

	return iVal;
}

void vdr_sw_decode_flush(VD_RESOURCE_T *ptResource)
{
	if (ptResource != NULL) {
		VD_SW_T *ptSw = NULL;

		VDR_CAST(ptSw, ptResource->ptResourceContext);

		ptSw->ptPluginDesc->set(ptSw->hPlugin, DP_Video_Config_Set_Flush, NULL);
	}
}

bool vdr_sw_decode_seq_header(VD_RESOURCE_T *ptResource, const VideoDecoder_SequenceHeaderInputParam_T *ptParam)
{
	bool bRet = true;

	if ((ptResource != NULL) && (ptParam != NULL)) {
		int iVal = 0;
		VD_SW_T *ptSw = NULL;

		DP_Video_Config_ExtraFrameCount_T tExtraFrameCount;
		DP_Video_Config_SequenceHeader_T tSequenceHeader;

		VDR_CAST(ptSw, ptResource->ptResourceContext);

		if (ptParam->uiNumOutputFrames < (UINT32_MAX / 2U)) {
			tExtraFrameCount.iExtraFrameCount = (int)DEFAULT_FRAME_BUF_CNT + (int)ptParam->uiNumOutputFrames;
		} else {
			tExtraFrameCount.iExtraFrameCount = (int)DEFAULT_FRAME_BUF_CNT;
		}

		iVal = ptSw->ptPluginDesc->set(ptSw->hPlugin, DP_Video_Config_Set_ExtraFrameCount, &tExtraFrameCount);

		if (iVal != 0) {
			bRet = false;
		} else {
			if (ptParam->uiStreamLen < (UINT32_MAX / 2U)) {
				tSequenceHeader.iStreamLen 	= (int)ptParam->uiStreamLen;
				tSequenceHeader.pucStream 	= ptParam->pucStream;

				iVal = ptSw->ptPluginDesc->set(ptSw->hPlugin, DP_Video_Config_Set_SequenceHeader, &tSequenceHeader);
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

int vdr_sw_release_frame(VD_RESOURCE_T *ptResource, int iDisplayIndex)
{
	int ret = 0;

	if (ptResource != NULL) {
		VD_SW_T *ptSw = NULL;

		DP_Video_Config_ReleaseFrame_T tReleaseFrame = {0, };

		VDR_CAST(ptSw, ptResource->ptResourceContext);

		//tReleaseFrame.iDisplayIndex = iDisplayIndex;
		//ret = ptSw->ptPluginDesc->set(ptSw->hPlugin, DP_Video_Config_Set_ReleaseFrame, &tReleaseFrame);
	}

	return ret;
}

unsigned int vdr_sw_CbCrInterleaveMode(VD_RESOURCE_T *ptResource)
{
	unsigned int ret = 0U;

	if (ptResource != NULL) {
		DP_Video_Config_CbCrInterleaveMode_T tCbCrInterleaveMode = {0, };
		VD_SW_T *ptSw = NULL;

		VDR_CAST(ptSw, ptResource->ptResourceContext);

		(void)ptSw->ptPluginDesc->get(ptSw->hPlugin, DP_Video_Config_Get_CbCrInterleaveMode, &tCbCrInterleaveMode);
		ret = (unsigned int)tCbCrInterleaveMode.bCbCrInterleaveMode;
	}

	return ret;
}