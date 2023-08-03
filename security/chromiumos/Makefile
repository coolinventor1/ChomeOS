obj-$(CONFIG_SECURITY_CHROMIUMOS) := chromiumos_lsm.o

chromiumos_lsm-y := allow_only.o inode_mark.o lsm.o securityfs.o utils.o

$(obj)/allow_only.o: $(obj)/allow_only_gen.c

quiet_cmd_gen_allow_only = GEN     $@
      cmd_gen_allow_only = $< $(CONFIG_SECURITY_CHROMIUMOS_ALLOW_ONLY) > $@

$(obj)/allow_only_gen.c: $(srctree)/$(src)/gen_allow_only.sh \
			 include/config/SECURITY_CHROMIUMOS_ALLOW_ONLY
	$(call cmd,gen_allow_only)

obj-$(CONFIG_ALT_SYSCALL_CHROMIUMOS) += alt-syscall.o
