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

#ifndef TCC_SW_COMMON__
#define TCC_SW_COMMON__

#ifdef __cplusplus
extern "C" {
#endif

#define VDEC_INIT						(0)	//!< init
#define VDEC_DEC_SEQ_HEADER	(1)	//!< seq
#define VDEC_DECODE					(2)	//!< decode
#define VDEC_BUF_FLAG_CLEAR	(3)	//!< display buffer flag clear
#define VDEC_CLOSE					(4)	//!< close
#define VDEC_FINISH					(5)	//!< the end of decoding
#define VDEC_DEC_FLUSH_OUTPUT	(6)	//!< flush delayed output frame
#define VDEC_GET_RING_BUFFER_STATUS		(7)
#define VDEC_FILL_RING_BUFFER					(8) //!< Fill the ring buffer
#define VDEC_UPDATE_WRITE_BUFFER_PTR	(9)
#define VDEC_GET_INITIAL_INFO_FOR_STREAMING_MODE_ONLY	(10)
#define VDEC_GET_INTERMEDIATE_BUF_INFO	(11)
#define VDEC_SW_RESET					(12)
#define VDEC_GET_OUTPUT_INFO	(13)

typedef int (*DEC_FUNC)( int iOpCode, unsigned long* pHandle, void* pParam1, void* pParam2 );

typedef int fnCdkSwDec (int iOpCode, unsigned long* pHandle, void* pParam1, void* pParam2 );

#ifdef __cplusplus
}
#endif

#endif /*TCC_AUDIO_COMMON__*/
