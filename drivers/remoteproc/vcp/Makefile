obj-$(CONFIG_MTK_TINYSYS_VCP_SUPPORT) += vcp_status_v2.o
vcp_status_v2-$(CONFIG_MTK_TINYSYS_VCP_SUPPORT) += vcp_status.o

obj-$(CONFIG_MTK_TINYSYS_VCP_SUPPORT) += vcp_v2.o
vcp_v2-$(CONFIG_MTK_TINYSYS_VCP_SUPPORT) += vcp_helper.o
vcp_v2-$(CONFIG_MTK_TINYSYS_VCP_SUPPORT) += vcp_excep.o
vcp_v2-$(CONFIG_MTK_TINYSYS_VCP_SUPPORT) += vcp_irq.o
vcp_v2-$(CONFIG_MTK_TINYSYS_VCP_SUPPORT) += vcp_vcpctl.o
vcp_v2-$(CONFIG_MTK_TINYSYS_VCP_SUPPORT) += vcp_feature_table.o
vcp_v2-$(CONFIG_MTK_TINYSYS_VCP_SUPPORT) += vcp_awake.o
vcp_v2-$(CONFIG_MTK_TINYSYS_VCP_SUPPORT) += vcp_hwvoter_dbg.o
vcp_v2-$(CONFIG_MTK_TINYSYS_VCP_SUPPORT) += mmup.o
vcp_v2-$(CONFIG_MTK_TINYSYS_VCP_SUPPORT) += vcp_loader.o

ccflags-y += -I$(srctree)/drivers/remoteproc/vcp/include
ccflags-y += -I$(srctree)/drivers/remoteproc/include
ccflags-y += -I$(srctree)/drivers/remoteproc/vcp
ccflags-y += -I$(srctree)/drivers/clk/mediatek
ccflags-y += -I$(srctree)/drivers/iommu/arm/arm-smmu-v3
ccflags-y += -I$(srctree)/drivers/dma-buf/heaps
