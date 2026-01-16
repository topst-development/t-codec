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

#ifndef VIDEO_DECODER_RESOURCE_VPU_V3_H
#define VIDEO_DECODER_RESOURCE_VPU_V3_H


#include "video_decode_resource.h"


#if defined(TCC_VPU_V3_INCLUDE)
#include "vdec_v3.h"
#endif


bool vdr_vpu_v3_create_resource(VD_RESOURCE_T *ptResource, VideoDecoder_Codec_E eCodec);
void vdr_vpu_v3_destory_resource(VD_RESOURCE_T *ptResource);
bool vdr_vpu_v3_init_resource(VD_RESOURCE_T *ptResource, const VideoDecoder_InitConfig_T *ptInit);
void vdr_vpu_v3_deinit_resource(VD_RESOURCE_T *ptResource);

int vdr_vpu_v3_release_frame(VD_RESOURCE_T *ptResource, int iDisplayIndex);
int vdr_vpu_v3_decode(VD_RESOURCE_T *ptResource, const VideoDecoder_StreamInfo_T *ptStream, VideoDecoder_DecodingResult_T *ptDecodingResult);
bool vdr_vpu_v3_decode_seq_header(VD_RESOURCE_T *ptResource, const VideoDecoder_SequenceHeaderInputParam_T *ptParam);
void vdr_vpu_v3_decode_flush(VD_RESOURCE_T *ptResource);


#endif	// VIDEO_DECODER_RESOURCE_VPU_V3_H