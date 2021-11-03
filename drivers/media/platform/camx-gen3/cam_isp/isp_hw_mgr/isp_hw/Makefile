obj-$(CONFIG_SPECTRA_CAMERA_GEN3) += ife_csid_hw/
obj-$(CONFIG_SPECTRA_CAMERA_GEN3) += vfe_hw/
obj-$(CONFIG_SPECTRA_CAMERA_GEN3) += top_tpg/
obj-$(CONFIG_SPECTRA_CAMERA_GEN3) += sfe_hw/

ifneq (,$(filter $(CONFIG_SPECTRA_TFE),y m))
	obj-$(CONFIG_SPECTRA_CAMERA_GEN3) += ppi_hw/
	obj-$(CONFIG_SPECTRA_CAMERA_GEN3) += tfe_hw/
	obj-$(CONFIG_SPECTRA_CAMERA_GEN3) += tfe_csid_hw/
endif
