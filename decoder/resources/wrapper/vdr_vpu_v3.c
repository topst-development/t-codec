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


#include "vdec_v3.h"
#include "vdr_vpu_v3.h"


static enum vdec_codec_id vdr_vpu_v3_get_vpu_codec_id(VideoDecoder_Codec_E eCodec);


bool vdr_vpu_v3_create_resource(VD_RESOURCE_T *ptResource, VideoDecoder_Codec_E eCodec)
{
	bool bRet = true;

	vdec_info_t vdec_info;
	vdec_handle_h vdec_handle;
	enum vdec_codec_id eCodecID = vdr_vpu_v3_get_vpu_codec_id(eCodec);
	char str_env_log_level[] = "ENV_VDEC_TEST_LOG_LEVEL";
	char* strLogLevel = getenv(str_env_log_level);

	if (strLogLevel != NULL) {
		unsigned int loglevel = 0U;
		loglevel = atoi(strLogLevel);
		VDR_MSG("[%s:%d] dec log level:%d, strLogLevel:%s\n", __FUNCTION__, __LINE__, loglevel, strLogLevel);
		vdec_set_log_level(loglevel);
	}

	vdec_handle = vdec_alloc_instance(&vdec_info, eCodecID);
	if (vdec_handle != NULL) {
		ptResource->ptResourceContext = vdec_handle;
		bRet = true;
	} else {
		bRet = false;
	}

	return bRet;
}

void vdr_vpu_v3_destory_resource(VD_RESOURCE_T *ptResource)
{
	if (ptResource != NULL) {
		if (ptResource->ptResourceContext != NULL) {
			vdec_handle_h vdecc_handle;
			VDR_CAST(vdecc_handle, ptResource->ptResourceContext);

			vdec_release_instance(vdecc_handle);
		}
	}
}

bool vdr_vpu_v3_init_resource(VD_RESOURCE_T *ptResource, const VideoDecoder_InitConfig_T *ptInit)
{
	bool ret = false;

	if (ptResource != NULL) {
		vdec_handle_h vdec_handle;
		vdec_init_t vdec_init_info;
		enum vdec_return vdec_ret = VDEC_RETURN_SUCCESS;

		VDR_CAST(vdec_handle, ptResource->ptResourceContext);

		memset(&vdec_init_info, 0x00, sizeof(vdec_init_t));

		switch (ptInit->eCodec) {
			case VideoDecoder_Codec_MPEG2:
				vdec_init_info.codec_id = VDEC_CODEC_MPEG2;
			break;

			case VideoDecoder_Codec_MPEG4:
				vdec_init_info.codec_id = VDEC_CODEC_MPEG4;
			break;

			case VideoDecoder_Codec_H263:
				vdec_init_info.codec_id = VDEC_CODEC_H263;
			break;

			case VideoDecoder_Codec_H264:
				vdec_init_info.codec_id = VDEC_CODEC_AVC;
			break;

			case VideoDecoder_Codec_H265:
				vdec_init_info.codec_id = VDEC_CODEC_HEVC;
			break;

			case VideoDecoder_Codec_VP9:
				vdec_init_info.codec_id = VDEC_CODEC_VP9;
			break;

			case VideoDecoder_Codec_VP8:
				vdec_init_info.codec_id = VDEC_CODEC_VP8;
			break;

			case VideoDecoder_Codec_MJPEG:
				vdec_init_info.codec_id = VDEC_CODEC_MJPG;
			break;

			case VideoDecoder_Codec_VC1:
				vdec_init_info.codec_id = VDEC_CODEC_VC1;
			break;

			default:
				VDR_DONOTHING();
			break;
		}

		if (ptInit->tCompressMode.eMode == VideoDecoder_FrameBuffer_CompressMode_None) {
			if (ptInit->uiBitDepth == 0) { //8bit
				//vdec_init_info.output_format = VDEC_OUTPUT_LINEAR_10_TO_8_BIT_YUV420;
				if (ptInit->eOutColorFormat == VideoDecoder_Output_Format_YUV420) {
					VDR_MSG("[%s(%d) [CHECK] VDEC_OUTPUT_LINEAR_YUV420 \n", __func__, __LINE__);
					vdec_init_info.output_format = VDEC_OUTPUT_LINEAR_YUV420;
				} else {
					VDR_MSG("[%s(%d) [CHECK] VDEC_OUTPUT_LINEAR_NV12 \n", __func__, __LINE__);
					vdec_init_info.output_format = VDEC_OUTPUT_LINEAR_NV12;
				}
			} else {
				vdec_init_info.output_format = VDEC_OUTPUT_LINEAR_NV12;
			}

			// for NV12
			#if 0
			if (ptInit->uiBitDepth == 0) {  //8bit
				vdec_init_info.output_format = VDEC_OUTPUT_LINEAR_10_TO_8_BIT_NV12;
			} else {
				vdec_init_info.output_format = VDEC_OUTPUT_LINEAR_NV12;
			}
			#endif
		} else {	//VideoDecoder_FrameBuffer_CompressMode_MapConverter
			vdec_init_info.output_format = VDEC_OUTPUT_COMPRESSED_MAPCONV;
			VDR_MSG("[%s(%d) [CHECK] VDEC_OUTPUT_COMPRESSED_MAPCONV \n", __func__, __LINE__);
			//vdec_init_info.output_format = VDEC_OUTPUT_COMPRESSED_AFBC
		}

		if (ptInit->bNoBufferDelay == true) {
			VDR_MSG("[%s(%d) [CHECK] bNoBufferDelay \n", __func__, __LINE__);
			vdec_init_info.enable_no_buffer_delay = 1U;
		}

		vdec_init_info.enable_ringbuffer_mode = 0U;
		vdec_init_info.enable_dma_buf_id = 0U;
		vdec_init_info.enable_avc_field_display = 0U;
		vdec_init_info.max_support_width = ptInit->uiMax_resolution_width;
		vdec_init_info.max_support_height = ptInit->uiMax_resolution_height;

		if ((ptInit->uiMax_resolution_width != 0) && (ptInit->uiMax_resolution_height != 0)) {
			//vdec_init_info.enable_max_framebuffer = 1U;
		}

		if (ptInit->number_of_surface_frames < (UINT32_MAX / 2U)) {
			vdec_init_info.additional_frame_count = (int)DEFAULT_FRAME_BUF_CNT + (int)ptInit->number_of_surface_frames;
		} else {
			vdec_init_info.additional_frame_count = (int)DEFAULT_FRAME_BUF_CNT;
		}

		vdec_ret = vdec_init(vdec_handle, &vdec_init_info);
		if (vdec_ret == VDEC_RETURN_FAIL) {
			ret = false;
		} else {
			ret = true;
		}
	}

	return ret;
}

void vdr_vpu_v3_deinit_resource(VD_RESOURCE_T *ptResource)
{
	if (ptResource != NULL) {
		vdec_handle_h vdec_handle;

		VDR_CAST(vdec_handle, ptResource->ptResourceContext);

		(void)vdec_close(vdec_handle);
	}
}

int vdr_vpu_v3_decode(VD_RESOURCE_T *ptResource, const VideoDecoder_StreamInfo_T *ptStream, VideoDecoder_DecodingResult_T *ptDecodingResult)
{
	int iVal = 0;

	if ((ptResource != NULL) && (ptStream != NULL) && (ptDecodingResult != NULL)) {
		vdec_handle_h vdec_handle;
		enum vdec_return vdec_ret = VDEC_RETURN_SUCCESS;

		vdec_decode_input_t vdec_input;
		vdec_decode_output_t vdec_output;

		VDR_CAST(vdec_handle, ptResource->ptResourceContext);

		memset(&vdec_input, 0x00, sizeof(vdec_decode_input_t));
		memset(&vdec_output, 0x00, sizeof(vdec_decode_output_t));

		vdec_input.input_buffer = ptStream->pucStream;
		vdec_input.input_size = ptStream->uiStreamLen;
		vdec_input.skip_mode = VDEC_FRAMESKIP_AUTO;

		vdec_ret = vdec_decode(vdec_handle, &vdec_input, &vdec_output);
		if (vdec_ret == VDEC_RETURN_FAIL) {
			iVal = -1;
		} else {
			if (vdec_ret == VDEC_RETURN_SUCCESS) {
				vdec_decode_output_t* vpu_out = &vdec_output;

				if (vpu_out->display_status != VDEC_DISP_STAT_SUCCESS) {
					ptDecodingResult->bIsFrameOut = false;
				} else {
					ptDecodingResult->bIsFrameOut = true;
				}

				if (vpu_out->decoded_status != VDEC_STAT_SUCCESS)
				{
					ptDecodingResult->bIsInsertFrame = false;
				} else {
					ptDecodingResult->bIsInsertFrame = true;
				}

				ptDecodingResult->iDecodingStatus = vpu_out->decoded_status;
				ptDecodingResult->iOutputStatus = vpu_out->display_status;
				ptDecodingResult->iDecodedIdx = vpu_out->decoded_idx;
				ptDecodingResult->iDispOutIdx = vpu_out->display_idx;
				ptDecodingResult->bInterlaced = vpu_out->interlaced_frame;
				ptDecodingResult->bOddFieldFirst = (vpu_out->top_field_first == 1) ? 0: 1;
				ptDecodingResult->uiWidth = vpu_out->display_width;
				ptDecodingResult->uiHeight = vpu_out->display_height;
				ptDecodingResult->uiCropLeft = vpu_out->display_crop.left;
				ptDecodingResult->uiCropRight = vpu_out->display_crop.right;
				ptDecodingResult->uiCropTop = vpu_out->display_crop.top;
				ptDecodingResult->uiCropBottom = vpu_out->display_crop.bottom;
				ptDecodingResult->uiCropWidth = (vpu_out->display_crop.right - vpu_out->display_crop.left);
				ptDecodingResult->uiCropHeight = (vpu_out->display_crop.bottom - vpu_out->display_crop.top);
				ptDecodingResult->iSourceFormat = vpu_out->source_format;

				for (int i = 0; i < VDEC_ADDR_MAX; i++) {
					for (int j = 0; j < VDEC_COMP_MAX; j++) {
						ptDecodingResult->pucDispOut[i][j] = vdec_output.display_output[i][j];
					}
				}
			}

			if (ptResource->tCompressMode.eMode == VideoDecoder_FrameBuffer_CompressMode_MapConverter) {
				ptDecodingResult->tMapConvInfo.llCompressedY[VideoDecoder_Addr_PA] = vdec_output.compressed_output.compressed_y[VideoDecoder_Addr_PA];
				ptDecodingResult->tMapConvInfo.llCompressedY[VideoDecoder_Addr_K_VA] = vdec_output.compressed_output.compressed_y[VideoDecoder_Addr_K_VA];

				ptDecodingResult->tMapConvInfo.llCompressedCb[VideoDecoder_Addr_PA] = vdec_output.compressed_output.compressed_cb[VideoDecoder_Addr_PA];
				ptDecodingResult->tMapConvInfo.llCompressedCb[VideoDecoder_Addr_K_VA] = vdec_output.compressed_output.compressed_cb[VideoDecoder_Addr_K_VA];

				ptDecodingResult->tMapConvInfo.llFbcYOffsetAddr[VideoDecoder_Addr_PA] = vdec_output.compressed_output.fbc_y_offset_addr[VideoDecoder_Addr_PA];
				ptDecodingResult->tMapConvInfo.llFbcYOffsetAddr[VideoDecoder_Addr_K_VA] = vdec_output.compressed_output.fbc_y_offset_addr[VideoDecoder_Addr_K_VA];

				ptDecodingResult->tMapConvInfo.llFbcCOffsetAddr[VideoDecoder_Addr_PA] = vdec_output.compressed_output.fbc_c_offset_addr[VideoDecoder_Addr_PA];
				ptDecodingResult->tMapConvInfo.llFbcCOffsetAddr[VideoDecoder_Addr_K_VA] = vdec_output.compressed_output.fbc_c_offset_addr[VideoDecoder_Addr_K_VA];

				ptDecodingResult->tMapConvInfo.uiCompressionTableLumaSize = vdec_output.compressed_output.compression_table_luma_size;
				ptDecodingResult->tMapConvInfo.uiCompressionTableChromaSize = vdec_output.compressed_output.compression_table_chroma_size;

				ptDecodingResult->tMapConvInfo.uiLumaStride = vdec_output.compressed_output.luma_stride;
				ptDecodingResult->tMapConvInfo.uiChromaStride = vdec_output.compressed_output.chroma_stride;

				ptDecodingResult->tMapConvInfo.uiLumaBitDepth = vdec_output.compressed_output.luma_bit_depth;
				ptDecodingResult->tMapConvInfo.uiChromaBitDepth = vdec_output.compressed_output.chroma_bit_depth;

				ptDecodingResult->tMapConvInfo.uiFrameEndian = vdec_output.compressed_output.frame_endian;

				#if 0
				if (ptResource->eCodec == VideoDecoder_Codec_H265) {
					vdec_output.compressed_output.reserved[0] = 15;
				} else if (ptResource->eCodec == VideoDecoder_Codec_VP9) {
					vdec_output.compressed_output.reserved[0] = 16;
				} else {
					vdec_output.compressed_output.reserved[0] = 0;
				}
				#endif

				for (int i = 0; i < 17; i++) {
					ptDecodingResult->tMapConvInfo.uiReserved[i] = vdec_output.compressed_output.reserved[i];
				}
			}

			iVal = 0;
		}
	}

	return iVal;
}

void vdr_vpu_v3_decode_flush(VD_RESOURCE_T *ptResource)
{
	if (ptResource != NULL) {
		enum vdec_return vdec_ret = VDEC_RETURN_SUCCESS;
		vdec_handle_h vdec_handle;

		VDR_CAST(vdec_handle, ptResource->ptResourceContext);

		vdec_flush(vdec_handle);
	}
}

bool vdr_vpu_v3_decode_seq_header(VD_RESOURCE_T *ptResource, const VideoDecoder_SequenceHeaderInputParam_T *ptParam)
{
	bool bRet = true;

	if ((ptResource != NULL) && (ptParam != NULL)) {
		enum vdec_return vdec_ret = VDEC_RETURN_SUCCESS;
		vdec_handle_h vdec_handle;

		vdec_seqheader_input_t vdec_seq_input;
		vdec_seqheader_output_t vdec_seq_output;

		VDR_CAST(vdec_handle, ptResource->ptResourceContext);

		memset(&vdec_seq_input, 0x00, sizeof(vdec_seqheader_input_t));
		memset(&vdec_seq_output, 0x00, sizeof(vdec_seqheader_output_t));

		vdec_seq_input.input_buffer = ptParam->pucStream;
		vdec_seq_input.input_size = ptParam->uiStreamLen;

		vdec_ret = vdec_seq_header(vdec_handle, &vdec_seq_input, &vdec_seq_output);
		if (vdec_ret == VDEC_RETURN_SUCCESS) {
			bRet = true;
		} else {
			bRet = false;
		}
	}

	return bRet;
}

int vdr_vpu_v3_release_frame(VD_RESOURCE_T *ptResource, int iDisplayIndex)
{
	int ret = 0;

	if (ptResource != NULL) {
		enum vdec_return vdec_ret = VDEC_RETURN_SUCCESS;
		vdec_handle_h vdec_handle;
		vdec_buf_clear_t vdec_buf_clear_info;

		VDR_CAST(vdec_handle, ptResource->ptResourceContext);
		memset(&vdec_buf_clear_info, 0x00, sizeof(vdec_buf_clear_t));

		vdec_buf_clear_info.display_index = iDisplayIndex;
		vdec_buf_clear_info.dma_buf_id = -1;

		vdec_ret = vdec_buf_clear(vdec_handle, &vdec_buf_clear_info);
		if (vdec_ret == VDEC_RETURN_SUCCESS) {
			ret = 0;
		} else {
			ret = -1;
		}
	}

	return ret;
}

static enum vdec_codec_id vdr_vpu_v3_get_vpu_codec_id(VideoDecoder_Codec_E eCodec)
{
	enum vdec_codec_id vdec_codec = VDEC_CODEC_NONE;

	switch (eCodec)
	{
		case VideoDecoder_Codec_H264:
			vdec_codec = VDEC_CODEC_AVC;
			break;

		case VideoDecoder_Codec_VC1:
			vdec_codec = VDEC_CODEC_VC1;
			break;

		case VideoDecoder_Codec_MPEG2:
			vdec_codec = VDEC_CODEC_MPEG2;
			break;

		case VideoDecoder_Codec_MPEG4:
			vdec_codec = VDEC_CODEC_MPEG4;
			break;

		case VideoDecoder_Codec_H263:
			vdec_codec = VDEC_CODEC_H263;
			break;

		case VideoDecoder_Codec_MJPEG:
			vdec_codec = VDEC_CODEC_MJPG;
			break;

		case VideoDecoder_Codec_VP8:
			vdec_codec = VDEC_CODEC_VP8;
			break;

		case VideoDecoder_Codec_WMV:
			vdec_codec = VDEC_CODEC_MVC;
			break;

		case VideoDecoder_Codec_H265:
			vdec_codec = VDEC_CODEC_HEVC;
			break;

		case VideoDecoder_Codec_VP9:
			vdec_codec = VDEC_CODEC_VP9;
			break;

		default:
			vdec_codec = VDEC_CODEC_NONE;
			break;
	}

	return vdec_codec;
}