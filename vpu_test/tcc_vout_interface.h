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

#ifndef TCC_VOUT_INTERFACE_H
#define TCC_VOUT_INTERFACE_H
/******************************************************************************
* include
******************************************************************************/
#include "linux/videodev2.h"

#define TCC_VOUT_MAX_BUFFER_COUNT 12	// Maximum buffer count for TCC video output.
#define TCC_VOUT_VIDEO_INFO_SIZE 80		// Size of video info structure for TCC video output.

/* vout */
#define MPLANE_VID	0 	// Video plane ID.
#define MPLANE_SUB	1 	// Subtitle plane ID.
#define MPLANE_NUM	2 	// Number of planes.

#define ALIGN2(num)  ((num)&(~1U))		// Aligns a value to the nearest multiple of 2.
#define ALIGN4(num)  ((num)&(~3U))		// Aligns a value to the nearest multiple of 4.
#define ALIGN8(num)  ((num)&(~7U))		// Aligns a value to the nearest multiple of 8.
#define ALIGN16(num) ((num)&(~15U))		// Aligns a value to the nearest multiple of 16.

/**
 * @brief Video output color formats
 *
 * This enumeration represents the color formats used for video output.
 * It includes values such as YUV420SP, YUV422P, YUV422V, YUV444, YUV400,
 * and YUV420P, with their corresponding integer values.
 * Note that YUV422V and YUV400 formats are not supported.
 */
enum vout_color_format {
	TCC_VOUT_YUV420SP  = 0,	// YUV 420 Semi-Planar.
	TCC_VOUT_YUV422P   = 1,	// YUV 422 Planar.
	TCC_VOUT_YUV422V   = 2, // YUV 422 Vertical. /* Not supported */
	TCC_VOUT_YUV444    = 3,	// YUV 444.
	TCC_VOUT_YUV400    = 4, // YUV 400. /* Not supported */
	TCC_VOUT_YUV420P   = 5	// YUV 420 Planar.
};


/**
 * @brief Video component IDs for MPLANE_VID
 *
 * This enum defines the component IDs for video information used
 * with MPLANE_VID. It includes IDs for video source, number of
 * mplanes, base addresses of video source for U/Cb and V/Cr, width
 * and height of video source, and crop parameters for video source.
 * It also includes an ID for video format.
 */
enum mplane_vid_component {
	VID_SRC = 0,			// MPLANE_VID 0x0.
	VID_NUM = 1,			// Number of mplanes.
	VID_BASE1 = 2,			// Base1 address of video source (U/Cb).
	VID_BASE2 = 3,			// Base2 address of video source (V/Cr).
	VID_WIDTH = 4,			// Width of video source.
	VID_HEIGHT = 5,			// Height of video source.
	VID_CROP_LEFT = 6,		// Crop left of video source.
	VID_CROP_TOP = 7,		// Crop top of video source.
	VID_CROP_WIDTH = 8,		// Crop width of video source.
	VID_CROP_HEIGHT = 9,	// Crop height of video source.
	VID_FORMAT = 46,		// Video format.
};


/**
 * @brief Video Output (VOUT) information structure
 *
 * This structure represents the information related to video output (VOUT)
 * for a device. It includes fields for file descriptor, device name, capability,
 * video capabilities, video formats, buffer requests, buffer queueing, planes,
 * cropping, and reserved space for video information.
 */
typedef struct
{
	int fd;															 // File descriptor for the device.
	char device[64]; 												 // Device name ("/dev/videoN").
	unsigned int capability;										 // Capability flags.
	unsigned int reserved_for_video_info[TCC_VOUT_VIDEO_INFO_SIZE];	 // Reserved space for video information.

	struct v4l2_capability cap;										 // V4L2 capability structure.
	struct v4l2_format vid_fmt;										 // V4L2 video format structure.
	struct v4l2_format vout_fmt;									 // V4L2 video output format structure.
	struct v4l2_requestbuffers req;									 // V4L2 buffer request structure.
	struct v4l2_buffer qbuf;										 // V4L2 buffer queue structure.
	struct v4l2_buffer dqbuf;										 // V4L2 buffer dequeue structure.
	struct v4l2_plane vout_mplane[1];								 // V4L2 video output multi-plane structure.
	struct v4l2_crop crop;											 // V4L2 cropping structure.
} vout_info_t;


/**
 * @brief Open a video output driver
 *
 * This function opens a video output driver specified by the
 * given device name and fills the provided vout_info_t structure
 * with the information about the opened device.
 *
 * @param[in] deviceName The name of the video output driver to open
 * @param[in] vout A pointer to vout_info_t structure.
 * 
 * @return 0 on success, -1 on failed
 */
int tcc_vout_open(const char *deviceName, vout_info_t *vout);

/**
 * @brief Close a video output driver
 *
 * This function closes the video output driver associated with
 * the given file descriptor.
 *
 * @param[in] vout_fd The file descriptor of the video output driver to close
 * 
 * @return
 */
void tcc_vout_close(int vout_fd);

/**
 * @brief Get the capability of the video output driver
 *
 * This function retrieves the capability information of the
 * video output driver specified by the given vout_info_t structure.
 *
 * @param[in] vout A pointer to vout_info_t structure.
 * 
 * @return 0 on success, -1 on failed
 */
int tcc_vout_get_capability(vout_info_t *vout);

/**
 * @brief Get the current video output format
 *
 * This function retrieves the current video output format of
 * the video output driver specified by the given vout_info_t structure.
 *
 * @param vout A pointer to vout_info_t structure.
 * 
 * @return 0 on success, -1 on failed
 */
int tcc_vout_get_format(vout_info_t *vout);

/**
 * @brief Set the video format of the video output driver
 *
 * This function sets the video format of the video output driver
 * specified by the given vout_info_t structure.
 *
 * @param vout A pointer to vout_info_t structure.
 * 
 * @return 0 on success, -1 on failed
 */
int tcc_vout_set_video_format(vout_info_t *vout);

/**
 * @brief Set the overlay format of the video output driver
 *
 * This function sets the overlay format of the video output driver
 * specified by the given vout_info_t structure.
 *
 * @param vout A pointer to vout_info_t structure.
 * 
 * @return 0 on success, -1 on failed
 */
int tcc_vout_set_overlay_format(vout_info_t *vout);

/**
 * @brief Request video output buffers
 *
 * This function requests video output buffers from the video output
 * device specified by the given vout_info_t structure.
 *
 * @param vout A pointer to vout_info_t structure.
 * 
 * @return 0 on success, -1 on failed
 */
int tcc_vout_request_buffers(vout_info_t *vout);

/**
 * @brief Query buffer information from a video output driver
 *
 * This function queries the buffer information from the specified
 * video output driver, such as buffer count, buffer size, and buffer format.
 *
 * @param vout A pointer to vout_info_t structure.
 * 
 * @return 0 on success, -1 on failed
 */
int tcc_vout_query_buffer(vout_info_t *vout);

/**
 * @brief Start streaming video data to a video output driver
 *
 * This function starts the video streaming process to the specified
 * video output driver. The video data will be sent to the device for display.
 *
 * @param vout A pointer to vout_info_t structure.
 *
 * @return 0 on success, -1 on failed
 */
int tcc_vout_start_stream(const vout_info_t *vout);

/**
 * @brief Stop streaming video data to a video output driver
 *
 * This function stops the video streaming process to the specified
 * video output driver. The video data will no longer be sent to the device for display.
 *
 * @param vout A pointer to vout_info_t structure.
 * 
 * @return 0 on success, -1 on failed
 */
int tcc_vout_stop_stream(const vout_info_t *vout);

/**
 * @brief Queue a buffer to a video output driver
 *
 * This function queues a buffer to the specified video output driver
 * for video data rendering. The buffer should be filled with video data
 * before queuing.
 *
 * @param vout A pointer to vout_info_t structure.
 * 
 * @return 0 on success, -1 on failed
 */
int tcc_vout_queue_buffer(vout_info_t *vout);

/**
 * @brief Dequeue a buffer from a video output driver
 *
 * This function dequeues a buffer from the specified video output driver
 * after it has been rendered. The buffer can then be reused for new video data.
 *
 * @param vout A pointer to vout_info_t structure.
 * 
 * @return 0 on success, -1 on failed
 */
int tcc_vout_dequeue_buffer(vout_info_t *vout);

#endif //__TCC_VOUT_INTERFACE_H_
