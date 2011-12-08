#ifndef __DRIVERS_PLATFORM_X86_INTEL_RAPL_H__
#define __DRIVERS_PLATFORM_X86_INTEL_RAPL_H__

/* 06_2AH : Intel Core Sandy Bridge
   06_2DH : Intel Xeon Sandy Bridge */

/* MSRs that are supported on both 062A and 062D */
#define MSR_RAPL_POWER_UNIT             0x606

#define MSR_PKG_POWER_LIMIT     0x610
#define MSR_PKG_ENERGY_STATUS   0x611
#define MSR_PKG_PERF_STATUS             0x613
#define MSR_PKG_POWER_INFO              0x614

#define MSR_PP0_POWER_LIMIT             0x638
#define MSR_PP0_ENERGY_STATUS   0x639
#define MSR_PP0_POLICY                  0x63A
#define MSR_PP0_PERF_STATUS             0x63B

/* MSRs that are supported on 062A */
#define MSR_PP1_POWER_LIMIT             0x640
#define MSR_PP1_ENERGY_STATUS   0x641
#define MSR_PP1_POLICY                  0x642

/* MSRs that are supported on 062D */
#define MSR_DRAM_POWER_LIMIT    0x618
#define MSR_DRAM_ENERGY_STATUS  0x619
#define MSR_DRAM_PERF_STATUS    0x61B
#define MSR_DRAM_POWER_INFO             0x61C

enum rapl_unit {
        POWER_UNIT_DEFAULT, /* 0011b, 1/8 Watts */
        ENERGY_UNIT_DEFAULT, /* 10000b, 15.3 micro Joules */
        TIME_UNIT_DEFAULT, /* 1010b, 976 microseconds */
        UNIT_UNKNOWN
};

/* Defined for use with MSR_RAPL_POWER_UNIT Register */
#define POWER_UNIT_OFFSET       0x00
#define POWER_UNIT_MASK         0x0F
#define ENERGY_UNIT_OFFSET      0x08
#define ENERGY_UNIT_MASK        0x1F
#define TIME_UNIT_OFFSET        0x10
#define TIME_UNIT_MASK          0xF

/* Defined for use with MSR_PKG_POWER_INFO Register */
#define THERMAL_SPEC_POWER_OFFSET       0x0
#define THERMAL_SPEC_POWER_MASK         0x7FFF
#define MINIMUM_POWER_OFFSET            0x10
#define MINIMUM_POWER_MASK                      0x7FFF
#define MAXIMUM_POWER_OFFSET            0x20
#define MAXIMUM_POWER_MASK                      0x7FFF
#define MAXIMUM_TIME_WINDOW_OFFSET      0x30
#define MAXIMUM_TIME_WINDOW_MASK        0x3F

/* Defined for use with MSR_PKG_POWER_LIMIT Register */
#define PKG_POWER_LIMIT_LOCK_OFFSET                     0x3F
#define PKG_POWER_LIMIT_LOCK_MASK                       0x1
#define ENABLE_LIMIT_2_OFFSET                           0x2F
#define ENABLE_LIMIT_2_MASK                                     0x1
#define PKG_CLAMPING_LIMIT_2_OFFSET                     0x30
#define PKG_CLAMPING_LIMIT_2_MASK                       0x1
#define PKG_POWER_LIMIT_2_OFFSET                        0x20
#define PKG_POWER_LIMIT_2_MASK                          0x7FFF
#define ENABLE_LIMIT_1_OFFSET                           0xF
#define ENABLE_LIMIT_1_MASK                                     0x1
#define PKG_CLAMPING_LIMIT_1_OFFSET                     0x10
#define PKG_CLAMPING_LIMIT_1_MASK                       0x1
#define PKG_POWER_LIMIT_1_OFFSET                        0x0
#define PKG_POWER_LIMIT_1_MASK                          0x7FFF
#define TIME_WINDOW_POWER_LIMIT_1_OFFSET        0x11
#define TIME_WINDOW_POWER_LIMIT_1_MASK          0x7F
#define TIME_WINDOW_POWER_LIMIT_2_OFFSET        0x31
#define TIME_WINDOW_POWER_LIMIT_2_MASK          0x7F

#endif //__DRIVERS_PLATFORM_X86_INTEL_RAPL_H__
