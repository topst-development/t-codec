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


#include <time.h>
#include <fcntl.h>
#include <sys/mman.h>

#include "test_common.h"
#include "vid_test_tools.h"


void vt_check_condition(void)
{
	TEST_COMMON_PRINT("[%s(%d)] ======================================== \n", __func__, __LINE__);

	#if defined (KERNEL_V4_INCLUDE)
	TEST_COMMON_PRINT("[%s(%d)] KERNEL_V4_INCLUDE \n", __func__, __LINE__);
	#endif

	#if defined (TCC_807X_INCLUDE)
	TEST_COMMON_PRINT("[%s(%d)] TCC_807X_INCLUDE \n", __func__, __LINE__);
	#endif

	#if defined (TCC_805X_INCLUDE)
	TEST_COMMON_PRINT("[%s(%d)] TCC_805X_INCLUDE \n", __func__, __LINE__);
	#endif

	#if defined (TCC_803X_INCLUDE)
	TEST_COMMON_PRINT("[%s(%d)] TCC_803X_INCLUDE \n", __func__, __LINE__);
	#endif

	#if defined (TCC_802X_INCLUDE)
	TEST_COMMON_PRINT("[%s(%d)] TCC_802X_INCLUDE \n", __func__, __LINE__);
	#endif

	#if defined (TCC_897X_INCLUDE)
	TEST_COMMON_PRINT("[%s(%d)] TCC_897X_INCLUDE \n", __func__, __LINE__);
	#endif

	#if defined (TCC_JPU_C6_INCLUDE)
	TEST_COMMON_PRINT("[%s(%d)] TCC_JPU_C6_INCLUDE \n", __func__, __LINE__);
	#endif

	#if defined (TCC_VPU_C7_INCLUDE)
	TEST_COMMON_PRINT("[%s(%d)] TCC_VPU_C7_INCLUDE \n", __func__, __LINE__);
	#endif

	#if defined (TCC_VPU_D6_INCLUDE)
	TEST_COMMON_PRINT("[%s(%d)] TCC_VPU_D6_INCLUDE \n", __func__, __LINE__);
	#endif

	#if defined (TCC_HEVC_INCLUDE)
	TEST_COMMON_PRINT("[%s(%d)] TCC_HEVC_INCLUDE \n", __func__, __LINE__);
	#endif

	#if defined (TCC_VPU_4K_D2_INCLUDE)
	TEST_COMMON_PRINT("[%s(%d)] TCC_VPU_4K_D2_INCLUDE \n", __func__, __LINE__);
	#endif

	#if defined (TCC_VPU_4K_E1_INCLUDE)
	TEST_COMMON_PRINT("[%s(%d)] TCC_VPU_4K_E1_INCLUDE \n", __func__, __LINE__);
	#endif

	#if defined (SUPPORT_4K_VIDEO)
	TEST_COMMON_PRINT("[%s(%d)] SUPPORT_4K_VIDEO \n", __func__, __LINE__);
	#endif

	#if defined (TCC_VPU_LEGACY_INCLUDE)
	TEST_COMMON_PRINT("[%s(%d)] TCC_VPU_LEGACY_INCLUDE \n", __func__, __LINE__);
	#endif

	#if defined (TCC_VPU_V3_INCLUDE)
	TEST_COMMON_PRINT("[%s(%d)] TCC_VPU_V3_INCLUDE \n", __func__, __LINE__);
	#endif

	#if defined (ENCODER_TEST_INCLUDE)
	TEST_COMMON_PRINT("[%s(%d)] ENCODER_TEST_INCLUDE \n", __func__, __LINE__);
	#endif

	#if defined (DECODER_TEST_INCLUDE)
	TEST_COMMON_PRINT("[%s(%d)] DECODER_TEST_INCLUDE \n", __func__, __LINE__);
	#endif

	TEST_COMMON_PRINT("[%s(%d)] ======================================== \n", __func__, __LINE__);
}

long long vt_tools_get_time(void)
{
	long long ret_time;
	struct timespec now;

	(void)clock_gettime(CLOCK_MONOTONIC, &now);
	ret_time = (now.tv_sec * 1000000L) + (now.tv_nsec / 1000);

	return ret_time;
}

void vt_write_a_result(TUCR_Handle_T *ptTUCRHandle, char *strMainCat, char *strSubCat, int iError)
{
	#ifdef CSV_REPORT_INCLUDE
	TUCR_Set_T tReportSet = {0, };

	tReportSet.iIsFailed = iError;
	(void)strcpy(tReportSet.strMainCat, strMainCat);
	(void)strcpy(tReportSet.strSubCat, strSubCat);
	tucr_set_a_test_case_result(ptTUCRHandle, &tReportSet);
	#else
	(void)ptTUCRHandle;
	(void)strMainCat;
	(void)strSubCat;
	(void)iError;
	#endif
}

int vt_alloc_phy_mem(VT_PhyMem_T *ptPhyMemInfo)
{
	int iRet = 0;
	int iMemFd = -1;

	iMemFd = open("/dev/mem", (int)((unsigned int)O_RDWR | (unsigned int)O_NDELAY));

	if (iMemFd >= 0) {
		void *ptrMmap = mmap(NULL, (size_t)ptPhyMemInfo->ulMemSize, (int)((unsigned int)PROT_READ | (unsigned int)PROT_WRITE), MAP_SHARED, iMemFd, ptPhyMemInfo->ulAddress);

		if (ptrMmap == -1) {
			ptPhyMemInfo->ptrBufferVa = NULL;
			iRet = -1;
		} else {
			ptPhyMemInfo->ptrBufferVa = ptrMmap;
		}

		close(iMemFd);
	}

	return iRet;
}

void vt_free_phy_mem(VT_PhyMem_T *ptPhyMemInfo)
{
	if ((ptPhyMemInfo->ptrBufferVa != NULL) && (ptPhyMemInfo->ulMemSize > 0)) {
		(void)munmap(ptPhyMemInfo->ptrBufferVa, ptPhyMemInfo->ulMemSize);
		ptPhyMemInfo->ptrBufferVa = NULL;
	}
}

unsigned char *vt_malloc_input_mem(int idx, int width, int height)
{
	unsigned char *pucRetMem = NULL;

	int iResolution = width * height;
	int iBufferSize = (iResolution * 3) / 2;

	#if defined (TCC_VPU_V3_INCLUDE)
	VT_PhyMem_T tPhyMemInfo = {0, };

	tPhyMemInfo.ulMemSize = iBufferSize;
	tPhyMemInfo.ulAddress = vt_get_phy_mem_offset(idx, width, height);

	#if 0
	pucRetMem = (unsigned char *)g_malloc(sizeof(unsigned char) * (unsigned int)iBufferSize);
	#else
	if (vt_alloc_phy_mem(&tPhyMemInfo) != -1) {
		pucRetMem = tPhyMemInfo.ptrBufferVa;
	}
	#endif
	#else
	pucRetMem = (unsigned char *)g_malloc(sizeof(unsigned char) * (unsigned int)iBufferSize);
	#endif

	return pucRetMem;
}

void vt_free_input_mem(unsigned char *pucMem)
{
	#if defined (TCC_VPU_V3_INCLUDE)
	;
	#else
	g_free(pucMem);
	#endif
}

long vt_get_phy_mem_offset(int idx, int width, int height)
{
	long lOffset = 0;
	long lBaseAddr = 0;
	long lMemSize = 0;

	int iMAXSize = vt_get_total_max_mem_size();
	int iUHDSize = vt_get_total_uhd_mem_size();
	int iQHDSize = vt_get_total_qhd_mem_size();
	int iFHDSize = vt_get_total_fhd_mem_size();
	int iHDSize = vt_get_total_hd_mem_size();

	int iResolution = 0;
	int iBufferSize = 0;

	int iIdxOffset = 0;

	if ((width == TEST_COMMON_FHD_WIDTH) && (height == TEST_COMMON_FHD_HEIGHT)) {
		height = TEST_COMMON_FHD_HEIGHT + 8;
	}

	iResolution = width * height;
	iBufferSize = (iResolution * 3) / 2;

	iIdxOffset = iBufferSize * (idx - 1);

	vt_get_vrm_video_info(&lBaseAddr, &lMemSize);

	if ((width == TEST_COMMON_MAX_WIDTH) && (height == TEST_COMMON_MAX_HEIGHT)) {
		lOffset = lBaseAddr + iMAXSize + iIdxOffset;
	} else if ((width == TEST_COMMON_UHD_WIDTH) && (height == TEST_COMMON_UHD_HEIGHT)) {
		lOffset = lBaseAddr + iIdxOffset;

		#if 0
		TEST_ERROR_MSG("[%s(%d)] UHD \n", __func__, __LINE__);
		TEST_ERROR_MSG("[%s(%d)]  - [%d] %ld: (%ld, %ld) \n", __func__, __LINE__, idx, lOffset, lBaseAddr, iIdxOffset);
		TEST_ERROR_MSG("[%s(%d)]  - [%d] %ld:  \n", __func__, __LINE__, idx, lBaseAddr + iUHDSize);
		#endif
	} else if ((width == TEST_COMMON_QHD_WIDTH) && (height == TEST_COMMON_QHD_HEIGHT)) {
		lOffset = lBaseAddr + iMAXSize + iUHDSize + iIdxOffset;
	} else if ((width == TEST_COMMON_FHD_WIDTH) && (height == (TEST_COMMON_FHD_HEIGHT + 8))) {
		lOffset = lBaseAddr + iMAXSize + iUHDSize + iQHDSize + iIdxOffset;
	} else {
		lOffset = lBaseAddr + iMAXSize + iUHDSize + iFHDSize + iIdxOffset;
	}

	return lOffset;
}

void vt_get_vrm_video_info(long *plBaseAddr, long *plMemSize)
{
	#define POPEN_BUFF_SIZE (1024)
	#define POPEN_STR_SIZE (16)

	char strSystemComm[] = "cat /proc/vrm  | grep \"video\" | grep -v \"video_\"";

	FILE *fp = popen(strSystemComm, "r");

	if (NULL != fp) {
		char strBaseAddr[POPEN_STR_SIZE];
		char strVirtAddr[POPEN_STR_SIZE];
		char strVirtAddr2[POPEN_STR_SIZE];
		char strSize[POPEN_STR_SIZE];
		char strUsed[POPEN_STR_SIZE];
		char strFlags[POPEN_STR_SIZE];
		char strRef[POPEN_STR_SIZE];
		char strShare[POPEN_STR_SIZE];
		char strName[POPEN_STR_SIZE];

		long llBaseAddr = 0;
		long llSize = 0;

		fscanf(fp, "%s %s %s %s %s %s %s %s %s", strBaseAddr, strVirtAddr, strVirtAddr2, strSize, strUsed, strFlags, strRef, strShare, strName);

		llBaseAddr = strtol(strBaseAddr, NULL, POPEN_STR_SIZE);
		llSize = strtol(strSize, NULL, POPEN_STR_SIZE);

		*plBaseAddr = llBaseAddr;
		*plMemSize = llSize;

		pclose(fp);
	} else {
		TEST_ERROR_MSG("[%s(%d)] ERROR: %s \n", __func__, __LINE__, strSystemComm);
	}
}

int vt_get_total_video_mem_size()
{
	int iMAXSize = vt_get_total_max_mem_size();
	int iUHDSize = vt_get_total_uhd_mem_size();
	int iQHDSize = vt_get_total_qhd_mem_size();
	int iFHDSize = vt_get_total_fhd_mem_size();
	int iHDSize = vt_get_total_hd_mem_size();

	int iTotalMemSize = iMAXSize + iUHDSize + iQHDSize + iFHDSize + iHDSize;

	return iTotalMemSize;
}

int vt_get_total_max_mem_size()
{
	int iRes = TEST_COMMON_MAX_WIDTH * TEST_COMMON_MAX_HEIGHT;
	int iSize = ((iRes * 3) / 2) * 1;

	return iSize;
}

int vt_get_total_uhd_mem_size()
{
	int iRes = TEST_COMMON_UHD_WIDTH * TEST_COMMON_UHD_HEIGHT;
	int iSize = ((iRes * 3) / 2) * TEST_COMMON_MAX_MEM_BUFFER_CNT;

	return iSize;
}

int vt_get_total_qhd_mem_size()
{
	int iRes = TEST_COMMON_QHD_WIDTH * TEST_COMMON_QHD_HEIGHT;
	int iSize = ((iRes * 3) / 2) * TEST_COMMON_MAX_MEM_BUFFER_CNT;

	return iSize;
}

int vt_get_total_fhd_mem_size()
{
	int iRes = TEST_COMMON_FHD_WIDTH * (TEST_COMMON_FHD_HEIGHT + 8);
	int iSize = ((iRes * 3) / 2) * TEST_COMMON_MAX_MEM_BUFFER_CNT;

	return iSize;
}

int vt_get_total_hd_mem_size()
{
	int iRes = TEST_COMMON_HD_WIDTH * TEST_COMMON_HD_HEIGHT;
	int iSize = ((iRes * 3) / 2) * TEST_COMMON_MAX_MEM_BUFFER_CNT;

	return iSize;
}
