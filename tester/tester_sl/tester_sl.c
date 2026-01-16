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
#include <unistd.h>
#include <stdbool.h>

#include <glib.h>
#include <glib/gprintf.h>

#include "test_common.h"

#ifdef ENCODER_TEST_INCLUDE
#include "enc_test.h"
#endif
#ifdef DECODER_TEST_INCLUDE
#include "dec_test.h"
#endif

#define WORKING_FRAME_CNT (10)


#if 1
#define BASIC_DECODER_DRIVER "/dev/vpu_vdec"
#define BASIC_ENCODER_DRIVER "/dev/vpu_venc"
#else
// for the test
#define BASIC_DECODER_DRIVER "/tmp/vdec"
#define BASIC_ENCODER_DRIVER "/tmp/venc"
#endif

#if defined (TCC_805X_INCLUDE)
	#define SLT_CODEC_H265_CHECK_FILE "/dev/vpu_4k_d2_dev_mgr"
#elif defined(TCC_807X_INCLUDE)
	#define SLT_CODEC_H265_CHECK_FILE "/dev/vpu_vdec"
#else
	#define SLT_CODEC_H265_CHECK_FILE "/dev/hevc_dev_mgr"
#endif


typedef enum
{
	SLTester_Dec_NONE = 0,

#if defined(TCC_VPU_C7_INCLUDE) || defined(TCC_VPU_D6_INCLUDE)
	SLTester_Dec_H264_QCIF,
	SLTester_Dec_H264_FHD,
	#if (EXT_DEC_TEST == 1)
		SLTester_Dec_H263_FHD,
		SLTester_Dec_MPEG2_FHD,
		SLTester_Dec_MPEG4_FHD,
		SLTester_Dec_VP8_FHD,
		SLTester_Dec_VC1_FHD,
	#endif
#endif
#if defined(TCC_HEVC_INCLUDE) || defined(TCC_VPU_4K_D2_INCLUDE)
	SLTester_Dec_H265_FHD,
	#if (EXT_DEC_TEST == 1)
		SLTester_Dec_VP9_FHD,
	#endif
#endif
#if defined(TCC_JPU_C6_INCLUDE)
	SLTester_Dec_JPEG_FHD,
#endif

	SLTester_Dec_Max
} SLTester_Dec_Type_E;

typedef enum
{
	SLTester_Enc_NONE = 0,

#if defined(TCC_VPU_C7_INCLUDE) || defined(TCC_VPU_D6_INCLUDE)
	SLTester_Enc_H264_FHD,
#endif
#if defined(TCC_VPU_4K_E1_INCLUDE)
	SLTester_Enc_H265_FHD,
#endif
#if defined(TCC_JPU_C6_INCLUDE)
	SLTester_Enc_JPEG_FHD,
#endif

	SLTester_Enc_Max
} SLTester_Enc_Type_E;

typedef enum
{
	SLTester_Ret_OK = 0,
	SLTester_Ret_No_Device,

	SLTester_Ret_ERR,
	SLTester_Ret_ERR_HEVC,
	SLTester_Ret_ERR_ENC,
	SLTester_Ret_ERR_UNKNOWN,

	SLTester_Ret_Max
} SLTester_Ret_Type_E;

#ifdef ENCODER_TEST_INCLUDE
typedef struct
{
	bool bIsExit;

	VideoEncoder_Tester_Init_T *ptEncInit;
	VideoEncoder_Tester_T *ptEncTester;
	pthread_t hEncTestsThreads;
} SLTester_ExtEnc_Tester_T;
#endif

#ifdef DECODER_TEST_INCLUDE
static SLTester_Ret_Type_E sltest_get_dec_test_error(SLTester_Dec_Type_E eType);
static VID_Tester_Type_E sltest_get_dec_test_type(SLTester_Dec_Type_E eType);
static SLTester_Ret_Type_E sltest_decoder(void);
static bool sltest_is_dec_test_supported(SLTester_Dec_Type_E eType);
#endif

#ifdef ENCODER_TEST_INCLUDE
static SLTester_Ret_Type_E sltest_get_enc_test_error(SLTester_Enc_Type_E eType);
static VID_Tester_Type_E sltest_get_enc_test_type(SLTester_Enc_Type_E eType);
static SLTester_Ret_Type_E sltest_encoder(void);
static void *sltest_extra_enc_tests(void *param);
static bool sltest_is_enc_test_supported(SLTester_Enc_Type_E eType);
#endif


static SLTester_Ret_Type_E sltest_extra(void);
static SLTester_Ret_Type_E sltest_extra_807x(void);


int main(int argc, const char *argv[])
{
	int ret = -1;
	int retDec = -1;
	int retEnc = -1;
	int retExt = -1;

	long long llStart, llEnd, llDiff;

    llStart = vt_tools_get_time();

	(void)argc;
	(void)argv;
	vt_check_condition();

#if 1
	retExt = sltest_extra();
#else
	retExt = SLTester_Ret_No_Device;
#endif

	if (retExt < SLTester_Ret_ERR) {
#ifdef DECODER_TEST_INCLUDE
	#if 1
		retDec = (int)sltest_decoder();
	#else
		retDec = SLTester_Ret_No_Device;
	#endif
#else
	retDec = SLTester_Ret_No_Device;
#endif

		if (retDec == SLTester_Ret_No_Device) {
		#ifdef ENCODER_TEST_INCLUDE
			retEnc = sltest_encoder();
			ret = (int)retEnc;
		#else
			ret = SLTester_Ret_No_Device;
		#endif
		} else {
			ret = (int)retDec;
		}
	} else {
		ret = (int)retExt;
	}

	llEnd = vt_tools_get_time();
	llDiff = llEnd - llStart;

	TEST_COMMON_PRINT("[%s(%d)] ======================================== \n", __func__, __LINE__);
	TEST_COMMON_PRINT("[%s(%d)]  RESULT: %d \n", __func__, __LINE__, ret);
	TEST_COMMON_PRINT("[%s(%d)] ----------------------------------- \n", __func__, __LINE__);
	TEST_COMMON_PRINT("[%s(%d)]   - DEC: %d \n", __func__, __LINE__, (int)retDec);
	TEST_COMMON_PRINT("[%s(%d)]   - ENC: %d \n", __func__, __LINE__, (int)retEnc);
	TEST_COMMON_PRINT("[%s(%d)]   - EXT: %d \n", __func__, __LINE__, (int)retExt);
	TEST_COMMON_PRINT("[%s(%d)]   - TIME: %lldus \n", __func__, __LINE__, llDiff);
	TEST_COMMON_PRINT("[%s(%d)] ======================================== \n", __func__, __LINE__);

	return ret;
}

#ifdef ENCODER_TEST_INCLUDE
static bool sltest_is_enc_test_supported(SLTester_Enc_Type_E eType)
{
	bool bRet = true;

    return bRet;
}

static SLTester_Ret_Type_E sltest_get_enc_test_error(SLTester_Enc_Type_E eType)
{
	SLTester_Ret_Type_E eRet = VID_Tester_Type_None;

	switch (eType) {
	#if defined(TCC_VPU_C7_INCLUDE) | defined(TCC_VPU_D6_INCLUDE)
		case SLTester_Enc_H264_FHD:
			eRet = SLTester_Ret_ERR_ENC;
			TEST_ERROR_MSG("[%s(%d)] [ERROR] SLTester_Enc_H264_FHD: %d \n", __func__, __LINE__, (int)eRet);
			break;
	#endif

	#if defined(TCC_VPU_4K_E1_INCLUDE)
		case SLTester_Enc_H265_FHD:
			eRet = SLTester_Ret_ERR_ENC;
			TEST_ERROR_MSG("[%s(%d)] [ERROR] SLTester_Enc_H265_FHD: %d \n", __func__, __LINE__, (int)eRet);
			break;
	#endif

	#if defined(TCC_JPU_C6_INCLUDE)
		case SLTester_Enc_JPEG_FHD:
			eRet = SLTester_Ret_ERR_ENC;
			TEST_ERROR_MSG("[%s(%d)] [ERROR] SLTester_Enc_JPEG_FHD: %d \n", __func__, __LINE__, (int)eRet);
			break;
	#endif

		default:
			eRet = SLTester_Ret_ERR_UNKNOWN;
			TEST_ERROR_MSG("[%s(%d)] [ERROR] UNKNOWN: %d \n", __func__, __LINE__, (int)eRet);
			break;
	}

	return eRet;
}

static VID_Tester_Type_E sltest_get_enc_test_type(SLTester_Enc_Type_E eType)
{
	VID_Tester_Type_E eRet = VID_Tester_Type_None;

	switch (eType) {
	#if defined(TCC_VPU_C7_INCLUDE) | defined(TCC_VPU_D6_INCLUDE)
		case SLTester_Enc_H264_FHD:
			eRet = VID_Tester_Type_H264_FHD;
			break;
	#endif

	#if defined(TCC_VPU_4K_E1_INCLUDE)
		case SLTester_Enc_H265_FHD:
			eRet = VID_Tester_Type_H265_FHD;
			break;
	#endif

	#if defined(TCC_JPU_C6_INCLUDE)
		case SLTester_Enc_JPEG_FHD:
			eRet = VID_Tester_Type_JPEG_FHD;
			break;
	#endif

		default:
			eRet = VID_Tester_Type_H264_FHD;
			break;
	}

	return eRet;
}

static SLTester_Ret_Type_E sltest_encoder(void)
{
	SLTester_Ret_Type_E ret = SLTester_Ret_No_Device;

	if (access(BASIC_ENCODER_DRIVER, F_OK) == 0) {
		VideoEncoder_Tester_Init_T tEncInit[SLTester_Enc_Max] = {0, };
		VideoEncoder_Tester_T tEncTester[SLTester_Enc_Max] = {0, };

		for (int i = ((int)SLTester_Enc_NONE + 1); i < SLTester_Enc_Max; i++) {
			if (sltest_is_enc_test_supported((SLTester_Enc_Type_E)i) == true) {
				bool bError = false;
				long long llStart = 0;
				long long llEnd = 0;

				llStart = vt_tools_get_time();
				TEST_COMMON_PRINT("[%s(%d)] TEST: %d/%d \n", __func__, __LINE__, i, (int)sltest_get_enc_test_type(i));

				tEncInit[i].iMaxCnt 	= 3;
				tEncInit[i].eType 		= sltest_get_enc_test_type(i);
				tEncInit[i].iIndex 		= i;
				tEncInit[i].bShowPerf 	= false;

				if (tEncInit[i].eType != VID_Tester_Type_None) {
					bError = vet_run_test(&tEncInit[i], &tEncTester[i]);

					if (bError == true) {
						ret = sltest_get_enc_test_error(i);
						break;
					} else {
						ret = SLTester_Ret_OK;
					}
				} else {
					TEST_ERROR_MSG("[%s(%d)] ERROR: %d \n", __func__, __LINE__, i);
				}

				llEnd = vt_tools_get_time();
				TEST_COMMON_PRINT("[%s(%d)] TEST: %d // %lld \n", __func__, __LINE__, tEncInit[i].iMaxCnt, (llEnd - llStart));
			}
		}

		ret = (int)SLTester_Ret_OK;
	} else {
		TEST_COMMON_PRINT("[%s(%d)] %s \n", __func__, __LINE__, BASIC_ENCODER_DRIVER);
	}

	return ret;
}

static SLTester_Ret_Type_E sltest_extra_807x(void)
{
	SLTester_Ret_Type_E ret = SLTester_Ret_No_Device;

	if (access(BASIC_ENCODER_DRIVER, F_OK) == 0) {
		TEST_COMMON_PRINT("[%s(%d)] \n", __func__, __LINE__);

		SLTester_ExtEnc_Tester_T tSLEncTester[2] = {0, };

		VideoEncoder_Tester_Init_T tEncInit[2] = {0, };
		VideoEncoder_Tester_T tEncTester[2] = {0, };

		tEncInit[0].iMaxCnt 	= 5;
		tEncInit[0].eType 		= VID_Tester_Type_H265_FHD;
		tEncInit[0].iIndex 		= 0;

		tEncTester[0].bIsRunning = false;

		tSLEncTester[0].ptEncInit		= &tEncInit[0];
		tSLEncTester[0].ptEncTester 	= &tEncTester[0];

		tEncInit[1].iMaxCnt 	= 3;
		tEncInit[1].eType 		= VID_Tester_Type_H265_FHD;
		tEncInit[1].iIndex 		= 1;

		tEncTester[1].bIsRunning = false;

		tSLEncTester[1].ptEncInit		= &tEncInit[1];
		tSLEncTester[1].ptEncTester 	= &tEncTester[1];

		(void)pthread_create(&tSLEncTester[0].hEncTestsThreads, NULL, sltest_extra_enc_tests, &tSLEncTester[0]);
		(void)pthread_create(&tSLEncTester[1].hEncTestsThreads, NULL, sltest_extra_enc_tests, &tSLEncTester[1]);

		(void)usleep(20 * 1000);

		(void)pthread_join(tSLEncTester[0].hEncTestsThreads, NULL);
		(void)pthread_join(tSLEncTester[1].hEncTestsThreads, NULL);

		TEST_COMMON_PRINT("[%s(%d)] TEST: %d, %d \n", __func__, __LINE__, (int)tEncTester[0].eEncError, (int)tEncTester[1].eEncError);

		if ((tEncTester[0].eEncError == VideoEncoder_Error_None) && (tEncTester[1].eEncError == VideoEncoder_Error_None)) {
			ret = SLTester_Ret_OK;
		} else {
			ret = SLTester_Ret_ERR_ENC;
		}
	} else {
		TEST_COMMON_PRINT("[%s(%d)] %s \n", __func__, __LINE__, BASIC_ENCODER_DRIVER);
	}

	return ret;
}

static void *sltest_extra_enc_tests(void *param)
{
	SLTester_ExtEnc_Tester_T *ptExtEncTester = (SLTester_ExtEnc_Tester_T *)param;

	if (ptExtEncTester != NULL) {
		bool bError = false;

		VideoEncoder_Tester_Init_T *ptEncInit 	= ptExtEncTester->ptEncInit;
		VideoEncoder_Tester_T *ptEncTester 		= ptExtEncTester->ptEncTester;

		if ((ptEncInit != NULL) && (ptEncTester != NULL)) {
			TEST_COMMON_PRINT("[%s(%d)] \n", __func__, __LINE__);
			bError = vet_run_test(ptEncInit, ptEncTester);
		}
	}

	return NULL;
}
#endif

#ifdef DECODER_TEST_INCLUDE
static bool sltest_is_dec_test_supported(SLTester_Dec_Type_E eType)
{
	bool bRet = true;

	if (eType == SLTester_Dec_H265_FHD) {
		if (0 != access(SLT_CODEC_H265_CHECK_FILE, F_OK)) {
			bRet = false;
		}
	}

    return bRet;
}

static SLTester_Ret_Type_E sltest_get_dec_test_error(SLTester_Dec_Type_E eType)
{
	SLTester_Ret_Type_E eRet = VID_Tester_Type_None;

	switch (eType) {
	#if defined(TCC_VPU_C7_INCLUDE) | defined(TCC_VPU_D6_INCLUDE)
		case SLTester_Dec_H264_QCIF:
			eRet = SLTester_Ret_ERR;
			TEST_ERROR_MSG("[%s(%d)] [ERROR] SLTester_Dec_H264_QCIF: %d \n", __func__, __LINE__, (int)eRet);
			break;

		case SLTester_Dec_H264_FHD:
			eRet = SLTester_Ret_ERR;
			TEST_ERROR_MSG("[%s(%d)] [ERROR] SLTester_Dec_H264_FHD: %d \n", __func__, __LINE__, (int)eRet);
			break;

		#if (EXT_DEC_TEST == 1)
			case SLTester_Dec_H263_FHD:
				eRet = SLTester_Ret_ERR;
				TEST_ERROR_MSG("[%s(%d)] [ERROR] SLTester_Dec_H263_FHD: %d \n", __func__, __LINE__, (int)eRet);
				break;
			case SLTester_Dec_MPEG2_FHD:
				eRet = SLTester_Ret_ERR;
				TEST_ERROR_MSG("[%s(%d)] [ERROR] SLTester_Dec_MPEG2_FHD: %d \n", __func__, __LINE__, (int)eRet);
				break;
			case SLTester_Dec_MPEG4_FHD:
				eRet = SLTester_Ret_ERR;
				TEST_ERROR_MSG("[%s(%d)] [ERROR] SLTester_Dec_MEPG4_FHD: %d \n", __func__, __LINE__, (int)eRet);
				break;
			case SLTester_Dec_VP8_FHD:
				eRet = SLTester_Ret_ERR;
				TEST_ERROR_MSG("[%s(%d)] [ERROR] SLTester_Dec_VP8_FHD: %d \n", __func__, __LINE__, (int)eRet);
				break;
			case SLTester_Dec_VC1_FHD:
				eRet = SLTester_Ret_ERR;
				TEST_ERROR_MSG("[%s(%d)] [ERROR] SLTester_Dec_VC1_FHD: %d \n", __func__, __LINE__, (int)eRet);
				break;
		#endif
	#endif

	#if defined(TCC_HEVC_INCLUDE) || defined(TCC_VPU_4K_D2_INCLUDE)
		case SLTester_Dec_H265_FHD:
			eRet = SLTester_Ret_ERR_HEVC;
			TEST_ERROR_MSG("[%s(%d)] [ERROR] SLTester_Dec_H265_FHD: %d \n", __func__, __LINE__, (int)eRet);
			break;

		#if (EXT_DEC_TEST == 1)
			case SLTester_Dec_VP9_FHD:
				eRet = SLTester_Ret_ERR;
				TEST_ERROR_MSG("[%s(%d)] [ERROR] SLTester_Dec_VP9_FHD: %d \n", __func__, __LINE__, (int)eRet);
				break;
		#endif
	#endif

	#if defined(TCC_JPU_C6_INCLUDE)
		case SLTester_Dec_JPEG_FHD:
			eRet = SLTester_Ret_ERR;
			TEST_ERROR_MSG("[%s(%d)] [ERROR] SLTester_Dec_JPEG_FHD: %d \n", __func__, __LINE__, (int)eRet);
			break;
	#endif

		default:
			eRet = SLTester_Ret_ERR_UNKNOWN;
			TEST_ERROR_MSG("[%s(%d)] [ERROR] UNKNOWN: %d \n", __func__, __LINE__, (int)eRet);
			break;
	}

	return eRet;
}

static VID_Tester_Type_E sltest_get_dec_test_type(SLTester_Dec_Type_E eType)
{
	VID_Tester_Type_E eRet = VID_Tester_Type_None;

	switch (eType) {
	#if defined(TCC_VPU_C7_INCLUDE) || defined(TCC_VPU_D6_INCLUDE)
		case SLTester_Dec_H264_QCIF:
			eRet = VID_Tester_Type_H264_QCIF;
			break;

		case SLTester_Dec_H264_FHD:
			eRet = VID_Tester_Type_H264_FHD;
			break;
		#if (EXT_DEC_TEST == 1)
			case SLTester_Dec_H263_FHD:
				eRet = VID_Tester_Type_H263_FHD;
				break;
			case SLTester_Dec_MPEG2_FHD:
				eRet = VID_Tester_Type_MPEG2_FHD;
				break;
			case SLTester_Dec_MPEG4_FHD:
				eRet = VID_Tester_Type_MPEG4_FHD;
				break;
			case SLTester_Dec_VP8_FHD:
				eRet = VID_Tester_Type_VP8_FHD;
				break;
			case SLTester_Dec_VC1_FHD:
				eRet = VID_Tester_Type_VC1_FHD;
				break;
		#endif
	#endif

	#if defined(TCC_HEVC_INCLUDE) || defined(TCC_VPU_4K_D2_INCLUDE)
		case SLTester_Dec_H265_FHD:
			eRet = VID_Tester_Type_H265_FHD;
			break;
		#if (EXT_DEC_TEST == 1)
			case SLTester_Dec_VP9_FHD:
				eRet = VID_Tester_Type_VP9_FHD;
				break;
		#endif
	#endif

	#if defined(TCC_JPU_C6_INCLUDE)
		case SLTester_Dec_JPEG_FHD:
			eRet = VID_Tester_Type_JPEG_FHD;
			break;
	#endif

		default:
			eRet = VID_Tester_Type_H264_FHD;
			break;
	}

	return eRet;
}

static SLTester_Ret_Type_E sltest_decoder(void)
{
	SLTester_Ret_Type_E ret = SLTester_Ret_No_Device;

	if (access(BASIC_DECODER_DRIVER, F_OK) == 0) {
		#ifdef DECODER_TEST_INCLUDE
		VideoDecoder_Tester_Init_T tDecInit[SLTester_Dec_Max] = {0, };
		VideoDecoder_Tester_T tDecTester[SLTester_Dec_Max] = {0, };

		for (int i = ((int)SLTester_Dec_NONE + 1); i < SLTester_Dec_Max; i++) {
			if (sltest_is_dec_test_supported((SLTester_Dec_Type_E)i) == true) {
				bool bError = false;
				long long llStart = 0;
				long long llEnd = 0;

				llStart = vt_tools_get_time();
				TEST_COMMON_PRINT("[%s(%d)] TEST: %d/%d \n", __func__, __LINE__, i, (int)sltest_get_dec_test_type(i));

				tDecInit[i].eType 		= sltest_get_dec_test_type(i);
				tDecInit[i].iMaxCnt 	= 3;
				if (SLTester_Dec_H264_QCIF == (SLTester_Dec_Type_E)i) {
					tDecInit[i].iMaxCnt 	= 6;
				}
				tDecInit[i].iIndex 		= i;
				tDecInit[i].bShowPerf 	= false;

				if (tDecInit[i].eType != VID_Tester_Type_None) {
					bError = vdt_run_test(&tDecInit[i], &tDecTester[i]);

					if (bError == true) {
						ret = sltest_get_dec_test_error(i);
						break;
					} else {
						ret = SLTester_Ret_OK;
					}
				} else {
					TEST_ERROR_MSG("[%s(%d)] ERROR: %d \n", __func__, __LINE__, i);
				}

				llEnd = vt_tools_get_time();
				TEST_COMMON_PRINT("[%s(%d)] TEST: %d // %lld \n", __func__, __LINE__, tDecInit[i].iMaxCnt, (llEnd - llStart));
			}
		}
		#endif
	} else {
		TEST_COMMON_PRINT("[%s(%d)] %s \n", __func__, __LINE__, BASIC_DECODER_DRIVER);
	}

	return ret;
}
#endif

static SLTester_Ret_Type_E sltest_extra(void)
{
	SLTester_Ret_Type_E ret = SLTester_Ret_No_Device;

	#if defined (TCC_807X_INCLUDE)
	ret = sltest_extra_807x();
	#endif

	return ret;
}