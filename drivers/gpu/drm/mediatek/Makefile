# SPDX-License-Identifier: GPL-2.0

mediatek-drm-y := mtk_crtc.o \
		  mtk_ddp_comp.o \
		  mtk_disp_aal.o \
		  mtk_disp_blender.o \
		  mtk_disp_ccorr.o \
		  mtk_disp_color.o \
		  mtk_disp_exdma.o \
		  mtk_disp_gamma.o \
		  mtk_disp_merge.o \
		  mtk_disp_outproc.o \
		  mtk_disp_ovlsys_adaptor.o \
		  mtk_disp_ovl.o \
		  mtk_disp_ovl_adaptor.o \
		  mtk_disp_pmqos.o \
		  mtk_disp_rdma.o \
		  mtk_drm_drv.o \
		  mtk_dsi.o \
		  mtk_dpi.o \
		  mtk_ethdr.o \
		  mtk_gem.o \
		  mtk_mdp_rdma.o \
		  mtk_padding.o \
		  mtk_plane.o \
		  mtk_drm_edp.o \
		  mtk_drm_edp_phy.o \
		  mtk_dvo.o \
		  mtk_dp_dsc.o

obj-$(CONFIG_DRM_MEDIATEK) += mediatek-drm.o

mediatek-drm-hdmi-objs := mtk_cec.o \
			  mtk_hdmi.o \
			  mtk_hdmi_ddc.o

obj-$(CONFIG_DRM_MEDIATEK_HDMI) += mediatek-drm-hdmi.o

mtk-dp-objs := 	mtk_dp.o \
		  mtk_dp_mst_drv.o \
		  mtk_dp_mst.o \
		  tlc_dp_hdcp.o \
		  mtk_dp_hdcp1x.o \
		  mtk_dp_hdcp2.o

obj-$(CONFIG_DRM_MEDIATEK_DP) += mtk-dp.o

ccflags-y += -I$(srctree)/drivers/misc/mediatek/mtk-interconnect/
