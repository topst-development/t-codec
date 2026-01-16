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

#include <sys/ioctl.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <sys/time.h>
#include <sys/poll.h>
#include <stdio.h>
#include <errno.h>

#include "tcc_vout_interface.h"

#include <time.h>

#define TC_RED          "\033""[31m"
#define TC_GREEN        "\033""[32m"
#define TC_BOLD         "\033""[1m"
#define TC_YELLOW       "\033""[33m"
#define TC_BLUE         "\033""[34m"
#define TC_MAGENTA      "\033""[35m"
#define TC_CYAN         "\033""[36m"
#define TC_WHITE        "\033""[37m"
#define TC_RESET        "\033""[39m"

#define DBG_PRINTF(fmt, args...) \
			do { \
				struct timespec _now;    \
				struct tm _tm;  \
				clock_gettime(CLOCK_REALTIME, &_now);   \
				localtime_r(&_now.tv_sec, &_tm);     \
				printf("[%04d-%02d-%02d %02d:%02d:%02d.%03ld][%-20s %5d]" fmt "\n" TC_RESET, \
					_tm.tm_year + 1900, _tm.tm_mon+1, _tm.tm_mday, _tm.tm_hour, _tm.tm_min, _tm.tm_sec, _now.tv_nsec/1000000, \
					__FUNCTION__, __LINE__, ## args); \
			}while(0)

#define DBG_INFO(fmt, args...) //{ printf(TC_GREEN); DBG_PRINTF(fmt, ##args); printf(TC_RESET); }

#define DBG_ERR(fmt, args...) {	printf(TC_RED); DBG_PRINTF(fmt, ##args); printf(TC_RESET); }

//#include "tu_kernel_v_checker.h"
//#include "tu_logger.h"

//static TU_Logger tu_logger;

#define NUM_VOUTBUF	12	/** Number of video output buffers */

int tcc_vout_open(const char *dev_name, vout_info_t *vout)
{
	int ret = 0;

	//initial_logger(&tu_logger, "VOUT-IF");

	vout->fd = open(dev_name, (int)((unsigned int)O_RDWR | (unsigned int)O_NDELAY));
	if(vout->fd >= 0)
	{
		(void)memcpy(vout->device, dev_name, sizeof(vout->device));
		ret = vout->fd;
	}
	else
	{
		DBG_ERR("Failed to open(%s) (err:%s)", dev_name, strerror(errno));
		ret = -1;
	}

	return ret;
}

void tcc_vout_close(int vout_fd)
{
	if(vout_fd > 0)
	{
		close(vout_fd);
	}
}

int tcc_vout_get_capability(vout_info_t *vout)
{
	int ret = 0;

	if(vout->fd >= 0)
	{
		ret = ioctl(vout->fd, VIDIOC_QUERYCAP, &vout->cap);
		if(ret >= 0)
		{
			if((vout->cap.capabilities & (unsigned int)V4L2_CAP_VIDEO_OUTPUT) != 0U)
			{
				vout->capability |= (unsigned int)V4L2_CAP_VIDEO_OUTPUT;
			}

			if((vout->cap.capabilities & (unsigned int)V4L2_CAP_VIDEO_OUTPUT_OVERLAY) != 0U)
			{
				vout->capability |= (unsigned int)V4L2_CAP_VIDEO_OUTPUT_OVERLAY;
			}
		}
		else
		{
			DBG_ERR("Failed to VIDIOC_QUERYCAP (device:%s)(err:%s)", vout->device, strerror(errno));
		}
	}
	else
	{
		DBG_ERR("Invalid file descriptor (device:%s)", vout->device);
		ret = -1;
	}

	return ret;
}

int tcc_vout_get_format(vout_info_t *vout)
{
	int ret = 0;

	if(vout->fd >= 0)
	{
		if(vout->vid_fmt.type == (unsigned int)V4L2_BUF_TYPE_VIDEO_OUTPUT)
		{
			ret = ioctl(vout->fd, VIDIOC_G_FMT, &vout->vid_fmt);
			if(ret >= 0)
			{
				if(vout->vout_fmt.type == (unsigned int)V4L2_BUF_TYPE_VIDEO_OUTPUT_OVERLAY)
				{
					ret = ioctl(vout->fd, VIDIOC_G_FMT, &vout->vout_fmt);
					if(ret < 0)
					{
						DBG_ERR("Failed to VIDIOC_G_FMT for overlay format (device:%s)(err:%s)", vout->device, strerror(errno));
					}
				}
			}
			else
			{
				DBG_ERR("Failed to VIDIOC_G_FMT for video format (device:%s)(err:%s)", vout->device, strerror(errno));
			}
		}
	}
	else
	{
		DBG_ERR("Invalid file descriptor (device:%s)", vout->device);
		ret = -1;
	}

	return ret;
}

int tcc_vout_set_video_format(vout_info_t *vout)
{
	int ret = 0;

	if(vout->fd >= 0)
	{
		if(vout->vid_fmt.type == (unsigned int)V4L2_BUF_TYPE_VIDEO_OUTPUT)
		{
			unsigned int pixfmt = vout->vid_fmt.fmt.pix.pixelformat;
			DBG_INFO("[Verify] Call VIDIOC_S_FMT(video) type=%d, pix) width=%d height=%d pixelformat=%c%c%c%c field=%d bytesperline=%d sizeimage=%d colorspace=%d priv=%d",
				vout->vid_fmt.type, vout->vid_fmt.fmt.pix.width, vout->vid_fmt.fmt.pix.height,
				(char)(pixfmt & 0xFFu), (char)((pixfmt >> 8) & 0xFFu), (char)((pixfmt >> 16) & 0xFFu), (char)((pixfmt >> 24) & 0xFFu),
				vout->vid_fmt.fmt.pix.field, vout->vid_fmt.fmt.pix.bytesperline,
				vout->vid_fmt.fmt.pix.sizeimage, vout->vid_fmt.fmt.pix.colorspace, vout->vid_fmt.fmt.pix.priv);

			ret = ioctl(vout->fd, VIDIOC_S_FMT, &vout->vid_fmt);
			if(ret < 0)
			{
				DBG_ERR("Failed to VIDIOC_S_FMT(video) (device:%s)(err:%s)", vout->device, strerror(errno));
			}
		}
	}
	else
	{
		DBG_ERR("Invalid file descriptor (device:%s)", vout->device);
		ret = -1;
	}

	return ret;
}

int tcc_vout_set_overlay_format(vout_info_t *vout)
{
	int ret = 0;

	if(vout->fd >= 0)
	{
		if(vout->vout_fmt.type == (unsigned int)V4L2_BUF_TYPE_VIDEO_OUTPUT_OVERLAY)
		{
			DBG_INFO("[Verify] Call VIDIOC_S_FMT(overlay) type=%d win) left=%d top=%d width=%d height=%d clipcount=%d",
				vout->vout_fmt.type,
				vout->vout_fmt.fmt.win.w.left, vout->vout_fmt.fmt.win.w.top, vout->vout_fmt.fmt.win.w.width, vout->vout_fmt.fmt.win.w.height,
				vout->vout_fmt.fmt.win.clipcount);

			ret = ioctl(vout->fd, VIDIOC_S_FMT, &vout->vout_fmt);
			if(ret < 0)
			{
				DBG_ERR("Failed to VIDIOC_S_FMT(overlay) (device:%s)(err:%s)", vout->device, strerror(errno));
			}
		}
	}
	else
	{
		DBG_ERR("Invalid file descriptor (device:%s)", vout->device);
		ret = -1;
	}

	return ret;
}

int tcc_vout_request_buffers(vout_info_t *vout)
{
	int ret = 0;

	if(vout->fd >= 0)
	{
		DBG_INFO("[Verify] Call VIDIOC_REQBUFS req) count=%d type=%d memory=%d (device:%s)", vout->req.count, vout->req.type, vout->req.memory, vout->device);

		(void)memset(&vout->req, 0x0, sizeof(struct v4l2_requestbuffers));

		vout->req.count = NUM_VOUTBUF;
		vout->req.type = (unsigned int)V4L2_BUF_TYPE_VIDEO_OUTPUT;
		vout->req.memory = (unsigned int)V4L2_MEMORY_USERPTR;

		ret = ioctl(vout->fd, VIDIOC_REQBUFS, &vout->req);
		if(ret < 0)
		{
			DBG_ERR("Failed to VIDIOC_REQBUFS (device:%s)(err:%s)", vout->device, strerror(errno));
		}
	}
	else
	{
		DBG_ERR("Invalid file descriptor (device:%s)", vout->device);
		ret = -1;
	}

	return ret;
}

int tcc_vout_query_buffer(vout_info_t *vout)
{
	int ret = 0;

	if(vout->fd >= 0)
	{
		DBG_INFO("[Verify] Call VIDIOC_QUERYBUF buffer) index=%d type=%d memory=%d ", vout->qbuf.index, vout->qbuf.type, vout->qbuf.memory);

		ret = ioctl(vout->fd, VIDIOC_QUERYBUF, &vout->qbuf);

		DBG_INFO("[Verify] Called VIDIOC_QUERYBUF buffer) index=%d length=%u flags=%d", vout->qbuf.index, vout->qbuf.length, vout->qbuf.flags);

		if(ret < 0)
		{
			DBG_ERR("Failed to VIDIOC_QUERYBUF (device:%s)(err:%s)", vout->device, strerror(errno));
		}
	}
	else
	{
		DBG_ERR("Invalid file descriptor (device:%s)", vout->device);
		ret = -1;
	}

	return ret;
}

int tcc_vout_start_stream(const vout_info_t *vout)
{
	int ret = 0;

	if(vout->fd >= 0)
	{
		DBG_INFO("[Verify] Call VIDIOC_STREAMON buffer) argp=%d", vout->qbuf.type);

		ret = ioctl(vout->fd, VIDIOC_STREAMON, &vout->qbuf.type);
		if(ret < 0)
		{
			DBG_ERR("Failed to VIDIOC_STREAMON (device:%s)(err:%s)", vout->device, strerror(errno));
		}
	}
	else
	{
		DBG_ERR("Invalid file descriptor (device:%s)", vout->device);
		ret = -1;
	}

	return ret;
}

int tcc_vout_stop_stream(const vout_info_t *vout)
{
	int ret = 0;

	if(vout->fd >= 0)
	{
		DBG_INFO("[Verify] Call VIDIOC_STREAMOFF buffer) argp=%d", vout->dqbuf.type);

		ret = ioctl(vout->fd, VIDIOC_STREAMOFF, &vout->dqbuf.type);
		if (ret < 0)
		{
			DBG_ERR("Failed to VIDIOC_STREAMOFF (device:%s)(err:%s)", vout->device, strerror(errno));
		}
	}
	else
	{
		DBG_ERR("Invalid file descriptor (device:%s)", vout->device);
		ret = -1;
	}

	return ret;
}

int tcc_vout_queue_buffer(vout_info_t *vout)
{
	int ret = 0;

	//TU_Kernel_Version operating_kernel_version;

	if(vout != NULL)
	{
		if(vout->fd >= 0)
		{
			//(void)tu_check_kernel_version(&operating_kernel_version);

			//LOGT(&tu_logger, "kernel version %d.%d.%d", operating_kernel_version.major, operating_kernel_version.minor, operating_kernel_version.patch);

			DBG_INFO("[Verify] Call VIDIOC_QBUF buffer) index=%d sequence=%d type=%d field=%d memory=%d length=%u flags=%d",
				vout->qbuf.index, vout->qbuf.sequence, vout->qbuf.type, vout->qbuf.field, vout->qbuf.memory, vout->qbuf.length, vout->qbuf.flags);

			DBG_INFO("[Verify] Call VIDIOC_QBUF m) userptr=%s bytesused=%d reserved[0]=%d",
				(vout->qbuf.m.planes[MPLANE_VID].m.userptr != 0UL) ? "set" : "null", vout->qbuf.m.planes[MPLANE_VID].bytesused, vout->qbuf.m.planes[MPLANE_VID].reserved[0]);

			//if(operating_kernel_version.major > 4U)
			{
				DBG_INFO("[Verify] Call VIDIOC_QBUF VID_BASE1=%s VID_BASE2=%s VID_NUM=%d VID_WIDTH=%d VID_HEIGHT=%d VID_CROP_LEFT=%d VID_CROP_TOP=%d VID_CROP_WIDTH=%d VID_CROP_HEIGHT=%d",
					(vout->reserved_for_video_info[VID_BASE1] > 0U) ? "set" : "null", (vout->reserved_for_video_info[VID_BASE2] > 0U) ? "set" : "null",
					vout->reserved_for_video_info[VID_NUM],
					vout->reserved_for_video_info[VID_WIDTH], vout->reserved_for_video_info[VID_HEIGHT],
					vout->reserved_for_video_info[VID_CROP_LEFT], vout->reserved_for_video_info[VID_CROP_TOP],
					vout->reserved_for_video_info[VID_CROP_WIDTH], vout->reserved_for_video_info[VID_CROP_HEIGHT]);
			}

			ret = ioctl(vout->fd, VIDIOC_QBUF, &vout->qbuf);
			if(ret < 0)
			{
				DBG_ERR("Failed to VIDIOC_QBUF (device:%s)(err:%s)", vout->device, strerror(errno));
			}
		}
		else
		{
			DBG_ERR("Invalid file descriptor (device:%s)", vout->device);
		}
	}
	else
	{
		DBG_ERR("Invalid parameter: vout info is NULL (device:%s)", vout->device);
		ret = -1;
	}

	return ret;
}

int tcc_vout_dequeue_buffer(vout_info_t *vout)
{
	int ret = 0;

	if(vout != NULL)
	{
		if(vout->fd >= 0)
		{
			DBG_INFO("[Verify] Call VIDIOC_DQBUF buffer) type=%d memory=%d", vout->dqbuf.type, vout->dqbuf.memory);

			ret = ioctl(vout->fd, VIDIOC_DQBUF, &vout->dqbuf);

			DBG_INFO("[Verify] Called VIDIOC_DQBUF buffer) index=%d sequence=%d type=%d field=%d memory=%d length=%u flags=%d",
				vout->dqbuf.index, vout->dqbuf.sequence, vout->dqbuf.type, vout->dqbuf.field, vout->dqbuf.memory, vout->dqbuf.length, vout->dqbuf.flags);

			if (ret < 0)
			{
				DBG_ERR("Failed to VIDIOC_DQBUF (device:%s)(err:%s)", vout->device, strerror(errno));
			}
		}
		else
		{
			DBG_ERR("Invalid file descriptor (device:%s)", vout->device);
		}
	}
	else
	{
		DBG_ERR("Invalid parameter: vout info is NULL (device:%s)", vout->device);
		ret = -1;
	}

	return ret;
}