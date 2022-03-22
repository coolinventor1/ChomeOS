obj-$(CONFIG_SPECTRA_CAMERA) += ife_csid_hw/
obj-$(CONFIG_SPECTRA_CAMERA) += vfe_hw/
obj-$(CONFIG_SPECTRA_CAMERA) += top_tpg/
obj-$(CONFIG_SPECTRA_CAMERA) += sfe_hw/

ifneq (,$(filter $(CONFIG_SPECTRA_TFE),y m))
	obj-$(CONFIG_SPECTRA_CAMERA) += ppi_hw/
	obj-$(CONFIG_SPECTRA_CAMERA) += tfe_hw/
	obj-$(CONFIG_SPECTRA_CAMERA) += tfe_csid_hw/
endif
