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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>

#include <sys/ioctl.h>

#include <dlfcn.h>
#include <memory.h>

#include <TU_JP_Lib_C_Std.h>

#ifdef INCLUDE_WMV78_DEC
#include "wmv78dec/TCC_WMV78_DEC.h"
#include "wmv78dec/TCC_WMV78_DEC_Huff_table.h"
#endif

#if defined(USE_COMMON_KERNEL_LOCATION)
#if defined(TCC_VPU_D6_INCLUDE)
#include <TCC_VPU_D6.h>
#else
#include <TCC_VPU_C7_CODEC.h>
#endif //TCC_VPU_D6_INCLUDE
#include <tcc_vpu_ioctl.h>
#else //USE_COMMON_KERNEL_LOCATION
#if defined(TCC_VPU_D6_INCLUDE)
#include <mach/TCC_VPU_D6.h>
#else
#include <mach/TCC_VPU_C7_CODEC.h>
#endif //TCC_VPU_D6_INCLUDE
#include <mach/tcc_vpu_ioctl.h>
#endif //USE_COMMON_KERNEL_LOCATION


#include <decoder_plugin.h>
#include <decoder_plugin_video.h>
#include <video_decoder.h>
#include <tcc_sw_common.h>

#define CODEC_WMV_DEC_LIB_NAME	"libtccwmv78dec.so"

typedef struct
{
	int iMinStreamSize;

	unsigned long hDecoder;

	void *hLib;

	fnCdkSwDec *gExtDecFunc;

	unsigned char* gsWMV78CurYFrameAddress;
	unsigned char* gsWMV78CurUFrameAddress;
	unsigned char* gsWMV78CurVFrameAddress;
	unsigned char* gsWMV78Ref0YFrameAddress;
	unsigned char* gsWMV78Ref0UFrameAddress;
	unsigned char* gsWMV78Ref0VFrameAddress;

	int32_t             gsWMV78FrameSize;
	int32_t             gsWMV78NCFrameSize;
	WMV78_HANDLE		gsWMV78DecHandle;
	WMV78_INIT			gsWMV78DecInit;
	WMV78_INPUT			gsWMV78DecInput;
	WMV78_OUTPUT		gsWMV78DecOutput;

	unsigned int uiWidth;
	unsigned int uiHeight;


	codec_addr_t decoded_phyAddr[10];
	codec_addr_t decoded_virtAddr[10];
	uint32_t decoded_buf_maxcnt;
	uint32_t decoded_buf_size;
	uint32_t decoded_buf_curIdx;

	FILE *file;

	int codec_format;

	bool bFirstFrame;
} DEC_Plugin_WMV_T;

//static int decoder_plugin_wmv_AllocMemory(DEC_Plugin_WMV_T *ptPlugin);
//static int decoder_plugin_wmv_FreeMemory(DEC_Plugin_WMV_T *ptPlugin);
static int decoder_plugin_wmv_DecodeSequenceHeader(DEC_Plugin_WMV_T *ptPlugin, DP_Video_Config_SequenceHeader_T *ptSequenceHeader);

static DEC_PLUGIN_H decoder_plugin_wmv_Open(void);
static int decoder_plugin_wmv_Close(DEC_PLUGIN_H hPlugin);
static int decoder_plugin_wmv_Init(DEC_PLUGIN_H hPlugin, const VideoDecoder_InitConfig_T *ptInit);
static int decoder_plugin_wmv_Deinit(DEC_PLUGIN_H hPlugin);
static int decoder_plugin_wmv_Decode(DEC_PLUGIN_H hPlugin, unsigned int uiStreamLen, const unsigned char *pucStream, void *pvDecodedStream);
static int decoder_plugin_wmv_Set(DEC_PLUGIN_H hPlugin, unsigned int uiId, void *pvStructure);
static int decoder_plugin_wmv_Get(DEC_PLUGIN_H hPlugin, unsigned int uiId, void *pvStructure);

static int SF_WMV_LoadLibrary(DEC_Plugin_WMV_T *ptPlugin, const char *pstrLibName)
{
	int iRetVal;

	DPV_FUNC_LOG();

	ptPlugin->hLib = dlopen(pstrLibName , RTLD_LAZY | RTLD_GLOBAL); //RTLD_LAZY | RTLD_GLOBAL, RTLD_LAZY=0x00001 RTLD_GLOBAL=0x00100

	if(ptPlugin->hLib != NULL)
	{	
		ptPlugin->gExtDecFunc = dlsym(ptPlugin->hLib, "Video_Proc");

		if(ptPlugin->gExtDecFunc  == NULL)
		{
			DPV_DETAIL_MSG("[WMV] dlsym failed! - %s\n", pstrLibName);

			(void)dlclose(ptPlugin->hLib);
			ptPlugin->hLib = NULL;

			iRetVal = -1;
		}
		else
		{
			DPV_ERROR_MSG("[WMV] %s Loaded\n", pstrLibName);

			iRetVal = 0;
		}
	}
	else
	{
		DPV_ERROR_MSG("[WMV] dlopen failed! - %s: %s\n", pstrLibName,  dlerror());
		iRetVal = -1;
	}

	return iRetVal;
}

static void SF_WMV_UnloadLibrary(DEC_Plugin_WMV_T *ptPlugin)
{
	DPV_FUNC_LOG();

	if(ptPlugin->hLib != NULL)
	{
		(void)dlclose(ptPlugin->hLib);
		ptPlugin->hLib = NULL;
	}
}

static DEC_PLUGIN_H decoder_plugin_wmv_Open(void)
{
	int iVal;

	DPV_FUNC_LOG();

	DEC_Plugin_WMV_T *ptPlugin = (DEC_Plugin_WMV_T *)DecPlugin_CastAddr_VOID_UINTPTR(g_malloc(sizeof(DEC_Plugin_WMV_T)));
	
	if (ptPlugin != NULL)
	{
		(void)memset(ptPlugin, 0, sizeof(DEC_Plugin_WMV_T));

		iVal = SF_WMV_LoadLibrary(ptPlugin, CODEC_WMV_DEC_LIB_NAME);
	}

	return (DEC_PLUGIN_H)ptPlugin;
}

static int decoder_plugin_wmv_Close(DEC_PLUGIN_H hPlugin)
{
	DEC_Plugin_WMV_T *ptPlugin = (DEC_Plugin_WMV_T *)DecPlugin_CastAddr_VOID_UINTPTR(hPlugin);

	DPV_FUNC_LOG();

	if(ptPlugin != NULL)
	{
      if ( ptPlugin->gsWMV78DecInit.m_pHeapAddress != NULL )
	  {
        g_free(ptPlugin->gsWMV78DecInit.m_pHeapAddress);
      }
      if ( ptPlugin->gsWMV78DecOutput.m_pDecodedData != NULL )
	  {
        g_free(ptPlugin->gsWMV78DecOutput.m_pDecodedData);
      }
      if ( ptPlugin->gsWMV78DecInit.m_pCurFrameAddress != NULL )
	  {
        g_free(ptPlugin->gsWMV78DecInit.m_pCurFrameAddress);
      }
      if ( ptPlugin->gsWMV78DecInit.m_pRef0FrameAddress != NULL )
	  {
        g_free(ptPlugin->gsWMV78DecInit.m_pRef0FrameAddress);
      }
		SF_WMV_UnloadLibrary(ptPlugin);
	}
	return 0;
}

static int decoder_plugin_wmv_Init(DEC_PLUGIN_H hPlugin, const VideoDecoder_InitConfig_T *ptInit)
{
	int iRetVal = 0;

	DPV_FUNC_LOG();

	DEC_Plugin_WMV_T *ptPlugin = (DEC_Plugin_WMV_T *)DecPlugin_CastAddr_VOID_UINTPTR(hPlugin);

	if (ptPlugin != NULL)
	{
		uint32_t ChromaSize;

 		unsigned int temp_uiSize;

		ptPlugin->uiWidth = ((ptInit->uiWidth + 15u) >> 4u) << 4u;
		ptPlugin->uiHeight =((ptInit->uiHeight + 15u) >> 4u) << 4u;

		ptPlugin->gsWMV78DecInit.m_iWidth  = ptPlugin->uiWidth;
		ptPlugin->gsWMV78DecInit.m_iHeight = ptPlugin->uiHeight;

    	ChromaSize = ((ptPlugin->uiWidth) * (ptPlugin->uiHeight))>>2u;
    	temp_uiSize = ChromaSize * 6u;

		ptPlugin->gsWMV78NCFrameSize = temp_uiSize;
		ptPlugin->gsWMV78FrameSize = ((ptPlugin->uiWidth) * (ptPlugin->uiHeight));

		ptPlugin->gsWMV78CurYFrameAddress = ((unsigned char*)g_malloc((uint32_t)ptPlugin->gsWMV78NCFrameSize));
		ptPlugin->gsWMV78CurUFrameAddress  = ((unsigned char*)&ptPlugin->gsWMV78CurYFrameAddress[ptPlugin->gsWMV78FrameSize]);
		ptPlugin->gsWMV78CurVFrameAddress  = ((unsigned char*)&ptPlugin->gsWMV78CurUFrameAddress[ChromaSize]);

		ptPlugin->gsWMV78Ref0YFrameAddress = ((unsigned char*)g_malloc((uint32_t)ptPlugin->gsWMV78NCFrameSize));
		ptPlugin->gsWMV78Ref0UFrameAddress = ((unsigned char*)&ptPlugin->gsWMV78Ref0YFrameAddress[ptPlugin->gsWMV78FrameSize]);
		ptPlugin->gsWMV78Ref0VFrameAddress = ((unsigned char*)&ptPlugin->gsWMV78Ref0UFrameAddress[ChromaSize]);

		ptPlugin->gsWMV78DecInit.m_iFourCC     	= ptInit->m_iFourCC ;
		ptPlugin->gsWMV78DecInit.m_pHeapAddress    = (unsigned char*)g_malloc((uint32_t)sizeof(unsigned char)*200*1024);
		ptPlugin->gsWMV78DecInit.m_pHuff_tbl_address = (unsigned char*)WMV78_Huff_table;
		ptPlugin->gsWMV78DecInit.m_pCurFrameAddress  = (tYUV420Frame_WMV*)g_malloc((uint32_t)sizeof(tYUV420Frame_WMV));
		ptPlugin->gsWMV78DecInit.m_pRef0FrameAddress = (tYUV420Frame_WMV*)g_malloc((uint32_t)sizeof(tYUV420Frame_WMV));

		ptPlugin->gsWMV78DecInit.m_pCurFrameAddress->m_pucYPlane   = (unsigned char*)ptPlugin->gsWMV78CurYFrameAddress;
		ptPlugin->gsWMV78DecInit.m_pCurFrameAddress->m_pucUPlane   = (unsigned char*)ptPlugin->gsWMV78CurUFrameAddress;
		ptPlugin->gsWMV78DecInit.m_pCurFrameAddress->m_pucVPlane   = (unsigned char*)ptPlugin->gsWMV78CurVFrameAddress;
		ptPlugin->gsWMV78DecInit.m_pRef0FrameAddress->m_pucYPlane    = (unsigned char*)ptPlugin->gsWMV78Ref0YFrameAddress;
		ptPlugin->gsWMV78DecInit.m_pRef0FrameAddress->m_pucUPlane    = (unsigned char*)ptPlugin->gsWMV78Ref0UFrameAddress;
		ptPlugin->gsWMV78DecInit.m_pRef0FrameAddress->m_pucVPlane    = (unsigned char*)ptPlugin->gsWMV78Ref0VFrameAddress;
		ptPlugin->gsWMV78DecOutput.m_pDecodedData = (tYUV420Frame_WMV*)g_malloc((uint32_t)sizeof(tYUV420Frame_WMV));

		ptPlugin->gsWMV78DecInit.m_sCallbackFunc.m_pMalloc  = malloc;
		ptPlugin->gsWMV78DecInit.m_sCallbackFunc.m_pFree    = free;
		ptPlugin->gsWMV78DecInit.m_sCallbackFunc.m_pMemcpy  = memcpy;
		ptPlugin->gsWMV78DecInit.m_sCallbackFunc.m_pMemset  = memset;
		ptPlugin->gsWMV78DecInit.m_sCallbackFunc.m_pRealloc = realloc;
		ptPlugin->gsWMV78DecInit.m_sCallbackFunc.m_pMemmove = memmove;
	}
	return iRetVal;
}

static int decoder_plugin_wmv_Deinit(DEC_PLUGIN_H hPlugin)
{
	int iRetVal;

	DPV_FUNC_LOG();

	DEC_Plugin_WMV_T *ptPlugin = (DEC_Plugin_WMV_T *)DecPlugin_CastAddr_VOID_UINTPTR(hPlugin);

	return iRetVal;
}

static int decoder_plugin_wmv_Decode(DEC_PLUGIN_H hPlugin, unsigned int uiStreamLen, const unsigned char *pucStream, void *pvDecodedStream)
{
	int iRetVal = 0;

	DPV_FUNC_LOG();
	
	DEC_Plugin_WMV_T *ptPlugin = (DEC_Plugin_WMV_T *)DecPlugin_CastAddr_VOID_UINTPTR(hPlugin);
	VideoDecoder_DecodingResult_T *ptDecodingResult = (VideoDecoder_DecodingResult_T *)DecPlugin_CastAddr_VOID_UINTPTR(pvDecodedStream);

    ptPlugin->gsWMV78DecInput.m_iPacketBuffSize = uiStreamLen;
	ptPlugin->gsWMV78DecInput.m_pPacketBuff = pucStream;
    
	if (ptPlugin->gsWMV78DecInput.m_iPacketBuffSize == 0)
    {
      printf( "[SW-WMV12] END_OF_FILE \n");
    }
	
	iRetVal = ptPlugin->gExtDecFunc(VDEC_DECODE, &ptPlugin->gsWMV78DecHandle, &ptPlugin->gsWMV78DecInput, &ptPlugin->gsWMV78DecOutput);

	if (iRetVal == RETCODE_SUCCESS) 
	{
		memcpy(
			ptDecodingResult->pucDispOut[VideoDecoder_Addr_VA][VideoDecoder_Comp_Y], 
			ptPlugin->gsWMV78DecOutput.m_pDecodedData->m_pucYPlane, 
			ptPlugin->gsWMV78FrameSize*1.5*sizeof(unsigned char));
	
		ptDecodingResult->iDecodedIdx       = 0;
		ptDecodingResult->iDispOutIdx       = 0;
		ptDecodingResult->iDecodingStatus   = 1;
		ptDecodingResult->iOutputStatus     = 1;
		ptDecodingResult->bInterlaced		= 0;
		ptDecodingResult->uiWidth			= ptPlugin->uiWidth;
		ptDecodingResult->uiHeight			= ptPlugin->uiHeight;
		ptDecodingResult->bIsInsertFrame 	= true;
		ptDecodingResult->bIsFrameOut 		= true;
	}
	else 
	{
		iRetVal	= 1;
	}
	return iRetVal;
}

static int decoder_plugin_wmv_Set(DEC_PLUGIN_H hPlugin, unsigned int uiId, void *pvStructure)
{
	int iRetVal = 0;
	DPV_FUNC_LOG();

	DP_Video_Config_E eConfig = (DP_Video_Config_E)DP_Video_Config_None;
	DEC_Plugin_WMV_T *ptPlugin = NULL;

	if ((uiId > (unsigned int)DP_Video_Config_None) && (uiId <= (unsigned int)DP_Video_Config_Get_CbCrInterleaveMode)) {
		eConfig = (DP_Video_Config_E)uiId;
	}
	DPV_CAST(ptPlugin, hPlugin);

	switch (eConfig) {
		case DP_Video_Config_Set_ExtraFrameCount: {
			DP_Video_Config_ExtraFrameCount_T *ptExtraFrameCount = NULL;

			DPV_CHECK_STR_LOG("DP_Video_Config_Set_ExtraFrameCount");
			break;
		}

		case DP_Video_Config_Set_Flush: {
			DPV_CHECK_STR_LOG("DP_Video_Config_Set_Flush");
			break;
		}

		case DP_Video_Config_Set_VPU_Clock: {
			DPV_CHECK_STR_LOG("DP_Video_Config_Set_VPU_Clock");
			break;
		}

		case DP_Video_Config_Set_SequenceHeader: {
			DP_Video_Config_SequenceHeader_T *ptSequenceHeader = NULL;
			DPV_CHECK_STR_LOG("DP_Video_Config_Set_SequenceHeader");
			DPV_CAST(ptSequenceHeader, pvStructure);
			
			iRetVal = decoder_plugin_wmv_DecodeSequenceHeader(ptPlugin, ptSequenceHeader);
			break;
		}

		case DP_Video_Config_Set_ReleaseFrame: {
			DP_Video_Config_ReleaseFrame_T *ptReleaseFrame = NULL;
			break;
		}

		default: {
			DPV_DONOTHING(0);
			break;
		}
	}

	return iRetVal;
}

static int decoder_plugin_wmv_Get(DEC_PLUGIN_H hPlugin, unsigned int uiId, void *pvStructure)
{
	int iRetVal = 0;
	

	return iRetVal;
}

static int decoder_plugin_wmv_DecodeSequenceHeader(DEC_Plugin_WMV_T *ptPlugin, DP_Video_Config_SequenceHeader_T *ptSequenceHeader)
{
	int iRetVal = 0;

	DPV_FUNC_LOG();

	ptPlugin->gsWMV78DecInit.m_iExtraDataLen = ptSequenceHeader->iStreamLen;
	ptPlugin->gsWMV78DecInit.m_pExtraData = ((unsigned char*)g_malloc((uint32_t) ptSequenceHeader->iStreamLen));

	if (ptPlugin->gsWMV78DecInit.m_pExtraData != NULL) 
	{
		(void)memcpy(ptPlugin->gsWMV78DecInit.m_pExtraData, ptSequenceHeader->pucStream, ptPlugin->gsWMV78DecInit.m_iExtraDataLen);
	}

	iRetVal = ptPlugin->gExtDecFunc(VDEC_INIT, &ptPlugin->gsWMV78DecHandle, &ptPlugin->gsWMV78DecInit, NULL);

	return iRetVal;
}

DECODER_PLUGIN_DEFINE(
	"wmv",
	decoder_plugin_wmv_Open,
	decoder_plugin_wmv_Close,
	decoder_plugin_wmv_Init,
	decoder_plugin_wmv_Deinit,
	decoder_plugin_wmv_Decode,
	decoder_plugin_wmv_Set,
	decoder_plugin_wmv_Get)
