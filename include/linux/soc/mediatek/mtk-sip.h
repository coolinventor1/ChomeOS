#ifndef __SOC_MEDIATEK_MTKSIP_H
#define __SOC_MEDIATEK_MTKSIP_H

#define MTK_SIP_SET_AUTHORIZED_SECURE_REG 0x82000001

int mtk_sip_simple_call(unsigned long func_id,
			unsigned long a1,
			unsigned long a2,
			unsigned long a3);

#endif /*__SOC_MEDIATEK_MTKSIP_H*/
