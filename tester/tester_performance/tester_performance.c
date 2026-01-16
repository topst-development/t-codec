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


#define PERF_ENC_TESTER_MAX (10)


typedef enum
{
	Perf_Tester_Input_Type_App = 0,
	Perf_Tester_Input_Type_Test_Type,
	Perf_Tester_Input_Type_Max
} Perf_Tester_Input_Type_E;

typedef enum
{
	Perf_Tester_Test_Type_Enc = 0,
	Perf_Tester_Test_Type_Dec,
	Perf_Tester_Test_Type_Max
} Perf_Tester_Test_Type_E;

#ifdef ENCODER_TEST_INCLUDE
typedef struct
{
	int iTesterIdx;
	int iTesterCnt;
	VideoEncoder_Tester_Init_T *ptEncInit[PERF_ENC_TESTER_MAX];
	VideoEncoder_Tester_T *ptEncTester[PERF_ENC_TESTER_MAX];
	pthread_t hEncTestsThreads[PERF_ENC_TESTER_MAX];
} Perf_Enc_Tester_T;
#endif


#ifdef ENCODER_TEST_INCLUDE
static int perf_run_enc_test_case();
static void *perf_run_enc_test(void *param);

#ifdef TCC_807X_INCLUDE
static int tcc807x_run_enc_test();
static int tcc807x_run_enc_case_01();
static int tcc807x_run_enc_case_02();
#endif
#endif

#ifdef DECODER_TEST_INCLUDE
static int perf_run_dec_test();
#endif


int main(int argc, const char *argv[])
{
	int ret = 0;
	int iTestType = -1;
	Perf_Tester_Test_Type_E eType = Perf_Tester_Test_Type_Enc;

	(void)argc;
	(void)argv;

	TEST_COMMON_PRINT("========================================================== \n");
	TEST_COMMON_PRINT(" TEST STARTS!: %d.%d.%d \n", TEST_MAJOR_VER, TEST_MINOR_VER, TEST_PATACH_VER);
	TEST_COMMON_PRINT("========================================================== \n");

	if (argc > (int)Perf_Tester_Input_Type_Test_Type) {
		iTestType = atoi(argv[(int)Perf_Tester_Input_Type_Test_Type]);
	}

	if ((iTestType != -1) && ((iTestType > -1) && (iTestType < (int)Perf_Tester_Test_Type_Max))) {
		eType = (Perf_Tester_Test_Type_E)iTestType;
	}

	if (eType == Perf_Tester_Test_Type_Enc) {
	#ifdef ENCODER_TEST_INCLUDE
		ret = perf_run_enc_test_case();
	#else
		TEST_COMMON_PRINT("ERROR: NOT SUPPORTED(ENC)");
	#endif
	} else if (eType == Perf_Tester_Test_Type_Dec) {
	#ifdef DECODER_TEST_INCLUDE
		ret = perf_run_dec_test();
	#else
		TEST_COMMON_PRINT("ERROR: NOT SUPPORTED(DEC)");
	#endif
	} else {
		TEST_COMMON_PRINT("ERROR: NOT SUPPORTED");
	}

	TEST_COMMON_PRINT("========================================================== \n");
	TEST_COMMON_PRINT(" TEST ENDS!: %d \n", ret);
	TEST_COMMON_PRINT("========================================================== \n");

	return ret;
}

#ifdef ENCODER_TEST_INCLUDE
static int perf_run_enc_test_case()
{
	int ret = -1;
	TEST_COMMON_PRINT("[%s(%d)] \n", __func__, __LINE__);

	vet_set_video_memory(NULL, false);

#ifdef TCC_807X_INCLUDE
	ret = tcc807x_run_enc_test();
#endif

	vet_set_video_memory(NULL, true);

	return ret;
}

static void *perf_run_enc_test(void *param)
{
	Perf_Enc_Tester_T *tPerfTester = (Perf_Enc_Tester_T *)param;

	if (tPerfTester != NULL) {

		int iTesterIdx = tPerfTester->iTesterIdx;


		VideoEncoder_Tester_Init_T *ptEncInit 	= tPerfTester->ptEncInit[iTesterIdx];
		VideoEncoder_Tester_T *ptEncTester 		= tPerfTester->ptEncTester[iTesterIdx];

		if ((ptEncInit != NULL) && (ptEncTester != NULL)) {
			TEST_COMMON_PRINT("[%s(%d)] RUN: %d \n", __func__, __LINE__, iTesterIdx);
			(void)vet_run_test(ptEncInit, ptEncTester);
		}

		TEST_COMMON_PRINT("[%s(%d)] EXIT: %d \n", __func__, __LINE__, iTesterIdx);
	}

	return NULL;
}

#ifdef TCC_807X_INCLUDE
static int tcc807x_run_enc_case_01()
{
	//  encoding H.265 FHD@30 X 4 and H.264 FHD@30 X 1

	#define D5_ENC_CASE_01_MAX (5)
	int ret = 0;

	Perf_Enc_Tester_T tPerfTester = {0, };
	VideoEncoder_Tester_Init_T tEncInit[D5_ENC_CASE_01_MAX] = {0, };
	VideoEncoder_Tester_T tEncTester[D5_ENC_CASE_01_MAX] = {0, };

	long long llTestStart = 0;
	long long llTestEnd = 0;
	long long llTestDiff = 0;

	llTestStart = vt_tools_get_time();

	TEST_COMMON_PRINT("[%s(%d)] \n", __func__, __LINE__);

	tPerfTester.iTesterCnt 	= D5_ENC_CASE_01_MAX;

	for (int i = 0; i < (int)D5_ENC_CASE_01_MAX; i++) {
		tEncInit[i].iMaxCnt 	= 30 * 30;
		tEncInit[i].eType 		= VID_Tester_Type_H265_FHD;
		tEncInit[i].iIndex 		= i;

		tEncTester[i].llExpAvrEncDiff = 33000;
	}

	tEncInit[D5_ENC_CASE_01_MAX - 1].eType = VID_Tester_Type_H264_FHD;

	for (int i = 0; i < (int)D5_ENC_CASE_01_MAX; i++) {
		tEncInit[i].bShowPerf 		= false;
		tEncTester[i].bIsRunning 	= false;

		tPerfTester.iTesterIdx 		= i;
		tPerfTester.ptEncInit[i] 	= &tEncInit[i];
		tPerfTester.ptEncTester[i] 	= &tEncTester[i];

		(void)pthread_create(&tPerfTester.hEncTestsThreads[i], NULL, perf_run_enc_test, &tPerfTester);
		(void)usleep(20 * 1000);
	}

	for (int i = 0; i < (int)D5_ENC_CASE_01_MAX; i++) {
		(void)pthread_join(tPerfTester.hEncTestsThreads[i], NULL);
	}

	llTestEnd = vt_tools_get_time();
	llTestDiff = llTestEnd - llTestStart;

	for (int i = 0; i < (int)D5_ENC_CASE_01_MAX; i++) {
		TEST_COMMON_PRINT("[%s(%d)] [%d(%d, %d)] [%lld < %lld], %d \n", __func__, __LINE__, i, tEncInit[i].eType, (int)tEncTester[i].eEncError,
				tPerfTester.ptEncTester[i]->llAvrEncDiff, tPerfTester.ptEncTester[i]->llExpAvrEncDiff, llTestDiff);

		if ((tEncTester[i].eEncError != VideoDecoder_ErrorNone) || (tPerfTester.ptEncTester[i]->llAvrEncDiff > tPerfTester.ptEncTester[i]->llExpAvrEncDiff)) {
			ret = -1;

			break;
		}
	}

	if (ret == -1) {
		TEST_ERROR_MSG("[%s(%d)] ERROR: CASE 01 \n", __func__, __LINE__);

	}

	return ret;
}

static int tcc807x_run_enc_case_02()
{
	//  encoding H.265 UHD@30, QHD@30, UHD@5 by each encoder module
	#define D5_ENC_CASE_02_MAX (6)
	int ret = 0;

	Perf_Enc_Tester_T tPerfTester = {0, };
	VideoEncoder_Tester_Init_T tEncInit[D5_ENC_CASE_02_MAX] = {0, };
	VideoEncoder_Tester_T tEncTester[D5_ENC_CASE_02_MAX] = {0, };

	long long llTestStart = 0;
	long long llTestEnd = 0;
	long long llTestDiff = 0;

	llTestStart = vt_tools_get_time();

	TEST_COMMON_PRINT("[%s(%d)] \n", __func__, __LINE__);

	tEncInit[0].iMaxCnt 	= 30 * 30;
	tEncInit[0].eType 		= VID_Tester_Type_H265_UHD;

	tEncTester[0].llExpAvrEncDiff = 33000;

	#if (D5_ENC_CASE_02_MAX > 1)
	tEncInit[1].iMaxCnt 	= 30 * 30;
	tEncInit[1].eType 		= VID_Tester_Type_H265_UHD;

	tEncTester[1].llExpAvrEncDiff = 33000;
	#endif

	#if (D5_ENC_CASE_02_MAX > 2)
	tEncInit[2].iMaxCnt 	= 30 * 30;
	tEncInit[2].eType 		= VID_Tester_Type_H265_QHD;

	tEncTester[2].llExpAvrEncDiff = 33000;
	#endif

	#if (D5_ENC_CASE_02_MAX > 3)
	tEncInit[3].iMaxCnt 	= 30 * 30;
	tEncInit[3].eType 		= VID_Tester_Type_H265_QHD;

	tEncTester[3].llExpAvrEncDiff = 33000;
	#endif

	#if (D5_ENC_CASE_02_MAX > 4)
	tEncInit[4].iMaxCnt 	= 5 * 30;
	tEncInit[4].eType 		= VID_Tester_Type_H265_UHD;

	tEncTester[4].llExpAvrEncDiff = 200000;
	#endif

	#if (D5_ENC_CASE_02_MAX > 5)
	tEncInit[5].iMaxCnt 	= 7 * 30;
	tEncInit[5].eType 		= VID_Tester_Type_H265_UHD;

	tEncTester[5].llExpAvrEncDiff = 200000;
	#endif

	for (int i = 0; i < (int)D5_ENC_CASE_02_MAX; i++) {
		tEncInit[i].iIndex 		= i;
		tEncInit[i].bShowPerf 	= false;

		tPerfTester.iTesterIdx 	= i;
		tEncTester[i].bIsRunning = false;

		tPerfTester.ptEncInit[i] 	= &tEncInit[i];
		tPerfTester.ptEncTester[i] 	= &tEncTester[i];

		(void)pthread_create(&tPerfTester.hEncTestsThreads[i], NULL, perf_run_enc_test, &tPerfTester);
		(void)usleep(20 * 1000);
	}

	for (int i = 0; i < (int)D5_ENC_CASE_02_MAX; i++) {
		(void)pthread_join(tPerfTester.hEncTestsThreads[i], NULL);
	}

	llTestEnd = vt_tools_get_time();
	llTestDiff = llTestEnd - llTestStart;

	for (int i = 0; i < (int)D5_ENC_CASE_02_MAX; i++) {
		TEST_COMMON_PRINT("[%s(%d)] [%d(%d, %d)] [%lld < %lld], %d \n", __func__, __LINE__, i, tEncInit[i].eType, (int)tEncTester[i].eEncError,
				tPerfTester.ptEncTester[i]->llAvrEncDiff, tPerfTester.ptEncTester[i]->llExpAvrEncDiff, llTestDiff);

		if ((tEncTester[i].eEncError != VideoDecoder_ErrorNone) || (tPerfTester.ptEncTester[i]->llAvrEncDiff > tPerfTester.ptEncTester[i]->llExpAvrEncDiff)) {
			ret = -1;

			break;
		}
	}

	if (ret == -1) {
		TEST_ERROR_MSG("[%s(%d)] ERROR: CASE 02 \n", __func__, __LINE__);

	}

	return ret;
}

static int tcc807x_run_enc_test()
{
	int ret = 0;
	TEST_COMMON_PRINT("[%s(%d)] \n", __func__, __LINE__);

	long long llTestStart = 0;
	long long llTestEnd = 0;
	long long llTestDiff = 0;

	llTestStart = vt_tools_get_time();

	ret = tcc807x_run_enc_case_01();

	if (ret == 0) {
		ret = tcc807x_run_enc_case_02();
	}

	llTestEnd = vt_tools_get_time();
	llTestDiff = llTestEnd - llTestStart;

	TEST_COMMON_PRINT("[%s(%d)] %lld \n", __func__, __LINE__, llTestDiff);

	return ret;
}
#endif
#endif

#ifdef DECODER_TEST_INCLUDE
static int perf_run_dec_test()
{
	TEST_COMMON_PRINT("[%s(%d)] \n", __func__, __LINE__);
}
#endif