/*
 * Intel ACPI Component Architecture
 * AML/ASL+ Disassembler version 20210930 (64-bit version)
 * Copyright (c) 2000 - 2021 Intel Corporation
 * 
 * Disassembling to symbolic ASL+ operators
 *
 * Disassembly of SSDT, Thu Dec 16 19:46:03 2021
 *
 * Original Table Header:
 *     Signature        "SSDT"
 *     Length           0x000033D2 (13266)
 *     Revision         0x02
 *     Checksum         0xEE
 *     OEM ID           "COREv4"
 *     OEM Table ID     "COREBOOT"
 *     OEM Revision     0x0000002A (42)
 *     Compiler ID      "CORE"
 *     Compiler Version 0x20210331 (539034417)
 */
DefinitionBlock ("", "SSDT", 2, "COREv4", "COREBOOT", 0x0000002A)
{
    /*
     * iASL Warning: There were 12 external control methods found during
     * disassembly, but only 10 were resolved (2 unresolved). Additional
     * ACPI tables may be required to properly disassemble the code. This
     * resulting disassembler output file may not compile because the
     * disassembler did not know how many arguments to assign to the
     * unresolved methods. Note: SSDTs can be dynamically loaded at
     * runtime and may or may not be available via the host OS.
     *
     * In addition, the -fe option can be used to specify a file containing
     * control method external declarations with the associated method
     * argument counts. Each line of the file must be of the form:
     *     External (<method pathname>, MethodObj, <argument count>)
     * Invocation:
     *     iasl -fe refs.txt -d dsdt.aml
     *
     * The following methods were unresolved and many not compile properly
     * because the disassembler had to guess at the number of arguments
     * required for each:
     */
    External (_SB_.MS0X, MethodObj)    // Warning: Unknown method, guessing 1 arguments
    External (_SB_.PCI0, DeviceObj)
    External (_SB_.PCI0.CTXS, MethodObj)    // 1 Arguments
    External (_SB_.PCI0.EGPM, UnknownObj)
    External (_SB_.PCI0.HDAS, DeviceObj)
    External (_SB_.PCI0.I2C0, DeviceObj)
    External (_SB_.PCI0.I2C1, DeviceObj)
    External (_SB_.PCI0.I2C2, DeviceObj)
    External (_SB_.PCI0.I2C3, DeviceObj)
    External (_SB_.PCI0.I2C4, DeviceObj)
    External (_SB_.PCI0.LPCB.EC0_.ACEX, FieldUnitObj)
    External (_SB_.PCI0.LPCB.EC0_.CHGD, MethodObj)    // 0 Arguments
    External (_SB_.PCI0.LPCB.EC0_.CHGS, MethodObj)    // 1 Arguments
    External (_SB_.PCI0.LPCB.EC0_.CREC, DeviceObj)
    External (_SB_.PCI0.LPCB.EC0_.FAND, FieldUnitObj)
    External (_SB_.PCI0.LPCB.EC0_.PAT0, MethodObj)    // 2 Arguments
    External (_SB_.PCI0.LPCB.EC0_.PAT1, MethodObj)    // 2 Arguments
    External (_SB_.PCI0.LPCB.EC0_.PATD, MethodObj)    // 1 Arguments
    External (_SB_.PCI0.LPCB.EC0_.S0IX, MethodObj)    // Warning: Unknown method, guessing 1 arguments
    External (_SB_.PCI0.LPCB.EC0_.TSRD, MethodObj)    // 1 Arguments
    External (_SB_.PCI0.MCOF, MethodObj)    // 1 Arguments
    External (_SB_.PCI0.MCON, MethodObj)    // 2 Arguments
    External (_SB_.PCI0.PS2K, DeviceObj)
    External (_SB_.PCI0.RGPM, UnknownObj)
    External (_SB_.PCI0.SDXC, DeviceObj)
    External (_SB_.PCI0.SPI0, DeviceObj)
    External (_SB_.PCI0.STXS, MethodObj)    // 1 Arguments
    External (_SB_.PCI0.XHCI.RHUB.HS01, DeviceObj)
    External (_SB_.PCI0.XHCI.RHUB.HS02, DeviceObj)
    External (_SB_.PCI0.XHCI.RHUB.HS03, DeviceObj)
    External (_SB_.PCI0.XHCI.RHUB.HS04, DeviceObj)
    External (_SB_.PCI0.XHCI.RHUB.HS06, DeviceObj)
    External (_SB_.PCI0.XHCI.RHUB.HS08, DeviceObj)
    External (_SB_.PCI0.XHCI.RHUB.SS01, DeviceObj)
    External (_SB_.PCI0.XHCI.RHUB.SS02, DeviceObj)
    External (_SB_.PCI0.XHCI.RHUB.SS03, DeviceObj)
    External (_SB_.PCI0.XHCI.RHUB.SS04, DeviceObj)
    External (NULL, UnknownObj)

    Device (CTBL)
    {
        Name (_HID, "BOOT0000")  // _HID: Hardware ID
        Name (_UID, Zero)  // _UID: Unique ID
        Method (_STA, 0, NotSerialized)  // _STA: Status
        {
            Return (0x0B)
        }

        Name (_CRS, ResourceTemplate ()  // _CRS: Current Resource Settings
        {
            Memory32Fixed (ReadOnly,
                0x76A4D000,         // Address Base
                0x00008000,         // Address Length
                )
        })
    }

    Processor (\_SB.CP00, 0x00, 0x00001800, 0x06)
    {
        Name (_CST, Package (0x04)  // _CST: C-States
        {
            0x03, 
            Package (0x04)
            {
                ResourceTemplate ()
                {
                    Register (FFixedHW, 
                        0x01,               // Bit Width
                        0x02,               // Bit Offset
                        0x0000000000000000, // Address
                        0x01,               // Access Size
                        )
                }, 

                0x01, 
                0x0001, 
                0x000003E8
            }, 

            Package (0x04)
            {
                ResourceTemplate ()
                {
                    Register (FFixedHW, 
                        0x01,               // Bit Width
                        0x02,               // Bit Offset
                        0x0000000000000033, // Address
                        0x01,               // Access Size
                        )
                }, 

                0x02, 
                0x00FD, 
                0x000000C8
            }, 

            Package (0x04)
            {
                ResourceTemplate ()
                {
                    Register (FFixedHW, 
                        0x01,               // Bit Width
                        0x02,               // Bit Offset
                        0x0000000000000060, // Address
                        0x01,               // Access Size
                        )
                }, 

                0x03, 
                0x0418, 
                0x000000C8
            }
        })
    }

    Processor (\_SB.CP01, 0x01, 0x00000000, 0x00)
    {
        Name (_CST, Package (0x04)  // _CST: C-States
        {
            0x03, 
            Package (0x04)
            {
                ResourceTemplate ()
                {
                    Register (FFixedHW, 
                        0x01,               // Bit Width
                        0x02,               // Bit Offset
                        0x0000000000000000, // Address
                        0x01,               // Access Size
                        )
                }, 

                0x01, 
                0x0001, 
                0x000003E8
            }, 

            Package (0x04)
            {
                ResourceTemplate ()
                {
                    Register (FFixedHW, 
                        0x01,               // Bit Width
                        0x02,               // Bit Offset
                        0x0000000000000033, // Address
                        0x01,               // Access Size
                        )
                }, 

                0x02, 
                0x00FD, 
                0x000000C8
            }, 

            Package (0x04)
            {
                ResourceTemplate ()
                {
                    Register (FFixedHW, 
                        0x01,               // Bit Width
                        0x02,               // Bit Offset
                        0x0000000000000060, // Address
                        0x01,               // Access Size
                        )
                }, 

                0x03, 
                0x0418, 
                0x000000C8
            }
        })
    }

    Name (PPKG, Package (0x02)
    {
        \_SB.CP00, 
        \_SB.CP01
    })
    Method (\_SB.CNOT, 1, NotSerialized)
    {
        Notify (\_SB.CP00, Arg0)
        Notify (\_SB.CP01, Arg0)
    }

    Scope (\_SB.PCI0)
    {
        Device (CNVW)
        {
            Name (_ADR, 0x0000000000140003)  // _ADR: Address
            Method (_STA, 0, NotSerialized)  // _STA: Status
            {
                Return (0x0F)
            }
        }
    }

    Scope (\_SB.PCI0.SDXC)
    {
        Name (_CRS, ResourceTemplate ()  // _CRS: Current Resource Settings
        {
            GpioInt (Edge, ActiveBoth, SharedAndWake, PullNone, 0x2710,
                "\\_SB.PCI0.GPIO", 0x00, ResourceConsumer, ,
                )
                {   // Pin list
                    0x00FC
                }
        })
        Name (_DSD, Package (0x02)  // _DSD: Device-Specific Data
        {
            ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301") /* Device Properties for _DSD */, 
            Package (0x01)
            {
                Package (0x02)
                {
                    "cd-gpio", 
                    Package (0x04)
                    {
                        \_SB.PCI0.SDXC, 
                        Zero, 
                        Zero, 
                        One
                    }
                }
            }
        })
    }

    Scope (\_SB.PCI0.I2C0)
    {
        Name (FMCN, Package (0x03)
        {
            0x0064, 
            0x00BE, 
            0x00000028
        })
    }

    Scope (\_SB.PCI0.I2C1)
    {
        Name (FMCN, Package (0x03)
        {
            0x006A, 
            0x00D5, 
            0x00000028
        })
    }

    Scope (\_SB.PCI0.I2C2)
    {
        Name (FMCN, Package (0x03)
        {
            0x0064, 
            0x00BE, 
            0x00000028
        })
    }

    Scope (\_SB.PCI0.I2C3)
    {
        Name (FMCN, Package (0x03)
        {
            0x006A, 
            0x00D5, 
            0x00000028
        })
    }

    Scope (\_SB.PCI0.I2C4)
    {
        Name (FMCN, Package (0x03)
        {
            0x0064, 
            0x00BE, 
            0x00000028
        })
    }

    Scope (\_SB.PCI0)
    {
        Device (PEPD)
        {
            Name (_HID, "INT33A1" /* Intel Power Engine */)  // _HID: Hardware ID
            Name (_CID, EisaId ("PNP0D80") /* Windows-compatible System Power Management Controller */)  // _CID: Compatible ID
            Method (_DSM, 4, Serialized)  // _DSM: Device-Specific Method
            {
                ToBuffer (Arg0, Local0)
                If ((Local0 == ToUUID ("c4eb40a0-6cd2-11e2-bcfd-0800200c9a66") /* Unknown UUID */))
                {
                    ToInteger (Arg2, Local1)
                    If ((Local1 == Zero))
                    {
                        Return (Buffer (One)
                        {
                             0x63                                             // c
                        })
                    }

                    If ((Local1 == One))
                    {
                        Return (Package (0x01)
                        {
                            Package (0x03)
                            {
                                \NULL, 
                                Zero, 
                                Package (0x02)
                                {
                                    Zero, 
                                    Package (0x02)
                                    {
                                        0xFF, 
                                        Zero
                                    }
                                }
                            }
                        })
                    }

                    If ((Local1 == 0x02)){}
                    If ((Local1 == 0x03)){}
                    If ((Local1 == 0x04)){}
                    If ((Local1 == 0x05))
                    {
                        If (CondRefOf (\_SB.PCI0.LPCB.EC0.S0IX))
                        {
                            \_SB.PCI0.LPCB.EC0.S0IX (One)
                        }

                        If (CondRefOf (\_SB.MS0X))
                        {
                            \_SB.MS0X (One)
                        }

                        If (CondRefOf (\_SB.PCI0.EGPM))
                        {
                        }
                    }

                    If ((Local1 == 0x06))
                    {
                        If (CondRefOf (\_SB.PCI0.LPCB.EC0.S0IX))
                        {
                            \_SB.PCI0.LPCB.EC0.S0IX (Zero)
                        }

                        If (CondRefOf (\_SB.MS0X))
                        {
                            \_SB.MS0X (Zero)
                        }

                        If (CondRefOf (\_SB.PCI0.RGPM))
                        {
                        }
                    }

                    Return (Buffer (One)
                    {
                         0x00                                             // .
                    })
                }

                Return (Buffer (One)
                {
                     0x00                                             // .
                })
            }
        }
    }

    Scope (\_SB.PCI0)
    {
        Device (TCPU)
        {
            Name (_ADR, 0x0000000000040000)  // _ADR: Address
            Method (_STA, 0, NotSerialized)  // _STA: Status
            {
                Return (0x0F)
            }
        }
    }

    Scope (\_SB)
    {
        Device (DPTF)
        {
            Name (_HID, EisaId ("INT3400") /* Intel Dynamic Power Performance Management */)  // _HID: Hardware ID
            Name (_UID, Zero)  // _UID: Unique ID
            Method (_STA, 0, NotSerialized)  // _STA: Status
            {
                Return (0x0F)
            }

            Device (TFN1)
            {
                Name (_HID, EisaId ("INT3404"))  // _HID: Hardware ID
                Name (_UID, Zero)  // _UID: Unique ID
                Method (_STA, 0, NotSerialized)  // _STA: Status
                {
                    Return (0x00)
                }
            }

            Name (ODVX, Package (0x06)
            {
                0x00000000, 
                0x00000000, 
                0x00000000, 
                0x00000000, 
                0x00000000, 
                0x00000000
            })
            Method (ODUP, 2, Serialized)
            {
                ODVX [Arg0] = Arg1
            }

            Method (ODGT, 1, Serialized)
            {
                Return (DerefOf (ODVX [Arg0]))
            }

            Method (ODVP, 0, Serialized)
            {
                Return (ODVX) /* \_SB_.DPTF.ODVX */
            }

            Method (IMOK, 1, NotSerialized)
            {
                Return (Arg0)
            }

            Device (TCHG)
            {
                Name (_HID, EisaId ("INT3403") /* DPTF Temperature Sensor */)  // _HID: Hardware ID
                Name (_UID, Zero)  // _UID: Unique ID
                Method (_STA, 0, NotSerialized)  // _STA: Status
                {
                    Return (0x0F)
                }

                Name (PTYP, 0x0B)
            }

            Device (TSR0)
            {
                Name (_HID, EisaId ("INT3403") /* DPTF Temperature Sensor */)  // _HID: Hardware ID
                Name (_UID, One)  // _UID: Unique ID
                Method (_STA, 0, NotSerialized)  // _STA: Status
                {
                    Return (0x0F)
                }

                Name (PTYP, 0x03)
            }

            Device (TSR1)
            {
                Name (_HID, EisaId ("INT3403") /* DPTF Temperature Sensor */)  // _HID: Hardware ID
                Name (_UID, 0x02)  // _UID: Unique ID
                Method (_STA, 0, NotSerialized)  // _STA: Status
                {
                    Return (0x0F)
                }

                Name (PTYP, 0x03)
            }

            Device (TSR2)
            {
                Name (_HID, EisaId ("INT3403") /* DPTF Temperature Sensor */)  // _HID: Hardware ID
                Name (_UID, 0x03)  // _UID: Unique ID
                Method (_STA, 0, NotSerialized)  // _STA: Status
                {
                    Return (0x0F)
                }

                Name (PTYP, 0x03)
            }

            Device (TSR3)
            {
                Name (_HID, EisaId ("INT3403") /* DPTF Temperature Sensor */)  // _HID: Hardware ID
                Name (_UID, 0x04)  // _UID: Unique ID
                Method (_STA, 0, NotSerialized)  // _STA: Status
                {
                    Return (0x0F)
                }

                Name (PTYP, 0x03)
            }
        }
    }

    Scope (\_SB.DPTF)
    {
        Name (IDSP, Package (0x02)
        {
            ToUUID ("42a441d6-ae6a-462b-a84b-4a8ce79027d3") /* Unknown UUID */, 
            ToUUID ("97c68ae7-15fa-499c-b8c9-5da81d606e0a") /* Unknown UUID */
        })
    }

    Scope (\_SB.DPTF)
    {
        Name (TRTR, One)
        Method (_TRT, 0, NotSerialized)  // _TRT: Thermal Relationship Table
        {
            Return (Package (0x05)
            {
                Package (0x08)
                {
                    \_SB.PCI0.TCPU, 
                    \_SB.PCI0.TCPU, 
                    0x64, 
                    0x0A, 
                    Zero, 
                    Zero, 
                    Zero, 
                    Zero
                }, 

                Package (0x08)
                {
                    \_SB.PCI0.TCPU, 
                    TSR0, 
                    0x64, 
                    0x28, 
                    Zero, 
                    Zero, 
                    Zero, 
                    Zero
                }, 

                Package (0x08)
                {
                    \_SB.PCI0.TCPU, 
                    TSR1, 
                    0x64, 
                    0x0A, 
                    Zero, 
                    Zero, 
                    Zero, 
                    Zero
                }, 

                Package (0x08)
                {
                    TCHG, 
                    TSR2, 
                    0x64, 
                    0x32, 
                    Zero, 
                    Zero, 
                    Zero, 
                    Zero
                }, 

                Package (0x08)
                {
                    \_SB.PCI0.TCPU, 
                    TSR3, 
                    0x64, 
                    0x0A, 
                    Zero, 
                    Zero, 
                    Zero, 
                    Zero
                }
            })
        }
    }

    Scope (\_SB.PCI0.TCPU)
    {
        Method (_PSV, 0, NotSerialized)  // _PSV: Passive Temperature
        {
            Return (0x0DCC)
        }
    }

    Scope (\_SB.DPTF.TSR0)
    {
        Method (_PSV, 0, NotSerialized)  // _PSV: Passive Temperature
        {
            Return (0x0D68)
        }
    }

    Scope (\_SB.DPTF.TSR1)
    {
        Method (_PSV, 0, NotSerialized)  // _PSV: Passive Temperature
        {
            Return (0x0CAA)
        }
    }

    Scope (\_SB.DPTF.TSR2)
    {
        Method (_PSV, 0, NotSerialized)  // _PSV: Passive Temperature
        {
            Return (0x0D9A)
        }
    }

    Scope (\_SB.DPTF.TSR3)
    {
        Method (_PSV, 0, NotSerialized)  // _PSV: Passive Temperature
        {
            Return (0x0D04)
        }
    }

    Scope (\_SB.PCI0.TCPU)
    {
        Method (_CRT, 0, NotSerialized)  // _CRT: Critical Temperature
        {
            Return (0x0F52)
        }
    }

    Scope (\_SB.DPTF.TSR0)
    {
        Method (_CRT, 0, NotSerialized)  // _CRT: Critical Temperature
        {
            Return (0x0F2A)
        }
    }

    Scope (\_SB.DPTF.TSR1)
    {
        Method (_CRT, 0, NotSerialized)  // _CRT: Critical Temperature
        {
            Return (0x0F2A)
        }
    }

    Scope (\_SB.DPTF.TSR2)
    {
        Method (_CRT, 0, NotSerialized)  // _CRT: Critical Temperature
        {
            Return (0x0F2A)
        }
    }

    Scope (\_SB.DPTF.TSR3)
    {
        Method (_CRT, 0, NotSerialized)  // _CRT: Critical Temperature
        {
            Return (0x0F2A)
        }
    }

    Scope (\_SB.DPTF.TCHG)
    {
        Method (PPSS, 0, NotSerialized)
        {
            Return (Package (0x04)
            {
                Package (0x08)
                {
                    Zero, 
                    Zero, 
                    Zero, 
                    Zero, 
                    0xFF, 
                    0x0BB8, 
                    "ma", 
                    Zero
                }, 

                Package (0x08)
                {
                    Zero, 
                    Zero, 
                    Zero, 
                    Zero, 
                    0x18, 
                    0x05DC, 
                    "ma", 
                    Zero
                }, 

                Package (0x08)
                {
                    Zero, 
                    Zero, 
                    Zero, 
                    Zero, 
                    0x10, 
                    0x03E8, 
                    "ma", 
                    Zero
                }, 

                Package (0x08)
                {
                    Zero, 
                    Zero, 
                    Zero, 
                    Zero, 
                    0x08, 
                    0x01F4, 
                    "ma", 
                    Zero
                }
            })
        }
    }

    Scope (\_SB.PCI0.TCPU)
    {
    }

    Scope (\_SB.DPTF.TFN1)
    {
        Name (_FIF, Package (0x04)  // _FIF: Fan Information
        {
            Zero, 
            Zero, 
            Zero, 
            Zero
        })
    }

    Scope (\_SB.DPTF.TSR0)
    {
    }

    Scope (\_SB.DPTF.TSR1)
    {
    }

    Scope (\_SB.DPTF.TSR2)
    {
    }

    Scope (\_SB.DPTF.TSR3)
    {
    }

    Scope (\_SB.PCI0)
    {
        Device (IPU0)
        {
            Name (_ADR, 0x0000000000050000)  // _ADR: Address
            Name (_DDN, "Camera and Imaging Subsystem")  // _DDN: DOS Device Name
            Name (CAMD, Zero)
            Name (_DSD, Package (0x02)  // _DSD: Device-Specific Data
            {
                ToUUID ("dbb8e3e6-5886-4ba6-8795-1319f52a966b") /* Hierarchical Data Extension */, 
                Package (0x02)
                {
                    Package (0x02)
                    {
                        "port0", 
                        "PRT0"
                    }, 

                    Package (0x02)
                    {
                        "port1", 
                        "PRT1"
                    }
                }
            })
            Name (PRT0, Package (0x04)
            {
                ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301") /* Device Properties for _DSD */, 
                Package (0x01)
                {
                    Package (0x02)
                    {
                        "port", 
                        Zero
                    }
                }, 

                ToUUID ("dbb8e3e6-5886-4ba6-8795-1319f52a966b") /* Hierarchical Data Extension */, 
                Package (0x01)
                {
                    Package (0x02)
                    {
                        "endpoint0", 
                        "EP00"
                    }
                }
            })
            Name (EP00, Package (0x02)
            {
                ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301") /* Device Properties for _DSD */, 
                Package (0x03)
                {
                    Package (0x02)
                    {
                        "endpoint", 
                        Zero
                    }, 

                    Package (0x02)
                    {
                        "clock-lanes", 
                        Zero
                    }, 

                    Package (0x02)
                    {
                        "data-lanes", 
                        Package (0x01)
                        {
                            One
                        }
                    }
                }
            })
            Name (PRT1, Package (0x04)
            {
                ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301") /* Device Properties for _DSD */, 
                Package (0x01)
                {
                    Package (0x02)
                    {
                        "port", 
                        0x02
                    }
                }, 

                ToUUID ("dbb8e3e6-5886-4ba6-8795-1319f52a966b") /* Hierarchical Data Extension */, 
                Package (0x01)
                {
                    Package (0x02)
                    {
                        "endpoint0", 
                        "EP10"
                    }
                }
            })
            Name (EP10, Package (0x02)
            {
                ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301") /* Device Properties for _DSD */, 
                Package (0x04)
                {
                    Package (0x02)
                    {
                        "endpoint", 
                        Zero
                    }, 

                    Package (0x02)
                    {
                        "clock-lanes", 
                        Zero
                    }, 

                    Package (0x02)
                    {
                        "data-lanes", 
                        Package (0x04)
                        {
                            One, 
                            0x02, 
                            0x03, 
                            0x04
                        }
                    }, 

                    Package (0x02)
                    {
                        "remote-endpoint", 
                        Package (0x03)
                        {
                            ^I2C3.CAM1, 
                            Zero, 
                            Zero
                        }
                    }
                }
            })
        }
    }

    Scope (\_SB.PCI0.CNVW)
    {
        Name (_PRW, Package (0x02)  // _PRW: Power Resources for Wake
        {
            0x6D, 
            0x03
        })
        Name (WRDS, Package (0x02)
        {
            0x00000000, 
            Package (0x0C)
            {
                0x00000007, 
                0x00000001, 
                0xA0, 
                0x90, 
                0x90, 
                0x90, 
                0x90, 
                0xA0, 
                0x90, 
                0x90, 
                0x90, 
                0x90
            }
        })
        Name (EWRD, Package (0x02)
        {
            0x00000000, 
            Package (0x21)
            {
                0x00000007, 
                0x00000001, 
                0x00000003, 
                0xA0, 
                0xA0, 
                0xA0, 
                0xA0, 
                0xA0, 
                0xA0, 
                0xA0, 
                0xA0, 
                0xA0, 
                0xA0, 
                0x00, 
                0x00, 
                0x00, 
                0x00, 
                0x00, 
                0x00, 
                0x00, 
                0x00, 
                0x00, 
                0x00, 
                0x00, 
                0x00, 
                0x00, 
                0x00, 
                0x00, 
                0x00, 
                0x00, 
                0x00, 
                0x00, 
                0x00
            }
        })
        Name (WGDS, Package (0x02)
        {
            0x00000000, 
            Package (0x13)
            {
                0x00000007, 
                0xA0, 
                0x00, 
                0x00, 
                0xA0, 
                0x00, 
                0x00, 
                0x80, 
                0x00, 
                0x00, 
                0x88, 
                0x00, 
                0x00, 
                0x80, 
                0x00, 
                0x00, 
                0x88, 
                0x00, 
                0x00
            }
        })
    }

    Scope (\_SB.PCI0.I2C0)
    {
        Device (D015)
        {
            Name (_HID, "ELAN0000")  // _HID: Hardware ID
            Name (_UID, Zero)  // _UID: Unique ID
            Name (_DDN, "ELAN Touchpad")  // _DDN: DOS Device Name
            Method (_STA, 0, NotSerialized)  // _STA: Status
            {
                Return (0x0F)
            }

            Name (_CRS, ResourceTemplate ()  // _CRS: Current Resource Settings
            {
                I2cSerialBusV2 (0x0015, ControllerInitiated, 0x00061A80,
                    AddressingMode7Bit, "\\_SB.PCI0.I2C0",
                    0x00, ResourceConsumer, , Exclusive,
                    )
                Interrupt (ResourceConsumer, Edge, ActiveLow, ExclusiveAndWake, ,, )
                {
                    0x00000023,
                }
            })
            Name (_S0W, 0x03)  // _S0W: S0 Device Wake State
            Name (_PRW, Package (0x02)  // _PRW: Power Resources for Wake
            {
                0x03, 
                0x03
            })
            Name (_DSD, Package (0x02)  // _DSD: Device-Specific Data
            {
                ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301") /* Device Properties for _DSD */, 
                Package (0x01)
                {
                    Package (0x02)
                    {
                        "linux,probed", 
                        One
                    }
                }
            })
        }
    }

    Scope (\_SB.PCI0.I2C0)
    {
        Device (H02C)
        {
            Name (_HID, "PNP0C50" /* HID Protocol Device (I2C bus) */)  // _HID: Hardware ID
            Name (_CID, "PNP0C50" /* HID Protocol Device (I2C bus) */)  // _CID: Compatible ID
            Name (_UID, Zero)  // _UID: Unique ID
            Name (_DDN, "Synaptics Touchpad")  // _DDN: DOS Device Name
            Method (_STA, 0, NotSerialized)  // _STA: Status
            {
                Return (0x0F)
            }

            Name (_CRS, ResourceTemplate ()  // _CRS: Current Resource Settings
            {
                I2cSerialBusV2 (0x002C, ControllerInitiated, 0x00061A80,
                    AddressingMode7Bit, "\\_SB.PCI0.I2C0",
                    0x00, ResourceConsumer, , Exclusive,
                    )
                Interrupt (ResourceConsumer, Level, ActiveLow, SharedAndWake, ,, )
                {
                    0x00000023,
                }
            })
            Name (_S0W, 0x03)  // _S0W: S0 Device Wake State
            Name (_PRW, Package (0x02)  // _PRW: Power Resources for Wake
            {
                0x03, 
                0x03
            })
            Name (_DSD, Package (0x02)  // _DSD: Device-Specific Data
            {
                ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301") /* Device Properties for _DSD */, 
                Package (0x01)
                {
                    Package (0x02)
                    {
                        "linux,probed", 
                        One
                    }
                }
            })
            Method (_DSM, 4, Serialized)  // _DSM: Device-Specific Method
            {
                ToBuffer (Arg0, Local0)
                If ((Local0 == ToUUID ("3cdff6f7-4267-4555-ad05-b30a3d8938de") /* HID I2C Device */))
                {
                    ToInteger (Arg2, Local1)
                    If ((Local1 == Zero))
                    {
                        ToInteger (Arg1, Local2)
                        If ((Local2 == One))
                        {
                            Return (Buffer (One)
                            {
                                 0x03                                             // .
                            })
                        }
                        Else
                        {
                            Return (Buffer (One)
                            {
                                 0x00                                             // .
                            })
                        }
                    }

                    If ((Local1 == One))
                    {
                        Return (0x20)
                    }

                    Return (Buffer (One)
                    {
                         0x00                                             // .
                    })
                }

                Return (Buffer (One)
                {
                     0x00                                             // .
                })
            }
        }
    }

    Scope (\_SB.PCI0.I2C2)
    {
        Device (PENH)
        {
            Name (_HID, "PRP0001")  // _HID: Hardware ID
            Name (_CRS, ResourceTemplate ()  // _CRS: Current Resource Settings
            {
                GpioIo (Exclusive, PullDefault, 0x0000, 0x0000, IoRestrictionInputOnly,
                    "\\_SB.PCI0.GPIO", 0x00, ResourceConsumer, ,
                    )
                    {   // Pin list
                        0x010C
                    }
            })
            Name (_DSD, Package (0x04)  // _DSD: Device-Specific Data
            {
                ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301") /* Device Properties for _DSD */, 
                Package (0x01)
                {
                    Package (0x02)
                    {
                        "compatible", 
                        "gpio-keys"
                    }
                }, 

                ToUUID ("dbb8e3e6-5886-4ba6-8795-1319f52a966b") /* Hierarchical Data Extension */, 
                Package (0x01)
                {
                    Package (0x02)
                    {
                        "button-0", 
                        "EJCT"
                    }
                }
            })
            Name (EJCT, Package (0x02)
            {
                ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301") /* Device Properties for _DSD */, 
                Package (0x06)
                {
                    Package (0x02)
                    {
                        "linux,code", 
                        0x0F
                    }, 

                    Package (0x02)
                    {
                        "linux,input-type", 
                        0x05
                    }, 

                    Package (0x02)
                    {
                        "label", 
                        "pen_eject"
                    }, 

                    Package (0x02)
                    {
                        "wakeup-source", 
                        One
                    }, 

                    Package (0x02)
                    {
                        "wakeup-event-action", 
                        0x02
                    }, 

                    Package (0x02)
                    {
                        "gpios", 
                        Package (0x04)
                        {
                            \_SB.PCI0.I2C2.PENH, 
                            Zero, 
                            Zero, 
                            One
                        }
                    }
                }
            })
        }
    }

    Scope (\_SB.PCI0.I2C2)
    {
        Device (D010)
        {
            Name (_HID, "ELAN0001")  // _HID: Hardware ID
            Name (_UID, Zero)  // _UID: Unique ID
            Name (_DDN, "ELAN Touchscreen")  // _DDN: DOS Device Name
            Method (_STA, 0, NotSerialized)  // _STA: Status
            {
                Return (0x0F)
            }

            Name (_CRS, ResourceTemplate ()  // _CRS: Current Resource Settings
            {
                I2cSerialBusV2 (0x0010, ControllerInitiated, 0x00061A80,
                    AddressingMode7Bit, "\\_SB.PCI0.I2C2",
                    0x00, ResourceConsumer, , Exclusive,
                    )
                Interrupt (ResourceConsumer, Level, ActiveLow, Shared, ,, )
                {
                    0x0000002C,
                }
                GpioIo (Exclusive, PullDefault, 0x0000, 0x0000, IoRestrictionOutputOnly,
                    "\\_SB.PCI0.GPIO", 0x00, ResourceConsumer, ,
                    )
                    {   // Pin list
                        0x00C5
                    }
                GpioIo (Exclusive, PullDefault, 0x0000, 0x0000, IoRestrictionOutputOnly,
                    "\\_SB.PCI0.GPIO", 0x00, ResourceConsumer, ,
                    )
                    {   // Pin list
                        0x00C6
                    }
            })
            Name (_DSD, Package (0x02)  // _DSD: Device-Specific Data
            {
                ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301") /* Device Properties for _DSD */, 
                Package (0x03)
                {
                    Package (0x02)
                    {
                        "linux,probed", 
                        One
                    }, 

                    Package (0x02)
                    {
                        "reset-gpios", 
                        Package (0x04)
                        {
                            \_SB.PCI0.I2C2.D010, 
                            Zero, 
                            Zero, 
                            Zero
                        }
                    }, 

                    Package (0x02)
                    {
                        "enable-gpios", 
                        Package (0x04)
                        {
                            \_SB.PCI0.I2C2.D010, 
                            One, 
                            Zero, 
                            Zero
                        }
                    }
                }
            })
            Name (_PR0, Package (0x01)  // _PR0: Power Resources for D0
            {
                PR00
            })
            Name (_PR3, Package (0x01)  // _PR3: Power Resources for D3hot
            {
                PR00
            })
            PowerResource (PR00, 0x00, 0x0000)
            {
                Method (_STA, 0, NotSerialized)  // _STA: Status
                {
                    Return (0x01)
                }

                Method (_ON, 0, Serialized)  // _ON_: Power On
                {
                    \_SB.PCI0.STXS (0x79)
                    \_SB.PCI0.STXS (0x7A)
                    Sleep (One)
                    \_SB.PCI0.CTXS (0x79)
                    Sleep (0x14)
                }

                Method (_OFF, 0, Serialized)  // _OFF: Power Off
                {
                    \_SB.PCI0.STXS (0x79)
                    \_SB.PCI0.CTXS (0x7A)
                }
            }
        }
    }

    Scope (\_SB.PCI0.I2C2)
    {
        Device (H040)
        {
            Name (_HID, "GTCH7503")  // _HID: Hardware ID
            Name (_CID, "PNP0C50" /* HID Protocol Device (I2C bus) */)  // _CID: Compatible ID
            Name (_UID, Zero)  // _UID: Unique ID
            Name (_DDN, "G2TOUCH Touchscreen")  // _DDN: DOS Device Name
            Method (_STA, 0, NotSerialized)  // _STA: Status
            {
                Return (0x0F)
            }

            Name (_CRS, ResourceTemplate ()  // _CRS: Current Resource Settings
            {
                I2cSerialBusV2 (0x0040, ControllerInitiated, 0x00061A80,
                    AddressingMode7Bit, "\\_SB.PCI0.I2C2",
                    0x00, ResourceConsumer, , Exclusive,
                    )
                Interrupt (ResourceConsumer, Level, ActiveLow, Shared, ,, )
                {
                    0x0000002C,
                }
            })
            Name (_DSD, Package (0x02)  // _DSD: Device-Specific Data
            {
                ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301") /* Device Properties for _DSD */, 
                Package (0x01)
                {
                    Package (0x02)
                    {
                        "linux,probed", 
                        One
                    }
                }
            })
            Name (_PR0, Package (0x01)  // _PR0: Power Resources for D0
            {
                PR01
            })
            Name (_PR3, Package (0x01)  // _PR3: Power Resources for D3hot
            {
                PR01
            })
            PowerResource (PR01, 0x00, 0x0000)
            {
                Method (_STA, 0, NotSerialized)  // _STA: Status
                {
                    Return (0x01)
                }

                Method (_ON, 0, Serialized)  // _ON_: Power On
                {
                    \_SB.PCI0.STXS (0x79)
                    \_SB.PCI0.STXS (0x7A)
                    Sleep (One)
                    \_SB.PCI0.CTXS (0x79)
                    Sleep (0x32)
                }

                Method (_OFF, 0, Serialized)  // _OFF: Power Off
                {
                    \_SB.PCI0.STXS (0x79)
                    \_SB.PCI0.CTXS (0x7A)
                }
            }

            Method (_DSM, 4, Serialized)  // _DSM: Device-Specific Method
            {
                ToBuffer (Arg0, Local0)
                If ((Local0 == ToUUID ("3cdff6f7-4267-4555-ad05-b30a3d8938de") /* HID I2C Device */))
                {
                    ToInteger (Arg2, Local1)
                    If ((Local1 == Zero))
                    {
                        ToInteger (Arg1, Local2)
                        If ((Local2 == One))
                        {
                            Return (Buffer (One)
                            {
                                 0x03                                             // .
                            })
                        }
                        Else
                        {
                            Return (Buffer (One)
                            {
                                 0x00                                             // .
                            })
                        }
                    }

                    If ((Local1 == One))
                    {
                        Return (0x01)
                    }

                    Return (Buffer (One)
                    {
                         0x00                                             // .
                    })
                }

                Return (Buffer (One)
                {
                     0x00                                             // .
                })
            }
        }
    }

    Scope (\_SB.PCI0.I2C2)
    {
        Device (H05D)
        {
            Name (_HID, "GDIX0000")  // _HID: Hardware ID
            Name (_CID, "PNP0C50" /* HID Protocol Device (I2C bus) */)  // _CID: Compatible ID
            Name (_UID, Zero)  // _UID: Unique ID
            Name (_DDN, "Goodix Touchscreen")  // _DDN: DOS Device Name
            Method (_STA, 0, NotSerialized)  // _STA: Status
            {
                Return (0x0F)
            }

            Name (_CRS, ResourceTemplate ()  // _CRS: Current Resource Settings
            {
                I2cSerialBusV2 (0x005D, ControllerInitiated, 0x00061A80,
                    AddressingMode7Bit, "\\_SB.PCI0.I2C2",
                    0x00, ResourceConsumer, , Exclusive,
                    )
                Interrupt (ResourceConsumer, Level, ActiveLow, Shared, ,, )
                {
                    0x0000002C,
                }
                GpioIo (Exclusive, PullDefault, 0x0000, 0x0000, IoRestrictionOutputOnly,
                    "\\_SB.PCI0.GPIO", 0x00, ResourceConsumer, ,
                    )
                    {   // Pin list
                        0x00C5
                    }
                GpioIo (Exclusive, PullDefault, 0x0000, 0x0000, IoRestrictionOutputOnly,
                    "\\_SB.PCI0.GPIO", 0x00, ResourceConsumer, ,
                    )
                    {   // Pin list
                        0x00C6
                    }
            })
            Name (_DSD, Package (0x02)  // _DSD: Device-Specific Data
            {
                ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301") /* Device Properties for _DSD */, 
                Package (0x03)
                {
                    Package (0x02)
                    {
                        "linux,probed", 
                        One
                    }, 

                    Package (0x02)
                    {
                        "reset-gpios", 
                        Package (0x04)
                        {
                            \_SB.PCI0.I2C2.H05D, 
                            Zero, 
                            Zero, 
                            Zero
                        }
                    }, 

                    Package (0x02)
                    {
                        "enable-gpios", 
                        Package (0x04)
                        {
                            \_SB.PCI0.I2C2.H05D, 
                            One, 
                            Zero, 
                            Zero
                        }
                    }
                }
            })
            Name (_PR0, Package (0x01)  // _PR0: Power Resources for D0
            {
                PR02
            })
            Name (_PR3, Package (0x01)  // _PR3: Power Resources for D3hot
            {
                PR02
            })
            PowerResource (PR02, 0x00, 0x0000)
            {
                Method (_STA, 0, NotSerialized)  // _STA: Status
                {
                    Return (0x01)
                }

                Method (_ON, 0, Serialized)  // _ON_: Power On
                {
                    \_SB.PCI0.STXS (0x79)
                    \_SB.PCI0.STXS (0x7A)
                    Sleep (0x0C)
                    \_SB.PCI0.CTXS (0x79)
                    Sleep (0x78)
                }

                Method (_OFF, 0, Serialized)  // _OFF: Power Off
                {
                    \_SB.PCI0.STXS (0x79)
                    Sleep (0x02)
                    \_SB.PCI0.CTXS (0x7A)
                }
            }

            Method (_DSM, 4, Serialized)  // _DSM: Device-Specific Method
            {
                ToBuffer (Arg0, Local0)
                If ((Local0 == ToUUID ("3cdff6f7-4267-4555-ad05-b30a3d8938de") /* HID I2C Device */))
                {
                    ToInteger (Arg2, Local1)
                    If ((Local1 == Zero))
                    {
                        ToInteger (Arg1, Local2)
                        If ((Local2 == One))
                        {
                            Return (Buffer (One)
                            {
                                 0x03                                             // .
                            })
                        }
                        Else
                        {
                            Return (Buffer (One)
                            {
                                 0x00                                             // .
                            })
                        }
                    }

                    If ((Local1 == One))
                    {
                        Return (0x01)
                    }

                    Return (Buffer (One)
                    {
                         0x00                                             // .
                    })
                }

                Return (Buffer (One)
                {
                     0x00                                             // .
                })
            }
        }
    }

    Scope (\_SB.PCI0.I2C2)
    {
        Device (H015)
        {
            Name (_HID, "ELAN2513")  // _HID: Hardware ID
            Name (_CID, "PNP0C50" /* HID Protocol Device (I2C bus) */)  // _CID: Compatible ID
            Name (_UID, Zero)  // _UID: Unique ID
            Name (_DDN, "ELAN Touchscreen")  // _DDN: DOS Device Name
            Method (_STA, 0, NotSerialized)  // _STA: Status
            {
                Return (0x0F)
            }

            Name (_CRS, ResourceTemplate ()  // _CRS: Current Resource Settings
            {
                I2cSerialBusV2 (0x0015, ControllerInitiated, 0x00061A80,
                    AddressingMode7Bit, "\\_SB.PCI0.I2C2",
                    0x00, ResourceConsumer, , Exclusive,
                    )
                Interrupt (ResourceConsumer, Level, ActiveLow, Shared, ,, )
                {
                    0x0000002C,
                }
                GpioIo (Exclusive, PullDefault, 0x0000, 0x0000, IoRestrictionOutputOnly,
                    "\\_SB.PCI0.GPIO", 0x00, ResourceConsumer, ,
                    )
                    {   // Pin list
                        0x00C5
                    }
                GpioIo (Exclusive, PullDefault, 0x0000, 0x0000, IoRestrictionOutputOnly,
                    "\\_SB.PCI0.GPIO", 0x00, ResourceConsumer, ,
                    )
                    {   // Pin list
                        0x00C6
                    }
            })
            Name (_DSD, Package (0x02)  // _DSD: Device-Specific Data
            {
                ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301") /* Device Properties for _DSD */, 
                Package (0x03)
                {
                    Package (0x02)
                    {
                        "linux,probed", 
                        One
                    }, 

                    Package (0x02)
                    {
                        "reset-gpios", 
                        Package (0x04)
                        {
                            \_SB.PCI0.I2C2.H015, 
                            Zero, 
                            Zero, 
                            Zero
                        }
                    }, 

                    Package (0x02)
                    {
                        "enable-gpios", 
                        Package (0x04)
                        {
                            \_SB.PCI0.I2C2.H015, 
                            One, 
                            Zero, 
                            Zero
                        }
                    }
                }
            })
            Name (_PR0, Package (0x01)  // _PR0: Power Resources for D0
            {
                PR03
            })
            Name (_PR3, Package (0x01)  // _PR3: Power Resources for D3hot
            {
                PR03
            })
            PowerResource (PR03, 0x00, 0x0000)
            {
                Method (_STA, 0, NotSerialized)  // _STA: Status
                {
                    Return (0x01)
                }

                Method (_ON, 0, Serialized)  // _ON_: Power On
                {
                    \_SB.PCI0.STXS (0x79)
                    \_SB.PCI0.STXS (0x7A)
                    Sleep (0x0A)
                    \_SB.PCI0.CTXS (0x79)
                    Sleep (0x14)
                    \_SB.PCI0.STXS (0x42)
                    Sleep (0x82)
                }

                Method (_OFF, 0, Serialized)  // _OFF: Power Off
                {
                    \_SB.PCI0.CTXS (0x42)
                    \_SB.PCI0.STXS (0x79)
                    Sleep (0x02)
                    \_SB.PCI0.CTXS (0x7A)
                }
            }

            Method (_DSM, 4, Serialized)  // _DSM: Device-Specific Method
            {
                ToBuffer (Arg0, Local0)
                If ((Local0 == ToUUID ("3cdff6f7-4267-4555-ad05-b30a3d8938de") /* HID I2C Device */))
                {
                    ToInteger (Arg2, Local1)
                    If ((Local1 == Zero))
                    {
                        ToInteger (Arg1, Local2)
                        If ((Local2 == One))
                        {
                            Return (Buffer (One)
                            {
                                 0x03                                             // .
                            })
                        }
                        Else
                        {
                            Return (Buffer (One)
                            {
                                 0x00                                             // .
                            })
                        }
                    }

                    If ((Local1 == One))
                    {
                        Return (0x01)
                    }

                    Return (Buffer (One)
                    {
                         0x00                                             // .
                    })
                }

                Return (Buffer (One)
                {
                     0x00                                             // .
                })
            }
        }
    }

    Scope (\_SB.PCI0)
    {
        Name (RES0, Zero)
        Method (ENB0, 0, Serialized)
        {
            If ((RES0 == Zero))
            {
                If (CondRefOf (MCON))
                {
                    MCON (One, One)
                }
            }

            RES0++
        }

        Method (DSB0, 0, Serialized)
        {
            If ((RES0 > Zero))
            {
                RES0--
            }

            If ((RES0 == Zero))
            {
                If (CondRefOf (MCOF))
                {
                    MCOF (One)
                }
            }
        }

        Name (RES1, Zero)
        Method (ENB1, 0, Serialized)
        {
            If ((RES1 == Zero))
            {
                \_SB.PCI0.STXS (0x81)
            }

            RES1++
        }

        Method (DSB1, 0, Serialized)
        {
            If ((RES1 > Zero))
            {
                RES1--
            }

            If ((RES1 == Zero))
            {
                \_SB.PCI0.CTXS (0x81)
            }
        }

        Name (RES2, Zero)
        Method (ENB2, 0, Serialized)
        {
            If ((RES2 == Zero))
            {
                \_SB.PCI0.STXS (0x82)
            }

            RES2++
        }

        Method (DSB2, 0, Serialized)
        {
            If ((RES2 > Zero))
            {
                RES2--
            }

            If ((RES2 == Zero))
            {
                \_SB.PCI0.CTXS (0x82)
            }
        }

        Name (RES3, Zero)
        Method (ENB3, 0, Serialized)
        {
            If ((RES3 == Zero))
            {
                \_SB.PCI0.STXS (0x80)
            }

            RES3++
        }

        Method (DSB3, 0, Serialized)
        {
            If ((RES3 > Zero))
            {
                RES3--
            }

            If ((RES3 == Zero))
            {
                \_SB.PCI0.CTXS (0x80)
            }
        }
    }

    Scope (\_SB.PCI0.I2C3)
    {
        Device (CAM1)
        {
            PowerResource (PRIC, 0x00, 0x0000)
            {
                Name (STA, Zero)
                Method (_STA, 0, NotSerialized)  // _STA: Status
                {
                    Return (STA) /* \_SB_.PCI0.I2C3.CAM1.PRIC.STA_ */
                }

                Method (_ON, 0, Serialized)  // _ON_: Power On
                {
                    If ((STA == Zero))
                    {
                        ENB0 ()
                        ENB1 ()
                        Sleep (0x05)
                        ENB2 ()
                        Sleep (0x05)
                        DSB3 ()
                        Sleep (0x05)
                        ENB3 ()
                        Sleep (0x05)
                        STA = One
                    }
                }

                Method (_OFF, 0, Serialized)  // _OFF: Power Off
                {
                    If ((STA == One))
                    {
                        DSB0 ()
                        DSB3 ()
                        DSB2 ()
                        DSB1 ()
                        STA = Zero
                    }
                }
            }

            Name (_HID, "OVTI8856")  // _HID: Hardware ID
            Name (_UID, Zero)  // _UID: Unique ID
            Name (_DDN, "Ov 8856 Camera")  // _DDN: DOS Device Name
            Method (_STA, 0, NotSerialized)  // _STA: Status
            {
                Return (0x0F)
            }

            Name (_CRS, ResourceTemplate ()  // _CRS: Current Resource Settings
            {
                I2cSerialBusV2 (0x0036, ControllerInitiated, 0x00061A80,
                    AddressingMode7Bit, "\\_SB.PCI0.I2C3",
                    0x00, ResourceConsumer, , Exclusive,
                    )
            })
            Name (CAMD, 0x02)
            Name (_PR0, Package (0x01)  // _PR0: Power Resources for D0
            {
                PRIC
            })
            Method (_DSM, 4, NotSerialized)  // _DSM: Device-Specific Method
            {
                ToBuffer (Arg0, Local0)
                If ((Local0 == ToUUID ("822ace8f-2814-4174-a56b-5f029fe079ee") /* Unknown UUID */))
                {
                    Return ("UNKNOWN")
                }

                If ((Local0 == ToUUID ("26257549-9271-4ca4-bb43-c4899d5a4881") /* Unknown UUID */))
                {
                    ToInteger (Arg2, Local1)
                    If ((Local1 == One))
                    {
                        Return (0x02)
                    }

                    If ((Local1 == 0x02))
                    {
                        Return (0x3600)
                    }

                    If ((Local1 == 0x03))
                    {
                        Return (One)
                    }
                }

                Return (Buffer (One)
                {
                     0x00                                             // .
                })
            }

            Name (_DSD, Package (0x04)  // _DSD: Device-Specific Data
            {
                ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301") /* Device Properties for _DSD */, 
                Package (0x03)
                {
                    Package (0x02)
                    {
                        "clock-frequency", 
                        0x0124F800
                    }, 

                    Package (0x02)
                    {
                        "lens-focus", 
                        Package (0x01)
                        {
                            VCM0
                        }
                    }, 

                    Package (0x02)
                    {
                        "i2c-allow-low-power-probe", 
                        One
                    }
                }, 

                ToUUID ("dbb8e3e6-5886-4ba6-8795-1319f52a966b") /* Hierarchical Data Extension */, 
                Package (0x01)
                {
                    Package (0x02)
                    {
                        "port0", 
                        "PRT0"
                    }
                }
            })
            Name (PRT0, Package (0x04)
            {
                ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301") /* Device Properties for _DSD */, 
                Package (0x01)
                {
                    Package (0x02)
                    {
                        "port", 
                        Zero
                    }
                }, 

                ToUUID ("dbb8e3e6-5886-4ba6-8795-1319f52a966b") /* Hierarchical Data Extension */, 
                Package (0x01)
                {
                    Package (0x02)
                    {
                        "endpoint0", 
                        "EP00"
                    }
                }
            })
            Name (EP00, Package (0x02)
            {
                ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301") /* Device Properties for _DSD */, 
                Package (0x05)
                {
                    Package (0x02)
                    {
                        "endpoint", 
                        Zero
                    }, 

                    Package (0x02)
                    {
                        "clock-lanes", 
                        Zero
                    }, 

                    Package (0x02)
                    {
                        "data-lanes", 
                        Package (0x04)
                        {
                            One, 
                            0x02, 
                            0x03, 
                            0x04
                        }
                    }, 

                    Package (0x02)
                    {
                        "link-frequencies", 
                        Package (0x02)
                        {
                            0x15752A00, 
                            0x0ABA9500
                        }
                    }, 

                    Package (0x02)
                    {
                        "remote-endpoint", 
                        Package (0x03)
                        {
                            IPU0, 
                            One, 
                            Zero
                        }
                    }
                }
            })
            Method (SSDB, 0, Serialized)
            {
                Return (Buffer (0x70)
                {
                    /* 0000 */  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,  // ........
                    /* 0008 */  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,  // ........
                    /* 0010 */  0x00, 0x00, 0xA3, 0x00, 0x00, 0x00, 0x00, 0x00,  // ........
                    /* 0018 */  0x00, 0x00, 0x00, 0x00, 0x01, 0x04, 0x00, 0x00,  // ........
                    /* 0020 */  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,  // ........
                    /* 0028 */  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,  // ........
                    /* 0030 */  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,  // ........
                    /* 0038 */  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,  // ........
                    /* 0040 */  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,  // ........
                    /* 0048 */  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0C,  // ........
                    /* 0050 */  0x09, 0x00, 0x02, 0x01, 0x00, 0x01, 0x00, 0xF8,  // ........
                    /* 0058 */  0x24, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,  // $.......
                    /* 0060 */  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,  // ........
                    /* 0068 */  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00   // ........
                })
            }
        }
    }

    Scope (\_SB.PCI0)
    {
    }

    Scope (\_SB.PCI0.I2C3)
    {
        Device (VCM0)
        {
            Name (_HID, "PRP0001")  // _HID: Hardware ID
            Name (_UID, 0x03)  // _UID: Unique ID
            Name (_DDN, "DW AF DAC")  // _DDN: DOS Device Name
            Method (_STA, 0, NotSerialized)  // _STA: Status
            {
                Return (0x0F)
            }

            Name (_CRS, ResourceTemplate ()  // _CRS: Current Resource Settings
            {
                I2cSerialBusV2 (0x000C, ControllerInitiated, 0x00061A80,
                    AddressingMode7Bit, "\\_SB.PCI0.I2C3",
                    0x00, ResourceConsumer, , Exclusive,
                    )
            })
            Name (CAMD, 0x03)
            Name (_PR0, Package (0x01)  // _PR0: Power Resources for D0
            {
                \_SB.PCI0.I2C3.CAM1.PRIC
            })
            Name (_DSD, Package (0x02)  // _DSD: Device-Specific Data
            {
                ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301") /* Device Properties for _DSD */, 
                Package (0x02)
                {
                    Package (0x02)
                    {
                        "compatible", 
                        "dongwoon,dw9714"
                    }, 

                    Package (0x02)
                    {
                        "i2c-allow-low-power-probe", 
                        One
                    }
                }
            })
        }
    }

    Scope (\_SB.PCI0)
    {
    }

    Scope (\_SB.PCI0.I2C3)
    {
        Device (NVM0)
        {
            PowerResource (PRIC, 0x00, 0x0000)
            {
                Name (STA, Zero)
                Method (_STA, 0, NotSerialized)  // _STA: Status
                {
                    Return (STA) /* \_SB_.PCI0.I2C3.NVM0.PRIC.STA_ */
                }

                Method (_ON, 0, Serialized)  // _ON_: Power On
                {
                    If ((STA == Zero))
                    {
                        ENB2 ()
                        STA = One
                    }
                }

                Method (_OFF, 0, Serialized)  // _OFF: Power Off
                {
                    If ((STA == One))
                    {
                        DSB2 ()
                        STA = Zero
                    }
                }
            }

            Name (_HID, "PRP0001")  // _HID: Hardware ID
            Name (_UID, One)  // _UID: Unique ID
            Name (_DDN, "GT24C08")  // _DDN: DOS Device Name
            Method (_STA, 0, NotSerialized)  // _STA: Status
            {
                Return (0x0F)
            }

            Name (_CRS, ResourceTemplate ()  // _CRS: Current Resource Settings
            {
                I2cSerialBusV2 (0x0050, ControllerInitiated, 0x00061A80,
                    AddressingMode7Bit, "\\_SB.PCI0.I2C3",
                    0x00, ResourceConsumer, , Exclusive,
                    )
            })
            Name (_PR0, Package (0x01)  // _PR0: Power Resources for D0
            {
                PRIC
            })
            Name (_DSD, Package (0x02)  // _DSD: Device-Specific Data
            {
                ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301") /* Device Properties for _DSD */, 
                Package (0x06)
                {
                    Package (0x02)
                    {
                        "size", 
                        0x0400
                    }, 

                    Package (0x02)
                    {
                        "pagesize", 
                        One
                    }, 

                    Package (0x02)
                    {
                        "read-only", 
                        One
                    }, 

                    Package (0x02)
                    {
                        "address-width", 
                        0x08
                    }, 

                    Package (0x02)
                    {
                        "compatible", 
                        "atmel,24c08"
                    }, 

                    Package (0x02)
                    {
                        "i2c-allow-low-power-probe", 
                        One
                    }
                }
            })
        }
    }

    Scope (\_SB.PCI0.I2C4)
    {
        Device (RT58)
        {
            Name (_HID, "10EC5682")  // _HID: Hardware ID
            Name (_UID, Zero)  // _UID: Unique ID
            Name (_DDN, "Headset Codec")  // _DDN: DOS Device Name
            Method (_STA, 0, NotSerialized)  // _STA: Status
            {
                Return (0x0F)
            }

            Name (_CRS, ResourceTemplate ()  // _CRS: Current Resource Settings
            {
                I2cSerialBusV2 (0x001A, ControllerInitiated, 0x00061A80,
                    AddressingMode7Bit, "\\_SB.PCI0.I2C4",
                    0x00, ResourceConsumer, , Exclusive,
                    )
                GpioInt (Edge, ActiveBoth, Exclusive, PullDefault, 0x0000,
                    "\\_SB.PCI0.GPIO", 0x00, ResourceConsumer, ,
                    )
                    {   // Pin list
                        0x00D0
                    }
            })
            Name (_DSD, Package (0x02)  // _DSD: Device-Specific Data
            {
                ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301") /* Device Properties for _DSD */, 
                Package (0x02)
                {
                    Package (0x02)
                    {
                        "irq-gpios", 
                        Package (0x04)
                        {
                            \_SB.PCI0.I2C4.RT58, 
                            Zero, 
                            Zero, 
                            Zero
                        }
                    }, 

                    Package (0x02)
                    {
                        "realtek,jd-src", 
                        One
                    }
                }
            })
        }
    }

    Scope (\_SB.PCI0.SPI0)
    {
        Device (S001)
        {
            Name (_HID, "PRP0001")  // _HID: Hardware ID
            Name (_UID, Zero)  // _UID: Unique ID
            Method (_STA, 0, NotSerialized)  // _STA: Status
            {
                Return (0x0F)
            }

            Name (_CRS, ResourceTemplate ()  // _CRS: Current Resource Settings
            {
                SpiSerialBusV2 (0x0000, PolarityLow, FourWireMode, 0x08,
                    ControllerInitiated, 0x000F4240, ClockPolarityLow,
                    ClockPhaseFirst, "\\_SB.PCI0.SPI0",
                    0x00, ResourceConsumer, , Exclusive,
                    )
                Interrupt (ResourceConsumer, Edge, ActiveLow, Exclusive, ,, )
                {
                    0x00000024,
                }
            })
            Name (_DSD, Package (0x02)  // _DSD: Device-Specific Data
            {
                ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301") /* Device Properties for _DSD */, 
                Package (0x01)
                {
                    Package (0x02)
                    {
                        "compatible", 
                        "google,cr50"
                    }
                }
            })
        }
    }

    Scope (\_SB.DPTF)
    {
        Method (_OSC, 4, Serialized)  // _OSC: Operating System Capabilities
        {
            Local0 = SizeOf (IDSP)
            Local1 = Zero
            Local2 = Zero
            While ((Local1 < Local0))
            {
                If (((DerefOf (IDSP [Local1]) == Arg0) && (Arg1 == One)))
                {
                    Local2 = One
                }

                Local1++
            }

            If ((Local2 == One))
            {
                ^TSR0.PATD ()
                ^TSR1.PATD ()
                ^TSR2.PATD ()
                ^TSR3.PATD ()
                \_SB.PCI0.LPCB.EC0.CHGD ()
            }

            Local0 = SizeOf (IDSP)
            Local1 = Zero
            Local2 = Zero
            While ((Local1 < Local0))
            {
                If (((DerefOf (IDSP [Local1]) == Arg0) && (Arg1 == Zero)))
                {
                    Local2 = One
                }

                Local1++
            }

            If ((Local2 == One))
            {
                \_SB.PCI0.LPCB.EC0.FAND = 0xFF
            }

            Return (Arg3)
        }

        Method (TEVT, 1, NotSerialized)
        {
            ToInteger (Arg0, Local0)
            If ((Local0 == Zero))
            {
                Notify (^TSR0, 0x90) // Device-Specific
            }

            If ((Local0 == One))
            {
                Notify (^TSR1, 0x90) // Device-Specific
            }

            If ((Local0 == 0x02))
            {
                Notify (^TSR2, 0x90) // Device-Specific
            }

            If ((Local0 == 0x03))
            {
                Notify (^TSR3, 0x90) // Device-Specific
            }
        }

        Method (TPET, 0, NotSerialized)
        {
            Notify (^TSR0, 0x81) // Information Change
            Notify (^TSR1, 0x81) // Information Change
            Notify (^TSR2, 0x81) // Information Change
            Notify (^TSR3, 0x81) // Information Change
        }
    }

    Scope (\_SB.DPTF.TCHG)
    {
        Method (PPPC, 0, Serialized)
        {
            Local0 = SizeOf (PPSS ())
            Local0--
            If ((\_SB.PCI0.LPCB.EC0.ACEX == Zero))
            {
                Return (Local0)
            }

            Return (Zero)
        }

        Method (SPPC, 1, Serialized)
        {
            Local0 = DerefOf (DerefOf (PPSS () [ToInteger (Arg0)]) [0x04]
                )
            \_SB.PCI0.LPCB.EC0.CHGS (Local0)
        }
    }

    Scope (\_SB.DPTF.TFN1)
    {
        Method (_FSL, 1, Serialized)  // _FSL: Fan Set Level
        {
            \_SB.PCI0.LPCB.EC0.FAND = Arg0
        }

        Name (TFST, Package (0x03)
        {
            Zero, 
            Zero, 
            Zero
        })
        Method (_FST, 0, Serialized)  // _FST: Fan Status
        {
            TFST [One] = \_SB.PCI0.LPCB.EC0.FAND /* External reference */
            Return (TFST) /* \_SB_.DPTF.TFN1.TFST */
        }
    }

    Scope (\_SB.DPTF.TSR0)
    {
        Name (GTSH, 0x14)
        Method (_TMP, 0, Serialized)  // _TMP: Temperature
        {
            Return (\_SB.PCI0.LPCB.EC0.TSRD (Zero))
        }

        Name (PATC, 0x02)
        Method (PAT0, 1, Serialized)
        {
            \_SB.PCI0.LPCB.EC0.PAT0 (Zero, Arg0)
        }

        Method (PAT1, 1, Serialized)
        {
            \_SB.PCI0.LPCB.EC0.PAT1 (Zero, Arg0)
        }

        Method (PATD, 0, Serialized)
        {
            \_SB.PCI0.LPCB.EC0.PATD (Zero)
        }
    }

    Scope (\_SB.DPTF.TSR1)
    {
        Name (GTSH, 0x14)
        Method (_TMP, 0, Serialized)  // _TMP: Temperature
        {
            Return (\_SB.PCI0.LPCB.EC0.TSRD (One))
        }

        Name (PATC, 0x02)
        Method (PAT0, 1, Serialized)
        {
            \_SB.PCI0.LPCB.EC0.PAT0 (One, Arg0)
        }

        Method (PAT1, 1, Serialized)
        {
            \_SB.PCI0.LPCB.EC0.PAT1 (One, Arg0)
        }

        Method (PATD, 0, Serialized)
        {
            \_SB.PCI0.LPCB.EC0.PATD (One)
        }
    }

    Scope (\_SB.DPTF.TSR2)
    {
        Name (GTSH, 0x14)
        Method (_TMP, 0, Serialized)  // _TMP: Temperature
        {
            Return (\_SB.PCI0.LPCB.EC0.TSRD (0x02))
        }

        Name (PATC, 0x02)
        Method (PAT0, 1, Serialized)
        {
            \_SB.PCI0.LPCB.EC0.PAT0 (0x02, Arg0)
        }

        Method (PAT1, 1, Serialized)
        {
            \_SB.PCI0.LPCB.EC0.PAT1 (0x02, Arg0)
        }

        Method (PATD, 0, Serialized)
        {
            \_SB.PCI0.LPCB.EC0.PATD (0x02)
        }
    }

    Scope (\_SB.DPTF.TSR3)
    {
        Name (GTSH, 0x14)
        Method (_TMP, 0, Serialized)  // _TMP: Temperature
        {
            Return (\_SB.PCI0.LPCB.EC0.TSRD (0x03))
        }

        Name (PATC, 0x02)
        Method (PAT0, 1, Serialized)
        {
            \_SB.PCI0.LPCB.EC0.PAT0 (0x03, Arg0)
        }

        Method (PAT1, 1, Serialized)
        {
            \_SB.PCI0.LPCB.EC0.PAT1 (0x03, Arg0)
        }

        Method (PATD, 0, Serialized)
        {
            \_SB.PCI0.LPCB.EC0.PATD (0x03)
        }
    }

    Scope (\_SB.PCI0.LPCB.EC0.CREC)
    {
        Device (USBC)
        {
            Name (_HID, "GOOG0014")  // _HID: Hardware ID
            Name (_DDN, "ChromeOS EC Embedded Controller USB Type-C Control")  // _DDN: DOS Device Name
            Device (CON0)
            {
                Name (_ADR, Zero)  // _ADR: Address
                Name (_DSD, Package (0x02)  // _DSD: Device-Specific Data
                {
                    ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301") /* Device Properties for _DSD */, 
                    Package (0x07)
                    {
                        Package (0x02)
                        {
                            "port-number", 
                            Zero
                        }, 

                        Package (0x02)
                        {
                            "power-role", 
                            "dual"
                        }, 

                        Package (0x02)
                        {
                            "data-role", 
                            "dual"
                        }, 

                        Package (0x02)
                        {
                            "try-power-role", 
                            "source"
                        }, 

                        Package (0x02)
                        {
                            "usb2-port", 
                            \_SB.PCI0.XHCI.RHUB.HS01
                        }, 

                        Package (0x02)
                        {
                            "usb3-port", 
                            \_SB.PCI0.XHCI.RHUB.SS01
                        }, 

                        Package (0x02)
                        {
                            "port-location", 
                            "UNKNOWN"
                        }
                    }
                })
            }

            Device (CON1)
            {
                Name (_ADR, One)  // _ADR: Address
                Name (_DSD, Package (0x02)  // _DSD: Device-Specific Data
                {
                    ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301") /* Device Properties for _DSD */, 
                    Package (0x07)
                    {
                        Package (0x02)
                        {
                            "port-number", 
                            One
                        }, 

                        Package (0x02)
                        {
                            "power-role", 
                            "dual"
                        }, 

                        Package (0x02)
                        {
                            "data-role", 
                            "dual"
                        }, 

                        Package (0x02)
                        {
                            "try-power-role", 
                            "source"
                        }, 

                        Package (0x02)
                        {
                            "usb2-port", 
                            \_SB.PCI0.XHCI.RHUB.HS02
                        }, 

                        Package (0x02)
                        {
                            "usb3-port", 
                            \_SB.PCI0.XHCI.RHUB.SS02
                        }, 

                        Package (0x02)
                        {
                            "port-location", 
                            "UNKNOWN"
                        }
                    }
                })
            }
        }
    }

    Scope (_SB.PCI0.PS2K)
    {
        Name (_DSD, Package (0x02)  // _DSD: Device-Specific Data
        {
            ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301") /* Device Properties for _DSD */, 
            Package (0x02)
            {
                Package (0x02)
                {
                    "function-row-physmap", 
                    Package (0x0A)
                    {
                        0xEA, 
                        0xE9, 
                        0xE7, 
                        0x91, 
                        0x92, 
                        0x94, 
                        0x95, 
                        0xA0, 
                        0xAE, 
                        0xB0
                    }
                }, 

                Package (0x02)
                {
                    "linux,keymap", 
                    Package (0x50)
                    {
                        0x00EA009E, 
                        0x00E9009F, 
                        0x00E700AD, 
                        0x00910174, 
                        0x00920078, 
                        0x009400E0, 
                        0x009500E1, 
                        0x00A00071, 
                        0x00AE0072, 
                        0x00B00073, 
                        0x005D008E, 
                        0x00010001, 
                        0x00290029, 
                        0x00020002, 
                        0x00030003, 
                        0x00040004, 
                        0x00050005, 
                        0x00060006, 
                        0x00070007, 
                        0x00080008, 
                        0x00090009, 
                        0x000A000A, 
                        0x000B000B, 
                        0x000C000C, 
                        0x000D000D, 
                        0x007D007C, 
                        0x000E000E, 
                        0x000F000F, 
                        0x00100010, 
                        0x00110011, 
                        0x00120012, 
                        0x00130013, 
                        0x00140014, 
                        0x00150015, 
                        0x00160016, 
                        0x00170017, 
                        0x00180018, 
                        0x00190019, 
                        0x001A001A, 
                        0x001B001B, 
                        0x002B002B, 
                        0x00DB007D, 
                        0x001E001E, 
                        0x001F001F, 
                        0x00200020, 
                        0x00210021, 
                        0x00220022, 
                        0x00230023, 
                        0x00240024, 
                        0x00250025, 
                        0x00260026, 
                        0x00270027, 
                        0x00280028, 
                        0x001C001C, 
                        0x002A002A, 
                        0x00560056, 
                        0x002C002C, 
                        0x002D002D, 
                        0x002E002E, 
                        0x002F002F, 
                        0x00300030, 
                        0x00310031, 
                        0x00320032, 
                        0x00330033, 
                        0x00340034, 
                        0x00350035, 
                        0x00730059, 
                        0x00360036, 
                        0x001D001D, 
                        0x00380038, 
                        0x007B005E, 
                        0x00390039, 
                        0x0079005C, 
                        0x00B80064, 
                        0x009D0061, 
                        0x00CB0069, 
                        0x00D0006C, 
                        0x00CD006A, 
                        0x00C80067, 
                        0x00DE0074
                    }
                }
            }
        })
    }

    Scope (\_SB.PCI0.HDAS)
    {
        Device (MAXM)
        {
            Name (_HID, "MX98360A")  // _HID: Hardware ID
            Name (_UID, Zero)  // _UID: Unique ID
            Name (_DDN, "Maxim Integrated 98357A Amplifier")  // _DDN: DOS Device Name
            Method (_STA, 0, NotSerialized)  // _STA: Status
            {
                Return (0x0F)
            }

            Name (_CRS, ResourceTemplate ()  // _CRS: Current Resource Settings
            {
                GpioIo (Exclusive, PullDefault, 0x0000, 0x0000, IoRestrictionOutputOnly,
                    "\\_SB.PCI0.GPIO", 0x00, ResourceConsumer, ,
                    )
                    {   // Pin list
                        0x00D1
                    }
            })
            Name (_DSD, Package (0x02)  // _DSD: Device-Specific Data
            {
                ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301") /* Device Properties for _DSD */, 
                Package (0x02)
                {
                    Package (0x02)
                    {
                        "sdmode-gpio", 
                        Package (0x04)
                        {
                            \_SB.PCI0.HDAS.MAXM, 
                            Zero, 
                            Zero, 
                            Zero
                        }
                    }, 

                    Package (0x02)
                    {
                        "sdmode-delay", 
                        Zero
                    }
                }
            })
        }
    }

    Scope (\_SB.PCI0.XHCI.RHUB.HS01)
    {
        Name (_DDN, "Left Type-C Port")  // _DDN: DOS Device Name
        Name (_UPC, Package (0x04)  // _UPC: USB Port Capabilities
        {
            0xFF, 
            0x09, 
            Zero, 
            Zero
        })
        Name (_PLD, Package (0x01)  // _PLD: Physical Location of Device
        {
            ToPLD (
                PLD_Revision           = 0x2,
                PLD_IgnoreColor        = 0x1,
                PLD_Red                = 0x0,
                PLD_Green              = 0x0,
                PLD_Blue               = 0x0,
                PLD_Width              = 0x0,
                PLD_Height             = 0x0,
                PLD_UserVisible        = 0x1,
                PLD_Dock               = 0x0,
                PLD_Lid                = 0x0,
                PLD_Panel              = "UNKNOWN",
                PLD_VerticalPosition   = "CENTER",
                PLD_HorizontalPosition = "CENTER",
                PLD_Shape              = "OVAL",
                PLD_GroupOrientation   = 0x0,
                PLD_GroupToken         = 0x1,
                PLD_GroupPosition      = 0x1,
                PLD_Bay                = 0x0,
                PLD_Ejectable          = 0x0,
                PLD_EjectRequired      = 0x0,
                PLD_CabinetNumber      = 0x0,
                PLD_CardCageNumber     = 0x0,
                PLD_Reference          = 0x0,
                PLD_Rotation           = 0x0,
                PLD_Order              = 0x0,
                PLD_VerticalOffset     = 0x0,
                PLD_HorizontalOffset   = 0x0)

        })
    }

    Scope (\_SB.PCI0.XHCI.RHUB.HS02)
    {
        Name (_DDN, "Right Type-C Port")  // _DDN: DOS Device Name
        Name (_UPC, Package (0x04)  // _UPC: USB Port Capabilities
        {
            0xFF, 
            0x09, 
            Zero, 
            Zero
        })
        Name (_PLD, Package (0x01)  // _PLD: Physical Location of Device
        {
            ToPLD (
                PLD_Revision           = 0x2,
                PLD_IgnoreColor        = 0x1,
                PLD_Red                = 0x0,
                PLD_Green              = 0x0,
                PLD_Blue               = 0x0,
                PLD_Width              = 0x0,
                PLD_Height             = 0x0,
                PLD_UserVisible        = 0x1,
                PLD_Dock               = 0x0,
                PLD_Lid                = 0x0,
                PLD_Panel              = "UNKNOWN",
                PLD_VerticalPosition   = "CENTER",
                PLD_HorizontalPosition = "CENTER",
                PLD_Shape              = "OVAL",
                PLD_GroupOrientation   = 0x0,
                PLD_GroupToken         = 0x2,
                PLD_GroupPosition      = 0x1,
                PLD_Bay                = 0x0,
                PLD_Ejectable          = 0x0,
                PLD_EjectRequired      = 0x0,
                PLD_CabinetNumber      = 0x0,
                PLD_CardCageNumber     = 0x0,
                PLD_Reference          = 0x0,
                PLD_Rotation           = 0x0,
                PLD_Order              = 0x0,
                PLD_VerticalOffset     = 0x0,
                PLD_HorizontalOffset   = 0x0)

        })
    }

    Scope (\_SB.PCI0.XHCI.RHUB.HS03)
    {
        Name (_DDN, "Left Type-A Port")  // _DDN: DOS Device Name
        Name (_UPC, Package (0x04)  // _UPC: USB Port Capabilities
        {
            0xFF, 
            0x00, 
            Zero, 
            Zero
        })
        Name (_PLD, Package (0x01)  // _PLD: Physical Location of Device
        {
            ToPLD (
                PLD_Revision           = 0x2,
                PLD_IgnoreColor        = 0x1,
                PLD_Red                = 0x0,
                PLD_Green              = 0x0,
                PLD_Blue               = 0x0,
                PLD_Width              = 0x0,
                PLD_Height             = 0x0,
                PLD_UserVisible        = 0x1,
                PLD_Dock               = 0x0,
                PLD_Lid                = 0x0,
                PLD_Panel              = "UNKNOWN",
                PLD_VerticalPosition   = "CENTER",
                PLD_HorizontalPosition = "CENTER",
                PLD_Shape              = "HORIZONTALRECTANGLE",
                PLD_GroupOrientation   = 0x0,
                PLD_GroupToken         = 0x1,
                PLD_GroupPosition      = 0x2,
                PLD_Bay                = 0x0,
                PLD_Ejectable          = 0x0,
                PLD_EjectRequired      = 0x0,
                PLD_CabinetNumber      = 0x0,
                PLD_CardCageNumber     = 0x0,
                PLD_Reference          = 0x0,
                PLD_Rotation           = 0x0,
                PLD_Order              = 0x0,
                PLD_VerticalOffset     = 0x0,
                PLD_HorizontalOffset   = 0x0)

        })
    }

    Scope (\_SB.PCI0.XHCI.RHUB.HS06)
    {
        Name (_DDN, "Camera")  // _DDN: DOS Device Name
        Name (_UPC, Package (0x04)  // _UPC: USB Port Capabilities
        {
            0xFF, 
            0xFF, 
            Zero, 
            Zero
        })
        Name (_PLD, Package (0x01)  // _PLD: Physical Location of Device
        {
            ToPLD (
                PLD_Revision           = 0x2,
                PLD_IgnoreColor        = 0x1,
                PLD_Red                = 0x0,
                PLD_Green              = 0x0,
                PLD_Blue               = 0x0,
                PLD_Width              = 0x0,
                PLD_Height             = 0x0,
                PLD_UserVisible        = 0x0,
                PLD_Dock               = 0x0,
                PLD_Lid                = 0x0,
                PLD_Panel              = "UNKNOWN",
                PLD_VerticalPosition   = "CENTER",
                PLD_HorizontalPosition = "CENTER",
                PLD_Shape              = "UNKNOWN",
                PLD_GroupOrientation   = 0x0,
                PLD_GroupToken         = 0x0,
                PLD_GroupPosition      = 0x0,
                PLD_Bay                = 0x0,
                PLD_Ejectable          = 0x0,
                PLD_EjectRequired      = 0x0,
                PLD_CabinetNumber      = 0x0,
                PLD_CardCageNumber     = 0x0,
                PLD_Reference          = 0x0,
                PLD_Rotation           = 0x0,
                PLD_Order              = 0x0,
                PLD_VerticalOffset     = 0x0,
                PLD_HorizontalOffset   = 0x0)

        })
    }

    Scope (\_SB.PCI0.XHCI.RHUB.HS08)
    {
        Name (_DDN, "Bluetooth")  // _DDN: DOS Device Name
        Name (_UPC, Package (0x04)  // _UPC: USB Port Capabilities
        {
            0xFF, 
            0xFF, 
            Zero, 
            Zero
        })
        Name (_PLD, Package (0x01)  // _PLD: Physical Location of Device
        {
            ToPLD (
                PLD_Revision           = 0x2,
                PLD_IgnoreColor        = 0x1,
                PLD_Red                = 0x0,
                PLD_Green              = 0x0,
                PLD_Blue               = 0x0,
                PLD_Width              = 0x0,
                PLD_Height             = 0x0,
                PLD_UserVisible        = 0x0,
                PLD_Dock               = 0x0,
                PLD_Lid                = 0x0,
                PLD_Panel              = "UNKNOWN",
                PLD_VerticalPosition   = "CENTER",
                PLD_HorizontalPosition = "CENTER",
                PLD_Shape              = "UNKNOWN",
                PLD_GroupOrientation   = 0x0,
                PLD_GroupToken         = 0x0,
                PLD_GroupPosition      = 0x0,
                PLD_Bay                = 0x0,
                PLD_Ejectable          = 0x0,
                PLD_EjectRequired      = 0x0,
                PLD_CabinetNumber      = 0x0,
                PLD_CardCageNumber     = 0x0,
                PLD_Reference          = 0x0,
                PLD_Rotation           = 0x0,
                PLD_Order              = 0x0,
                PLD_VerticalOffset     = 0x0,
                PLD_HorizontalOffset   = 0x0)

        })
        Name (_CRS, ResourceTemplate ()  // _CRS: Current Resource Settings
        {
            GpioIo (Exclusive, PullDefault, 0x0000, 0x0000, IoRestrictionOutputOnly,
                "\\_SB.PCI0.GPIO", 0x00, ResourceConsumer, ,
                )
                {   // Pin list
                    0x00B3
                }
        })
        Name (_DSD, Package (0x02)  // _DSD: Device-Specific Data
        {
            ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301") /* Device Properties for _DSD */, 
            Package (0x01)
            {
                Package (0x02)
                {
                    "reset-gpio", 
                    Package (0x04)
                    {
                        \_SB.PCI0.XHCI.RHUB.HS08, 
                        Zero, 
                        Zero, 
                        One
                    }
                }
            }
        })
    }

    Scope (\_SB.PCI0.XHCI.RHUB.SS01)
    {
        Name (_DDN, "Left Type-C Port")  // _DDN: DOS Device Name
        Name (_UPC, Package (0x04)  // _UPC: USB Port Capabilities
        {
            0xFF, 
            0x09, 
            Zero, 
            Zero
        })
        Name (_PLD, Package (0x01)  // _PLD: Physical Location of Device
        {
            ToPLD (
                PLD_Revision           = 0x2,
                PLD_IgnoreColor        = 0x1,
                PLD_Red                = 0x0,
                PLD_Green              = 0x0,
                PLD_Blue               = 0x0,
                PLD_Width              = 0x0,
                PLD_Height             = 0x0,
                PLD_UserVisible        = 0x1,
                PLD_Dock               = 0x0,
                PLD_Lid                = 0x0,
                PLD_Panel              = "UNKNOWN",
                PLD_VerticalPosition   = "CENTER",
                PLD_HorizontalPosition = "CENTER",
                PLD_Shape              = "OVAL",
                PLD_GroupOrientation   = 0x0,
                PLD_GroupToken         = 0x1,
                PLD_GroupPosition      = 0x1,
                PLD_Bay                = 0x0,
                PLD_Ejectable          = 0x0,
                PLD_EjectRequired      = 0x0,
                PLD_CabinetNumber      = 0x0,
                PLD_CardCageNumber     = 0x0,
                PLD_Reference          = 0x0,
                PLD_Rotation           = 0x0,
                PLD_Order              = 0x0,
                PLD_VerticalOffset     = 0x0,
                PLD_HorizontalOffset   = 0x0)

        })
    }

    Scope (\_SB.PCI0.XHCI.RHUB.SS02)
    {
        Name (_DDN, "Right Type-C Port")  // _DDN: DOS Device Name
        Name (_UPC, Package (0x04)  // _UPC: USB Port Capabilities
        {
            0xFF, 
            0x09, 
            Zero, 
            Zero
        })
        Name (_PLD, Package (0x01)  // _PLD: Physical Location of Device
        {
            ToPLD (
                PLD_Revision           = 0x2,
                PLD_IgnoreColor        = 0x1,
                PLD_Red                = 0x0,
                PLD_Green              = 0x0,
                PLD_Blue               = 0x0,
                PLD_Width              = 0x0,
                PLD_Height             = 0x0,
                PLD_UserVisible        = 0x1,
                PLD_Dock               = 0x0,
                PLD_Lid                = 0x0,
                PLD_Panel              = "UNKNOWN",
                PLD_VerticalPosition   = "CENTER",
                PLD_HorizontalPosition = "CENTER",
                PLD_Shape              = "OVAL",
                PLD_GroupOrientation   = 0x0,
                PLD_GroupToken         = 0x2,
                PLD_GroupPosition      = 0x1,
                PLD_Bay                = 0x0,
                PLD_Ejectable          = 0x0,
                PLD_EjectRequired      = 0x0,
                PLD_CabinetNumber      = 0x0,
                PLD_CardCageNumber     = 0x0,
                PLD_Reference          = 0x0,
                PLD_Rotation           = 0x0,
                PLD_Order              = 0x0,
                PLD_VerticalOffset     = 0x0,
                PLD_HorizontalOffset   = 0x0)

        })
    }

    Scope (\_SB.PCI0.XHCI.RHUB.SS03)
    {
        Name (_DDN, "Left Type-A Port")  // _DDN: DOS Device Name
        Name (_UPC, Package (0x04)  // _UPC: USB Port Capabilities
        {
            0xFF, 
            0x03, 
            Zero, 
            Zero
        })
        Name (_PLD, Package (0x01)  // _PLD: Physical Location of Device
        {
            ToPLD (
                PLD_Revision           = 0x2,
                PLD_IgnoreColor        = 0x1,
                PLD_Red                = 0x0,
                PLD_Green              = 0x0,
                PLD_Blue               = 0x0,
                PLD_Width              = 0x0,
                PLD_Height             = 0x0,
                PLD_UserVisible        = 0x1,
                PLD_Dock               = 0x0,
                PLD_Lid                = 0x0,
                PLD_Panel              = "UNKNOWN",
                PLD_VerticalPosition   = "CENTER",
                PLD_HorizontalPosition = "CENTER",
                PLD_Shape              = "HORIZONTALRECTANGLE",
                PLD_GroupOrientation   = 0x0,
                PLD_GroupToken         = 0x1,
                PLD_GroupPosition      = 0x2,
                PLD_Bay                = 0x0,
                PLD_Ejectable          = 0x0,
                PLD_EjectRequired      = 0x0,
                PLD_CabinetNumber      = 0x0,
                PLD_CardCageNumber     = 0x0,
                PLD_Reference          = 0x0,
                PLD_Rotation           = 0x0,
                PLD_Order              = 0x0,
                PLD_VerticalOffset     = 0x0,
                PLD_HorizontalOffset   = 0x0)

        })
    }

    Scope (\_SB.PCI0.XHCI.RHUB.HS04)
    {
        Name (_DDN, "Right Type-A Port")  // _DDN: DOS Device Name
        Name (_UPC, Package (0x04)  // _UPC: USB Port Capabilities
        {
            0xFF, 
            0x00, 
            Zero, 
            Zero
        })
        Name (_PLD, Package (0x01)  // _PLD: Physical Location of Device
        {
            ToPLD (
                PLD_Revision           = 0x2,
                PLD_IgnoreColor        = 0x1,
                PLD_Red                = 0x0,
                PLD_Green              = 0x0,
                PLD_Blue               = 0x0,
                PLD_Width              = 0x0,
                PLD_Height             = 0x0,
                PLD_UserVisible        = 0x1,
                PLD_Dock               = 0x0,
                PLD_Lid                = 0x0,
                PLD_Panel              = "UNKNOWN",
                PLD_VerticalPosition   = "CENTER",
                PLD_HorizontalPosition = "CENTER",
                PLD_Shape              = "HORIZONTALRECTANGLE",
                PLD_GroupOrientation   = 0x0,
                PLD_GroupToken         = 0x2,
                PLD_GroupPosition      = 0x2,
                PLD_Bay                = 0x0,
                PLD_Ejectable          = 0x0,
                PLD_EjectRequired      = 0x0,
                PLD_CabinetNumber      = 0x0,
                PLD_CardCageNumber     = 0x0,
                PLD_Reference          = 0x0,
                PLD_Rotation           = 0x0,
                PLD_Order              = 0x0,
                PLD_VerticalOffset     = 0x0,
                PLD_HorizontalOffset   = 0x0)

        })
    }

    Scope (\_SB.PCI0.XHCI.RHUB.SS04)
    {
        Name (_DDN, "Right Type-A Port")  // _DDN: DOS Device Name
        Name (_UPC, Package (0x04)  // _UPC: USB Port Capabilities
        {
            0xFF, 
            0x03, 
            Zero, 
            Zero
        })
        Name (_PLD, Package (0x01)  // _PLD: Physical Location of Device
        {
            ToPLD (
                PLD_Revision           = 0x2,
                PLD_IgnoreColor        = 0x1,
                PLD_Red                = 0x0,
                PLD_Green              = 0x0,
                PLD_Blue               = 0x0,
                PLD_Width              = 0x0,
                PLD_Height             = 0x0,
                PLD_UserVisible        = 0x1,
                PLD_Dock               = 0x0,
                PLD_Lid                = 0x0,
                PLD_Panel              = "UNKNOWN",
                PLD_VerticalPosition   = "CENTER",
                PLD_HorizontalPosition = "CENTER",
                PLD_Shape              = "HORIZONTALRECTANGLE",
                PLD_GroupOrientation   = 0x0,
                PLD_GroupToken         = 0x2,
                PLD_GroupPosition      = 0x2,
                PLD_Bay                = 0x0,
                PLD_Ejectable          = 0x0,
                PLD_EjectRequired      = 0x0,
                PLD_CabinetNumber      = 0x0,
                PLD_CardCageNumber     = 0x0,
                PLD_Reference          = 0x0,
                PLD_Rotation           = 0x0,
                PLD_Order              = 0x0,
                PLD_VerticalOffset     = 0x0,
                PLD_HorizontalOffset   = 0x0)

        })
    }
}

