
#define OPCODE_ALIAS(code)  opcode_##code:
#define DONE                goto next;
#define DONE_FAST           { if (xpos >= xpos_limit_local) goto finish; insn = GET_CODE_BYTE(); xpos += cycles[insn]; goto *opcode[insn]; }
    static const void *opcode[256] __attribute__((section(".dtcm"))) =
    {
        &&opcode_00, &&opcode_01, &&opcode_02, &&opcode_03,
        &&opcode_04, &&opcode_05, &&opcode_06, &&opcode_07,
        &&opcode_08, &&opcode_09, &&opcode_0a, &&opcode_0b,
        &&opcode_0c, &&opcode_0d, &&opcode_0e, &&opcode_0f,

        &&opcode_10, &&opcode_11, &&opcode_12, &&opcode_13,
        &&opcode_14, &&opcode_15, &&opcode_16, &&opcode_17,
        &&opcode_18, &&opcode_19, &&opcode_1a, &&opcode_1b,
        &&opcode_1c, &&opcode_1d, &&opcode_1e, &&opcode_1f,

        &&opcode_20, &&opcode_21, &&opcode_22, &&opcode_23,
        &&opcode_24, &&opcode_25, &&opcode_26, &&opcode_27,
        &&opcode_28, &&opcode_29, &&opcode_2a, &&opcode_2b,
        &&opcode_2c, &&opcode_2d, &&opcode_2e, &&opcode_2f,

        &&opcode_30, &&opcode_31, &&opcode_32, &&opcode_33,
        &&opcode_34, &&opcode_35, &&opcode_36, &&opcode_37,
        &&opcode_38, &&opcode_39, &&opcode_3a, &&opcode_3b,
        &&opcode_3c, &&opcode_3d, &&opcode_3e, &&opcode_3f,

        &&opcode_40, &&opcode_41, &&opcode_42, &&opcode_43,
        &&opcode_44, &&opcode_45, &&opcode_46, &&opcode_47,
        &&opcode_48, &&opcode_49, &&opcode_4a, &&opcode_4b,
        &&opcode_4c, &&opcode_4d, &&opcode_4e, &&opcode_4f,

        &&opcode_50, &&opcode_51, &&opcode_52, &&opcode_53,
        &&opcode_54, &&opcode_55, &&opcode_56, &&opcode_57,
        &&opcode_58, &&opcode_59, &&opcode_5a, &&opcode_5b,
        &&opcode_5c, &&opcode_5d, &&opcode_5e, &&opcode_5f,

        &&opcode_60, &&opcode_61, &&opcode_62, &&opcode_63,
        &&opcode_64, &&opcode_65, &&opcode_66, &&opcode_67,
        &&opcode_68, &&opcode_69, &&opcode_6a, &&opcode_6b,
        &&opcode_6c, &&opcode_6d, &&opcode_6e, &&opcode_6f,

        &&opcode_70, &&opcode_71, &&opcode_72, &&opcode_73,
        &&opcode_74, &&opcode_75, &&opcode_76, &&opcode_77,
        &&opcode_78, &&opcode_79, &&opcode_7a, &&opcode_7b,
        &&opcode_7c, &&opcode_7d, &&opcode_7e, &&opcode_7f,

        &&opcode_80, &&opcode_81, &&opcode_82, &&opcode_83,
        &&opcode_84, &&opcode_85, &&opcode_86, &&opcode_87,
        &&opcode_88, &&opcode_89, &&opcode_8a, &&opcode_8b,
        &&opcode_8c, &&opcode_8d, &&opcode_8e, &&opcode_8f,

        &&opcode_90, &&opcode_91, &&opcode_92, &&opcode_93,
        &&opcode_94, &&opcode_95, &&opcode_96, &&opcode_97,
        &&opcode_98, &&opcode_99, &&opcode_9a, &&opcode_9b,
        &&opcode_9c, &&opcode_9d, &&opcode_9e, &&opcode_9f,

        &&opcode_a0, &&opcode_a1, &&opcode_a2, &&opcode_a3,
        &&opcode_a4, &&opcode_a5, &&opcode_a6, &&opcode_a7,
        &&opcode_a8, &&opcode_a9, &&opcode_aa, &&opcode_ab,
        &&opcode_ac, &&opcode_ad, &&opcode_ae, &&opcode_af,

        &&opcode_b0, &&opcode_b1, &&opcode_b2, &&opcode_b3,
        &&opcode_b4, &&opcode_b5, &&opcode_b6, &&opcode_b7,
        &&opcode_b8, &&opcode_b9, &&opcode_ba, &&opcode_bb,
        &&opcode_bc, &&opcode_bd, &&opcode_be, &&opcode_bf,

        &&opcode_c0, &&opcode_c1, &&opcode_c2, &&opcode_c3,
        &&opcode_c4, &&opcode_c5, &&opcode_c6, &&opcode_c7,
        &&opcode_c8, &&opcode_c9, &&opcode_ca, &&opcode_cb,
        &&opcode_cc, &&opcode_cd, &&opcode_ce, &&opcode_cf,

        &&opcode_d0, &&opcode_d1, &&opcode_d2, &&opcode_d3,
        &&opcode_d4, &&opcode_d5, &&opcode_d6, &&opcode_d7,
        &&opcode_d8, &&opcode_d9, &&opcode_da, &&opcode_db,
        &&opcode_dc, &&opcode_dd, &&opcode_de, &&opcode_df,

        &&opcode_e0, &&opcode_e1, &&opcode_e2, &&opcode_e3,
        &&opcode_e4, &&opcode_e5, &&opcode_e6, &&opcode_e7,
        &&opcode_e8, &&opcode_e9, &&opcode_ea, &&opcode_eb,
        &&opcode_ec, &&opcode_ed, &&opcode_ee, &&opcode_ef,

        &&opcode_f0, &&opcode_f1, &&opcode_f2, &&opcode_f3,
        &&opcode_f4, &&opcode_f5, &&opcode_f6, &&opcode_f7,
        &&opcode_f8, &&opcode_f9, &&opcode_fa, &&opcode_fb,
        &&opcode_fc, &&opcode_fd, &&opcode_fe, &&opcode_ff,
    };

#define OPCODE(code) OPCODE_ALIAS(code)
    UWORD addr;
    UBYTE data;
    UBYTE S;
    UBYTE A,X,Y;
    ULONG PC;
#define insn data

/*
   This used to be in the main loop but has been removed to improve
   execution speed. It does not seem to have any adverse effect on
   the emulation for two reasons:

   1. NMI's will can only be raised in antic.c - there is
      no way an NMI can be generated whilst in this routine.

   2. The timing of the IRQs are not that critical. */

    if (wsync_halt) {
        if (limit < WSYNC_C)
            return;
        xpos = WSYNC_C;
        wsync_halt = 0;
    }
    xpos_limit = limit;         /* needed for WSYNC store inside ANTIC */
    int xpos_limit_local = limit;

    UPDATE_LOCAL_REGS;

    CPUCHECKIRQ;

// A jump to the next instruction will land us here just before the test on xpos
next:

    while (xpos < xpos_limit_local)
    {
        insn = GET_CODE_BYTE();
        xpos += cycles[insn];
        goto *opcode[insn];

    OPCODE(00)              /* BRK */
        PC++;
        PHPC;
        PHPB1;
        SetI;
        SET_PC(dGetWordAligned(0xfffe));
        DONE

    OPCODE(01)              /* ORA (ab,x) */
        INDIRECT_X;
        ORA(GetByte(addr));
        DONE

    OPCODE(03)              /* ASO (ab,x) [unofficial - ASL then ORA with Acc] */
        INDIRECT_X;

    aso:
        RMW_GetByte(data, addr);
        C = (data & 0x80) ? 1 : 0;
        data <<= 1;
        PutByte(addr, data);
        Z = N = A |= data;
        DONE

    OPCODE_ALIAS(04)        /* NOP ab [unofficial - skip byte] */
    OPCODE_ALIAS(44)
    OPCODE(64)
        PC++;
        DONE

    OPCODE_ALIAS(14)        /* NOP ab,x [unofficial - skip byte] */
    OPCODE_ALIAS(34)
    OPCODE_ALIAS(54)
    OPCODE_ALIAS(74)
    OPCODE_ALIAS(d4)
    OPCODE(f4)
        PC++;
        DONE

    OPCODE_ALIAS(80)        /* NOP #ab [unofficial - skip byte] */
    OPCODE_ALIAS(82)
    OPCODE_ALIAS(89)
    OPCODE_ALIAS(c2)
    OPCODE(e2)
        PC++;
        DONE

    OPCODE(05)              /* ORA ab */
        ZPAGE;
        ORA(dGetByte(addr));
        DONE

    OPCODE(06)              /* ASL ab */
        ZPAGE;
        data = dGetByte(addr);
        C = (data & 0x80) ? 1 : 0;
        Z = N = data << 1;
        dPutByte(addr, Z);
        DONE

    OPCODE(07)              /* ASO ab [unofficial - ASL then ORA with Acc] */
        ZPAGE;

    aso_zpage:
        data = dGetByte(addr);
        C = (data & 0x80) ? 1 : 0;
        data <<= 1;
        dPutByte(addr, data);
        Z = N = A |= data;
        DONE

    OPCODE(08)              /* PHP */
        PHPB1;
        DONE

    OPCODE(09)              /* ORA #ab */
        ORA(IMMEDIATE);
        DONE

    OPCODE(0a)              /* ASL */
        C = (A & 0x80) ? 1 : 0;
        Z = N = A <<= 1;
        DONE

    OPCODE_ALIAS(0b)        /* ANC #ab [unofficial - AND then copy N to C (Fox) */
    OPCODE(2b)
        AND(IMMEDIATE);
        C = N >= 0x80;
        DONE

    OPCODE(0c)              /* NOP abcd [unofficial - skip word] */
        PC += 2;
        DONE

    OPCODE(0d)              /* ORA abcd */
        ABSOLUTE;
        ORA(GetByte(addr));
        DONE

    OPCODE(0e)              /* ASL abcd */
        ABSOLUTE;
        RMW_GetByte(data, addr);
        C = (data & 0x80) ? 1 : 0;
        Z = N = data << 1;
        PutByte(addr, Z);
        DONE

    OPCODE(0f)              /* ASO abcd [unofficial - ASL then ORA with Acc] */
        ABSOLUTE;
        goto aso;

    OPCODE(10)              /* BPL */
        BRANCH(!(N & 0x80))

    OPCODE(11)              /* ORA (ab),y */
        INDIRECT_Y;
        NCYCLES_Y;
        ORA(GetByte(addr));
        DONE

    OPCODE(13)              /* ASO (ab),y [unofficial - ASL then ORA with Acc] */
        INDIRECT_Y;
        goto aso;

    OPCODE(15)              /* ORA ab,x */
        ZPAGE_X;
        ORA(zGetByte(addr));
        DONE

    OPCODE(16)              /* ASL ab,x */
        ZPAGE_X;
        data = zGetByte(addr);
        C = (data & 0x80) ? 1 : 0;
        Z = N = data << 1;
        dPutByte(addr, Z);
        DONE

    OPCODE(17)              /* ASO ab,x [unofficial - ASL then ORA with Acc] */
        ZPAGE_X;
        goto aso_zpage;

    OPCODE(18)              /* CLC */
        C = 0;
        DONE

    OPCODE(19)              /* ORA abcd,y */
        ABSOLUTE_Y;
        NCYCLES_Y;
        ORA(GetByte(addr));
        DONE

    OPCODE(1b)              /* ASO abcd,y [unofficial - ASL then ORA with Acc] */
        ABSOLUTE_Y;
        goto aso;

    OPCODE_ALIAS(1c)        /* NOP abcd,x [unofficial - skip word] */
    OPCODE_ALIAS(3c)
    OPCODE_ALIAS(5c)
    OPCODE_ALIAS(7c)
    OPCODE_ALIAS(dc)
    OPCODE(fc)
        if (OP_BYTE + X >= 0x100)
            xpos++;
        PC += 2;
        DONE

    OPCODE(1d)              /* ORA abcd,x */
        ABSOLUTE_X;
        NCYCLES_X;
        ORA(GetByte(addr));
        DONE

    OPCODE(1e)              /* ASL abcd,x */
        ABSOLUTE_X;
        RMW_GetByte(data, addr);
        C = (data & 0x80) ? 1 : 0;
        Z = N = data << 1;
        PutByte(addr, Z);
        DONE

    OPCODE(1f)              /* ASO abcd,x [unofficial - ASL then ORA with Acc] */
        ABSOLUTE_X;
        goto aso;

    OPCODE(20)              /* JSR abcd */
        {
            UWORD retaddr = GET_PC() + 1;
            PHW(retaddr);
        }
        SET_PC(OP_WORD);
        DONE_FAST

    OPCODE(21)              /* AND (ab,x) */
        INDIRECT_X;
        AND(GetByte(addr));
        DONE

    OPCODE(23)              /* RLA (ab,x) [unofficial - ROL Mem, then AND with A] */
        INDIRECT_X;

    rla:
        RMW_GetByte(data, addr);
        if (C) {
            C = (data & 0x80) ? 1 : 0;
            data = (data << 1) + 1;
        }
        else {
            C = (data & 0x80) ? 1 : 0;
            data = (data << 1);
        }
        PutByte(addr, data);
        Z = N = A &= data;
        DONE

    OPCODE(24)              /* BIT ab */
        ZPAGE;
        N = dGetByte(addr);
#ifndef NO_V_FLAG_VARIABLE
        V = N & 0x40;
#else
        regP = (regP & 0xbf) + (N & 0x40);
#endif
        Z = (A & N);
        DONE

    OPCODE(25)              /* AND ab */
        ZPAGE;
        AND(dGetByte(addr));
        DONE

    OPCODE(26)              /* ROL ab */
        ZPAGE;
        data = dGetByte(addr);
        Z = N = (data << 1) + C;
        C = (data & 0x80) ? 1 : 0;
        dPutByte(addr, Z);
        DONE

    OPCODE(27)              /* RLA ab [unofficial - ROL Mem, then AND with A] */
        ZPAGE;

    rla_zpage:
        data = dGetByte(addr);
        if (C) {
            C = (data & 0x80) ? 1 : 0;
            data = (data << 1) + 1;
        }
        else {
            C = (data & 0x80) ? 1 : 0;
            data = (data << 1);
        }
        dPutByte(addr, data);
        Z = N = A &= data;
        DONE

    OPCODE(28)              /* PLP */
        PLP;
        CPUCHECKIRQ;
        DONE

    OPCODE(29)              /* AND #ab */
        AND(IMMEDIATE);
        DONE

    OPCODE(2a)              /* ROL */
        Z = N = (A << 1) + C;
        C = (A & 0x80) ? 1 : 0;
        A = Z;
        DONE

    OPCODE(2c)              /* BIT abcd */
        ABSOLUTE;
        N = GetByte(addr);
#ifndef NO_V_FLAG_VARIABLE
        V = N & 0x40;
#else
        regP = (regP & 0xbf) + (N & 0x40);
#endif
        Z = (A & N);
        DONE

    OPCODE(2d)              /* AND abcd */
        ABSOLUTE;
        AND(GetByte(addr));
        DONE

    OPCODE(2e)              /* ROL abcd */
        ABSOLUTE;
        RMW_GetByte(data, addr);
        Z = N = (data << 1) + C;
        C = (data & 0x80) ? 1 : 0;
        PutByte(addr, Z);
        DONE

    OPCODE(2f)              /* RLA abcd [unofficial - ROL Mem, then AND with A] */
        ABSOLUTE;
        goto rla;

    OPCODE(30)              /* BMI */
        BRANCH(N & 0x80)

    OPCODE(31)              /* AND (ab),y */
        INDIRECT_Y;
        NCYCLES_Y;
        AND(GetByte(addr));
        DONE

    OPCODE(33)              /* RLA (ab),y [unofficial - ROL Mem, then AND with A] */
        INDIRECT_Y;
        goto rla;

    OPCODE(35)              /* AND ab,x */
        ZPAGE_X;
        AND(zGetByte(addr));
        DONE

    OPCODE(36)              /* ROL ab,x */
        ZPAGE_X;
        data = zGetByte(addr);
        Z = N = (data << 1) + C;
        C = (data & 0x80) ? 1 : 0;
        dPutByte(addr, Z);
        DONE

    OPCODE(37)              /* RLA ab,x [unofficial - ROL Mem, then AND with A] */
        ZPAGE_X;
        goto rla_zpage;

    OPCODE(38)              /* SEC */
        C = 1;
        DONE

    OPCODE(39)              /* AND abcd,y */
        ABSOLUTE_Y;
        NCYCLES_Y;
        AND(GetByte(addr));
        DONE

    OPCODE(3b)              /* RLA abcd,y [unofficial - ROL Mem, then AND with A] */
        ABSOLUTE_Y;
        goto rla;

    OPCODE(3d)              /* AND abcd,x */
        ABSOLUTE_X;
        NCYCLES_X;
        AND(GetByte(addr));
        DONE

    OPCODE(3e)              /* ROL abcd,x */
        ABSOLUTE_X;
        RMW_GetByte(data, addr);
        Z = N = (data << 1) + C;
        C = (data & 0x80) ? 1 : 0;
        PutByte(addr, Z);
        DONE

    OPCODE(3f)              /* RLA abcd,x [unofficial - ROL Mem, then AND with A] */
        ABSOLUTE_X;
        goto rla;

    OPCODE(40)              /* RTI */
        PLP;
        data = PL;
        SET_PC((PL << 8) + data);
        CPUCHECKIRQ;
        DONE

    OPCODE(41)              /* EOR (ab,x) */
        INDIRECT_X;
        EOR(GetByte(addr));
        DONE

    OPCODE(43)              /* LSE (ab,x) [unofficial - LSR then EOR result with A] */
        INDIRECT_X;

    lse:
        RMW_GetByte(data, addr);
        C = data & 1;
        data >>= 1;
        PutByte(addr, data);
        Z = N = A ^= data;
        DONE

    OPCODE(45)              /* EOR ab */
        ZPAGE;
        EOR(dGetByte(addr));
        DONE

    OPCODE(46)              /* LSR ab */
        ZPAGE;
        data = dGetByte(addr);
        C = data & 1;
        Z = data >> 1;
        N = 0;
        dPutByte(addr, Z);
        DONE

    OPCODE(47)              /* LSE ab [unofficial - LSR then EOR result with A] */
        ZPAGE;

    lse_zpage:
        data = dGetByte(addr);
        C = data & 1;
        data >>= 1;
        dPutByte(addr, data);
        Z = N = A ^= data;
        DONE

    OPCODE(48)              /* PHA */
        PH(A);
        DONE

    OPCODE(49)              /* EOR #ab */
        EOR(IMMEDIATE);
        DONE

    OPCODE(4a)              /* LSR */
        C = A & 1;
        Z = N = A >>= 1;
        DONE

    OPCODE(4b)              /* ALR #ab [unofficial - Acc AND Data, LSR result] */
        data = A & IMMEDIATE;
        C = data & 1;
        Z = N = A = (data >> 1);
        DONE

    OPCODE(4c)              /* JMP abcd */
        SET_PC(OP_WORD);
        DONE

    OPCODE(4d)              /* EOR abcd */
        ABSOLUTE;
        EOR(GetByte(addr));
        DONE

    OPCODE(4e)              /* LSR abcd */
        ABSOLUTE;
        RMW_GetByte(data, addr);
        C = data & 1;
        Z = data >> 1;
        N = 0;
        PutByte(addr, Z);
        DONE

    OPCODE(4f)              /* LSE abcd [unofficial - LSR then EOR result with A] */
        ABSOLUTE;
        goto lse;

    OPCODE(50)              /* BVC */
#ifndef NO_V_FLAG_VARIABLE
        BRANCH(!V)
#else
        BRANCH(!(regP & 0x40))
#endif

    OPCODE(51)              /* EOR (ab),y */
        INDIRECT_Y;
        NCYCLES_Y;
        EOR(GetByte(addr));
        DONE

    OPCODE(53)              /* LSE (ab),y [unofficial - LSR then EOR result with A] */
        INDIRECT_Y;
        goto lse;

    OPCODE(55)              /* EOR ab,x */
        ZPAGE_X;
        EOR(zGetByte(addr));
        DONE

    OPCODE(56)              /* LSR ab,x */
        ZPAGE_X;
        data = zGetByte(addr);
        C = data & 1;
        Z = data >> 1;
        N = 0;
        dPutByte(addr, Z);
        DONE

    OPCODE(57)              /* LSE ab,x [unofficial - LSR then EOR result with A] */
        ZPAGE_X;
        goto lse_zpage;

    OPCODE(58)              /* CLI */
        ClrI;
        CPUCHECKIRQ;
        DONE

    OPCODE(59)              /* EOR abcd,y */
        ABSOLUTE_Y;
        NCYCLES_Y;
        EOR(GetByte(addr));
        DONE

    OPCODE(5b)              /* LSE abcd,y [unofficial - LSR then EOR result with A] */
        ABSOLUTE_Y;
        goto lse;

    OPCODE(5d)              /* EOR abcd,x */
        ABSOLUTE_X;
        NCYCLES_X;
        EOR(GetByte(addr));
        DONE

    OPCODE(5e)              /* LSR abcd,x */
        ABSOLUTE_X;
        RMW_GetByte(data, addr);
        C = data & 1;
        Z = data >> 1;
        N = 0;
        PutByte(addr, Z);
        DONE

    OPCODE(5f)              /* LSE abcd,x [unofficial - LSR then EOR result with A] */
        ABSOLUTE_X;
        goto lse;

    OPCODE(60)              /* RTS */
        data = PL;
        SET_PC((PL << 8) + data + 1);
        DONE_FAST

    OPCODE(61)              /* ADC (ab,x) */
        INDIRECT_X;
        data = GetByte(addr);
        goto adc;

    OPCODE(63)              /* RRA (ab,x) [unofficial - ROR Mem, then ADC to Acc] */
        INDIRECT_X;

    rra:
        RMW_GetByte(data, addr);
        if (C) {
            C = data & 1;
            data = (data >> 1) + 0x80;
        }
        else {
            C = data & 1;
            data >>= 1;
        }
        PutByte(addr, data);
        goto adc;

    OPCODE(65)              /* ADC ab */
        ZPAGE;
        data = zGetByte(addr);
        goto adc;

    OPCODE(66)              /* ROR ab */
        ZPAGE;
        data = zGetByte(addr);
        Z = N = (C << 7) + (data >> 1);
        C = data & 1;
        dPutByte(addr, Z);
        DONE

    OPCODE(67)              /* RRA ab [unofficial - ROR Mem, then ADC to Acc] */
        ZPAGE;

    rra_zpage:
        data = zGetByte(addr);
        if (C) {
            C = data & 1;
            data = (data >> 1) + 0x80;
        }
        else {
            C = data & 1;
            data >>= 1;
        }
        dPutByte(addr, data);
        goto adc;

    OPCODE(68)              /* PLA */
        Z = N = A = PL;
        DONE

    OPCODE(69)              /* ADC #ab */
        data = IMMEDIATE;
        goto adc;

    OPCODE(6a)              /* ROR */
        Z = N = (C << 7) + (A >> 1);
        C = A & 1;
        A = Z;
        DONE

    OPCODE(6b)              /* ARR #ab [unofficial - Acc AND Data, ROR result] */
        /* It does some 'BCD fixup' if D flag is set */
        /* MPC 05/24/00 */
        data = A & IMMEDIATE;
        if (regP & D_FLAG) {
            UBYTE temp = (data >> 1) + (C << 7);
            Z = N = temp;
#ifndef NO_V_FLAG_VARIABLE
            V = ((temp ^ data) & 0x40);
#else
            regP = (regP & 0xbf) + ((temp ^ data) & 0x40);
#endif
            if ((data & 0x0F) + (data & 0x01) > 5)
                temp = (temp & 0xF0) + ((temp + 0x6) & 0x0F);
            if (data + (data & 0x10) >= 0x60) {
                temp += 0x60;
                C = 1;
            }
            else
                C = 0;
            A = (UBYTE) temp;
        }
        else {
            Z = N = A = (data >> 1) + (C << 7);
            C = data >> 7;
#ifndef NO_V_FLAG_VARIABLE
            V = C ^ ((A >> 5) & 1);
#else
            regP = (regP & 0xbf) + ((A ^ data) & 0x40);
#endif
        }
        DONE

    OPCODE(6c)              /* JMP (abcd) */
        ABSOLUTE;
#ifdef CPU65C02
        /* XXX: if ((UBYTE) addr == 0xff) xpos++; */
        SET_PC(dGetWord(addr));
#else
        /* original 6502 had a bug in JMP (addr) when addr crossed page boundary */
        if ((UBYTE) addr == 0xff)
            SET_PC((dGetByte(addr - 0xff) << 8) + dGetByte(addr));
        else
            SET_PC(dGetWord(addr));
#endif
        DONE

    OPCODE(6d)              /* ADC abcd */
        ABSOLUTE;
        data = GetByte(addr);
        goto adc;

    OPCODE(6e)              /* ROR abcd */
        ABSOLUTE;
        RMW_GetByte(data, addr);
        Z = N = (C << 7) + (data >> 1);
        C = data & 1;
        PutByte(addr, Z);
        DONE

    OPCODE(6f)              /* RRA abcd [unofficial - ROR Mem, then ADC to Acc] */
        ABSOLUTE;
        goto rra;

    OPCODE(70)              /* BVS */
#ifndef NO_V_FLAG_VARIABLE
        BRANCH(V)
#else
        BRANCH(regP & 0x40)
#endif

    OPCODE(71)              /* ADC (ab),y */
        INDIRECT_Y;
        NCYCLES_Y;
        data = GetByte(addr);
        goto adc;

    OPCODE(73)              /* RRA (ab),y [unofficial - ROR Mem, then ADC to Acc] */
        INDIRECT_Y;
        goto rra;

    OPCODE(75)              /* ADC ab,x */
        ZPAGE_X;
        data = zGetByte(addr);
        goto adc;

    OPCODE(76)              /* ROR ab,x */
        ZPAGE_X;
        data = zGetByte(addr);
        Z = N = (C << 7) + (data >> 1);
        C = data & 1;
        dPutByte(addr, Z);
        DONE

    OPCODE(77)              /* RRA ab,x [unofficial - ROR Mem, then ADC to Acc] */
        ZPAGE_X;
        goto rra_zpage;

    OPCODE(78)              /* SEI */
        SetI;
        DONE

    OPCODE(79)              /* ADC abcd,y */
        ABSOLUTE_Y;
        NCYCLES_Y;
        data = GetByte(addr);
        goto adc;

    OPCODE(7b)              /* RRA abcd,y [unofficial - ROR Mem, then ADC to Acc] */
        ABSOLUTE_Y;
        goto rra;

    OPCODE(7d)              /* ADC abcd,x */
        ABSOLUTE_X;
        NCYCLES_X;
        data = GetByte(addr);
        goto adc;

    OPCODE(7e)              /* ROR abcd,x */
        ABSOLUTE_X;
        RMW_GetByte(data, addr);
        Z = N = (C << 7) + (data >> 1);
        C = data & 1;
        PutByte(addr, Z);
        DONE

    OPCODE(7f)              /* RRA abcd,x [unofficial - ROR Mem, then ADC to Acc] */
        ABSOLUTE_X;
        goto rra;

    OPCODE(81)              /* STA (ab,x) */
        INDIRECT_X;
        PutByte(addr, A);
        DONE

    /* AXS doesn't change flags and SAX is better name for it (Fox) */
    OPCODE(83)              /* SAX (ab,x) [unofficial - Store result A AND X */
        INDIRECT_X;
        data = A & X;
        PutByte(addr, data);
        DONE

    OPCODE(84)              /* STY ab */
        ZPAGE;
        dPutByte(addr, Y);
        DONE

    OPCODE(85)              /* STA ab */
        ZPAGE;
        dPutByte(addr, A);
        DONE_FAST

    OPCODE(86)              /* STX ab */
        ZPAGE;
        dPutByte(addr, X);
        DONE

    OPCODE(87)              /* SAX ab [unofficial - Store result A AND X] */
        ZPAGE;
        data = A & X;
        dPutByte(addr, data);
        DONE

    OPCODE(88)              /* DEY */
        Z = N = --Y;
        DONE

    OPCODE(8a)              /* TXA */
        Z = N = A = X;
        DONE

    OPCODE(8b)              /* ANE #ab [unofficial - A AND X AND (Mem OR $EF) to Acc] (Fox) */
        data = IMMEDIATE;
        N = Z = A & X & data;
        A &= X & (data | 0xef);
        DONE

    OPCODE(8c)              /* STY abcd */
        ABSOLUTE;
        PutByte(addr, Y);
        DONE

    OPCODE(8d)              /* STA abcd */
        ABSOLUTE;
        PutByte(addr, A);
        DONE

    OPCODE(8e)              /* STX abcd */
        ABSOLUTE;
        PutByte(addr, X);
        DONE

    OPCODE(8f)              /* SAX abcd [unofficial - Store result A AND X] */
        ABSOLUTE;
        data = A & X;
        PutByte(addr, data);
        DONE

    OPCODE(90)              /* BCC */
        BRANCH(!C)

    OPCODE(91)              /* STA (ab),y */
        INDIRECT_Y;
        PutByte(addr, A);
        DONE_FAST

    OPCODE(93)              /* SHA (ab),y [unofficial, UNSTABLE - Store A AND X AND (H+1) ?] (Fox) */
        /* It seems previous memory value is important - also in 9f */
        ZPAGE;
        data = zGetByte((UBYTE) (addr + 1));    /* Get high byte from zpage */
        data = A & X & (data + 1);
        addr = dGetWord(addr) + Y;
        PutByte(addr, data);
        DONE

    OPCODE(94)              /* STY ab,x */
        ZPAGE_X;
        dPutByte(addr, Y);
        DONE

    OPCODE(95)              /* STA ab,x */
        ZPAGE_X;
        dPutByte(addr, A);
        DONE

    OPCODE(96)              /* STX ab,y */
        ZPAGE_Y;
        dPutByte(addr, X);
        DONE

    OPCODE(97)              /* SAX ab,y [unofficial - Store result A AND X] */
        ZPAGE_Y;
        data = A & X;
        dPutByte(addr, data);
        DONE

    OPCODE(98)              /* TYA */
        Z = N = A = Y;
        DONE

    OPCODE(99)              /* STA abcd,y */
        ABSOLUTE_Y;
        PutByte(addr, A);
        DONE

    OPCODE(9a)              /* TXS */
        S = X;
        DONE

    OPCODE(9b)              /* SHS abcd,y [unofficial, UNSTABLE] (Fox) */
        /* Transfer A AND X to S, then store S AND (H+1)] */
        /* S seems to be stable, only memory values vary */
        ABSOLUTE;
        S = A & X;
        data = S & ((addr >> 8) + 1);
        addr += Y;
        PutByte(addr, data);
        DONE

    OPCODE(9c)              /* SHY abcd,x [unofficial - Store Y and (H+1)] (Fox) */
        /* Seems to be stable */
        ABSOLUTE;
        /* MPC 05/24/00 */
        data = Y & ((UBYTE) ((addr >> 8) + 1));
        addr += X;
        PutByte(addr, data);
        DONE

    OPCODE(9d)              /* STA abcd,x */
        ABSOLUTE_X;
        PutByte(addr, A);
        DONE

    OPCODE(9e)              /* SHX abcd,y [unofficial - Store X and (H+1)] (Fox) */
        /* Seems to be stable */
        ABSOLUTE;
        /* MPC 05/24/00 */
        data = X & ((UBYTE) ((addr >> 8) + 1));
        addr += Y;
        PutByte(addr, data);
        DONE

    OPCODE(9f)              /* SHA abcd,y [unofficial, UNSTABLE - Store A AND X AND (H+1) ?] (Fox) */
        ABSOLUTE;
        data = A & X & ((addr >> 8) + 1);
        addr += Y;
        PutByte(addr, data);
        DONE

    OPCODE(a0)              /* LDY #ab */
        LDY(IMMEDIATE);
        DONE

    OPCODE(a1)              /* LDA (ab,x) */
        INDIRECT_X;
        LDA(GetByte(addr));
        DONE

    OPCODE(a2)              /* LDX #ab */
        LDX(IMMEDIATE);
        DONE

    OPCODE(a3)              /* LAX (ab,x) [unofficial] */
        INDIRECT_X;
        Z = N = X = A = GetByte(addr);
        DONE

    OPCODE(a4)              /* LDY ab */
        ZPAGE;
        LDY(zGetByte(addr));
        DONE

    OPCODE(a5)              /* LDA ab */
        ZPAGE;
        LDA(zGetByte(addr));
        DONE_FAST

    OPCODE(a6)              /* LDX ab */
        ZPAGE;
        LDX(zGetByte(addr));
        DONE

    OPCODE(a7)              /* LAX ab [unofficial] */
        ZPAGE;
        Z = N = X = A = zGetByte(addr);
        DONE

    OPCODE(a8)              /* TAY */
        Z = N = Y = A;
        DONE

    OPCODE(a9)              /* LDA #ab */
        LDA(IMMEDIATE);
        DONE_FAST

    OPCODE(aa)              /* TAX */
        Z = N = X = A;
        DONE

    OPCODE(ab)              /* ANX #ab [unofficial - AND #ab, then TAX] */
        Z = N = X = A &= IMMEDIATE;
        DONE

    OPCODE(ac)              /* LDY abcd */
        ABSOLUTE;
        LDY(GetByte(addr));
        DONE

    OPCODE(ad)              /* LDA abcd */
        ABSOLUTE;
        LDA(GetByte(addr));
        DONE

    OPCODE(ae)              /* LDX abcd */
        ABSOLUTE;
        LDX(GetByte(addr));
        DONE

    OPCODE(af)              /* LAX abcd [unofficial] */
        ABSOLUTE;
        Z = N = X = A = GetByte(addr);
        DONE

    OPCODE(b0)              /* BCS */
        BRANCH_FAST(C)

    OPCODE(b1)              /* LDA (ab),y */
        INDIRECT_Y;
        NCYCLES_Y;
        LDA(GetByte(addr));
        DONE_FAST

    OPCODE(b3)              /* LAX (ab),y [unofficial] */
        INDIRECT_Y;
        NCYCLES_Y;
        Z = N = X = A = GetByte(addr);
        DONE

    OPCODE(b4)              /* LDY ab,x */
        ZPAGE_X;
        LDY(zGetByte(addr));
        DONE

    OPCODE(b5)              /* LDA ab,x */
        ZPAGE_X;
        LDA(zGetByte(addr));
        DONE

    OPCODE(b6)              /* LDX ab,y */
        ZPAGE_Y;
        LDX(zGetByte(addr));
        DONE

    OPCODE(b7)              /* LAX ab,y [unofficial] */
        ZPAGE_Y;
        Z = N = X = A = zGetByte(addr);
        DONE

    OPCODE(b8)              /* CLV */
#ifndef NO_V_FLAG_VARIABLE
        V = 0;
#else
        ClrV;
#endif
        DONE

    OPCODE(b9)              /* LDA abcd,y */
        ABSOLUTE_Y;
        NCYCLES_Y;
        LDA(GetByte(addr));
        DONE

    OPCODE(ba)              /* TSX */
        Z = N = X = S;
        DONE

/* AXA [unofficial - original decode by R.Sterba and R.Petruzela 15.1.1998 :-)]
   AXA - this is our new imaginative name for instruction with opcode hex BB.
   AXA - Store Mem AND #$FD to Acc and X, then set stackpoint to value (Acc - 4)
   It's cool! :-)
   LAS - this is better name for this :) (Fox)
   It simply ANDs stack pointer with Mem, then transfers result to A and X
 */

    OPCODE(bb)              /* LAS abcd,y [unofficial - AND S with Mem, transfer to A and X (Fox) */
        ABSOLUTE_Y;
        NCYCLES_Y;
        Z = N = A = X = S &= GetByte(addr);
        DONE

    OPCODE(bc)              /* LDY abcd,x */
        ABSOLUTE_X;
        NCYCLES_X;
        LDY(GetByte(addr));
        DONE

    OPCODE(bd)              /* LDA abcd,x */
        ABSOLUTE_X;
        NCYCLES_X;
        LDA(GetByte(addr));
        DONE_FAST

    OPCODE(be)              /* LDX abcd,y */
        ABSOLUTE_Y;
        NCYCLES_Y;
        LDX(GetByte(addr));
        DONE

    OPCODE(bf)              /* LAX abcd,y [unofficial] */
        ABSOLUTE_Y;
        NCYCLES_Y;
        Z = N = X = A = GetByte(addr);
        DONE

    OPCODE(c0)              /* CPY #ab */
        CPY(IMMEDIATE);
        DONE

    OPCODE(c1)              /* CMP (ab,x) */
        INDIRECT_X;
        CMP(GetByte(addr));
        DONE

    OPCODE(c3)              /* DCM (ab,x) [unofficial - DEC Mem then CMP with Acc] */
        INDIRECT_X;

    dcm:
        RMW_GetByte(data, addr);
        data--;
        PutByte(addr, data);
        CMP(data);
        DONE

    OPCODE(c4)              /* CPY ab */
        ZPAGE;
        CPY(zGetByte(addr));
        DONE

    OPCODE(c5)              /* CMP ab */
        ZPAGE;
        CMP(zGetByte(addr));
        DONE

    OPCODE(c6)              /* DEC ab */
        ZPAGE;
        Z = N = zGetByte(addr) - 1;
        dPutByte(addr, Z);
        DONE

    OPCODE(c7)              /* DCM ab [unofficial - DEC Mem then CMP with Acc] */
        ZPAGE;

    dcm_zpage:
        data = zGetByte(addr) - 1;
        dPutByte(addr, data);
        CMP(data);
        DONE

    OPCODE(c8)              /* INY */
        Z = N = ++Y;
        DONE

    OPCODE(c9)              /* CMP #ab */
        CMP(IMMEDIATE);
        DONE

    OPCODE(ca)              /* DEX */
        Z = N = --X;
        DONE_FAST

    OPCODE(cb)              /* SBX #ab [unofficial - store ((A AND X) - Mem) in X] (Fox) */
        X &= A;
        data = IMMEDIATE;
        C = X >= data;
        /* MPC 05/24/00 */
        Z = N = X -= data;
        DONE

    OPCODE(cc)              /* CPY abcd */
        ABSOLUTE;
        CPY(GetByte(addr));
        DONE

    OPCODE(cd)              /* CMP abcd */
        ABSOLUTE;
        CMP(GetByte(addr));
        DONE

    OPCODE(ce)              /* DEC abcd */
        ABSOLUTE;
        RMW_GetByte(Z, addr);
        N = --Z;
        PutByte(addr, Z);
        DONE

    OPCODE(cf)              /* DCM abcd [unofficial - DEC Mem then CMP with Acc] */
        ABSOLUTE;
        goto dcm;

    OPCODE(d0)              /* BNE */
        BRANCH_FAST(Z)

    OPCODE(d1)              /* CMP (ab),y */
        INDIRECT_Y;
        NCYCLES_Y;
        CMP(GetByte(addr));
        DONE

    OPCODE(d3)              /* DCM (ab),y [unofficial - DEC Mem then CMP with Acc] */
        INDIRECT_Y;
        goto dcm;

    OPCODE(d5)              /* CMP ab,x */
        ZPAGE_X;
        CMP(zGetByte(addr));
        Z = N = A - data;
        C = (A >= data);
        DONE

    OPCODE(d6)              /* DEC ab,x */
        ZPAGE_X;
        Z = N = zGetByte(addr) - 1;
        dPutByte(addr, Z);
        DONE

    OPCODE(d7)              /* DCM ab,x [unofficial - DEC Mem then CMP with Acc] */
        ZPAGE_X;
        goto dcm_zpage;

    OPCODE(d8)              /* CLD */
        ClrD;
        DONE

    OPCODE(d9)              /* CMP abcd,y */
        ABSOLUTE_Y;
        NCYCLES_Y;
        CMP(GetByte(addr));
        DONE

    OPCODE(db)              /* DCM abcd,y [unofficial - DEC Mem then CMP with Acc] */
        ABSOLUTE_Y;
        goto dcm;

    OPCODE(dd)              /* CMP abcd,x */
        ABSOLUTE_X;
        NCYCLES_X;
        CMP(GetByte(addr));
        DONE

    OPCODE(de)              /* DEC abcd,x */
        ABSOLUTE_X;
        RMW_GetByte(Z, addr);
        N = --Z;
        PutByte(addr, Z);
        DONE

    OPCODE(df)              /* DCM abcd,x [unofficial - DEC Mem then CMP with Acc] */
        ABSOLUTE_X;
        goto dcm;

    OPCODE(e0)              /* CPX #ab */
        CPX(IMMEDIATE);
        DONE

    OPCODE(e1)              /* SBC (ab,x) */
        INDIRECT_X;
        data = GetByte(addr);
        goto sbc;

    OPCODE(e3)              /* INS (ab,x) [unofficial - INC Mem then SBC with Acc] */
        INDIRECT_X;

    ins:
        RMW_GetByte(data, addr);
        ++data;
        PutByte(addr, data);
        goto sbc;

    OPCODE(e4)              /* CPX ab */
        ZPAGE;
        CPX(zGetByte(addr));
        DONE

    OPCODE(e5)              /* SBC ab */
        ZPAGE;
        data = zGetByte(addr);
        goto sbc;

    OPCODE(e6)              /* INC ab */
        ZPAGE;
        Z = N = zGetByte(addr) + 1;
        dPutByte(addr, Z);
        DONE

    OPCODE(e7)              /* INS ab [unofficial - INC Mem then SBC with Acc] */
        ZPAGE;

    ins_zpage:
        data = zGetByte(addr) + 1;
        dPutByte(addr, data);
        goto sbc;

    OPCODE(e8)              /* INX */
        Z = N = ++X;
        DONE

    OPCODE_ALIAS(e9)        /* SBC #ab */
    OPCODE(eb)              /* SBC #ab [unofficial] */
        data = IMMEDIATE;
        goto sbc;

    OPCODE_ALIAS(ea)        /* NOP */
    OPCODE_ALIAS(1a)        /* NOP [unofficial] */
    OPCODE_ALIAS(3a)
    OPCODE_ALIAS(5a)
    OPCODE_ALIAS(7a)
    OPCODE_ALIAS(da)
    OPCODE(fa)
        DONE

    OPCODE(ec)              /* CPX abcd */
        ABSOLUTE;
        CPX(GetByte(addr));
        DONE

    OPCODE(ed)              /* SBC abcd */
        ABSOLUTE;
        data = GetByte(addr);
        goto sbc;

    OPCODE(ee)              /* INC abcd */
        ABSOLUTE;
        RMW_GetByte(Z, addr);
        N = ++Z;
        PutByte(addr, Z);
        DONE

    OPCODE(ef)              /* INS abcd [unofficial - INC Mem then SBC with Acc] */
        ABSOLUTE;
        goto ins;

    OPCODE(f0)              /* BEQ */
        BRANCH(!Z)

    OPCODE(f1)              /* SBC (ab),y */
        INDIRECT_Y;
        NCYCLES_Y;
        data = GetByte(addr);
        goto sbc;

    OPCODE(f3)              /* INS (ab),y [unofficial - INC Mem then SBC with Acc] */
        INDIRECT_Y;
        goto ins;

    OPCODE(f5)              /* SBC ab,x */
        ZPAGE_X;
        data = zGetByte(addr);
        goto sbc;

    OPCODE(f6)              /* INC ab,x */
        ZPAGE_X;
        Z = N = zGetByte(addr) + 1;
        dPutByte(addr, Z);
        DONE

    OPCODE(f7)              /* INS ab,x [unofficial - INC Mem then SBC with Acc] */
        ZPAGE_X;
        goto ins_zpage;

    OPCODE(f8)              /* SED */
        SetD;
        DONE

    OPCODE(f9)              /* SBC abcd,y */
        ABSOLUTE_Y;
        NCYCLES_Y;
        data = GetByte(addr);
        goto sbc;

    OPCODE(fb)              /* INS abcd,y [unofficial - INC Mem then SBC with Acc] */
        ABSOLUTE_Y;
        goto ins;

    OPCODE(fd)              /* SBC abcd,x */
        ABSOLUTE_X;
        NCYCLES_X;
        data = GetByte(addr);
        goto sbc;

    OPCODE(fe)              /* INC abcd,x */
        ABSOLUTE_X;
        RMW_GetByte(Z, addr);
        N = ++Z;
        PutByte(addr, Z);
        DONE

    OPCODE(ff)              /* INS abcd,x [unofficial - INC Mem then SBC with Acc] */
        ABSOLUTE_X;
        goto ins;

    OPCODE(d2)              /* ESCRTS #ab (CIM) - on Atari is here instruction CIM [unofficial] !RS! */
        data = IMMEDIATE;
        UPDATE_GLOBAL_REGS;
        CPU_GetStatus();
        Atari800_RunEsc(data);
        CPU_PutStatus();
        UPDATE_LOCAL_REGS;
        data = PL;
        SET_PC((PL << 8) + data + 1);
        DONE

    OPCODE(f2)              /* ESC #ab (CIM) - on Atari is here instruction CIM [unofficial] !RS! */
        /* OPCODE(ff: ESC #ab - opcode FF is now used for INS [unofficial] instruction !RS! */
        data = IMMEDIATE;
        UPDATE_GLOBAL_REGS;
        CPU_GetStatus();
        Atari800_RunEsc(data);
        CPU_PutStatus();
        UPDATE_LOCAL_REGS;
        DONE

    OPCODE_ALIAS(02)        /* CIM [unofficial - crash intermediate] */
    OPCODE_ALIAS(12)
    OPCODE_ALIAS(22)
    OPCODE_ALIAS(32)
    OPCODE_ALIAS(42)
    OPCODE_ALIAS(52)
    OPCODE_ALIAS(62)
    OPCODE_ALIAS(72)
    OPCODE_ALIAS(92)
    OPCODE(b2)

    /* OPCODE(d2) Used for ESCRTS #ab (CIM) */
    /* OPCODE(f2) Used for ESC #ab (CIM) */
        PC--;
        UPDATE_GLOBAL_REGS;
        CPU_GetStatus();
        // Normally we enter monitor here... but not for this emulation.
        CPU_PutStatus();
        UPDATE_LOCAL_REGS;
        DONE

/* ---------------------------------------------- */
/* ADC and SBC routines */

    adc:
        if (!(regP & D_FLAG)) {
            /* Binary mode */
            unsigned int tmp;
            tmp = A + data + C;
            C = tmp > 0xff;
            /* C = tmp >> 8; */
#ifndef NO_V_FLAG_VARIABLE
            V = !((A ^ data) & 0x80) && ((data ^ tmp) & 0x80);
#else
            ClrV;
            if (!((A ^ data) & 0x80) && ((data ^ tmp) & 0x80))
                SetV;
#endif
            Z = N = A = (UBYTE) tmp;
        }
        else {
            /* Decimal mode */
            unsigned int tmp;
            tmp = (A & 0x0f) + (data & 0x0f) + C;
            if (tmp >= 10)
                tmp = (tmp - 10) | 0x10;
            tmp += (A & 0xf0) + (data & 0xf0);

            Z = A + data + C;
            N = (UBYTE) tmp;
#ifndef NO_V_FLAG_VARIABLE
            V = !((A ^ data) & 0x80) && ((data ^ tmp) & 0x80);
#else
            ClrV;
            if (!((A ^ data) & 0x80) && ((data ^ tmp) & 0x80))
                SetV;
#endif

            if (tmp > 0x9f)
                tmp += 0x60;
            C = tmp > 0xff;
            A = (UBYTE) tmp;
        }
        DONE

    sbc:
        if (!(regP & D_FLAG)) {
            /* Binary mode */
            unsigned int tmp;
            /* tmp = A - data - !C; */
            tmp = A - data - 1 + C;
            C = tmp < 0x100;
#ifndef NO_V_FLAG_VARIABLE
            V = ((A ^ tmp) & 0x80) && ((A ^ data) & 0x80);
#else
            ClrV;
            if (((A ^ tmp) & 0x80) && ((A ^ data) & 0x80))
                SetV;
#endif
            Z = N = A = (UBYTE) tmp;
        }
        else {
            /* Decimal mode */
            unsigned int al, ah, tmp;
            /* tmp = A - data - !C; */
            tmp = A - data - 1 + C;
            /* al = (A & 0x0f) - (data & 0x0f) - !C; */
            al = (A & 0x0f) - (data & 0x0f) - 1 + C;    /* Calculate lower nybble */
            ah = (A >> 4) - (data >> 4);        /* Calculate upper nybble */
            if (al & 0x10) {
                al -= 6;    /* BCD fixup for lower nybble */
                ah--;
            }
            if (ah & 0x10)
                ah -= 6;    /* BCD fixup for upper nybble */

            C = tmp < 0x100;            /* Set flags */
#ifndef NO_V_FLAG_VARIABLE
            V = ((A ^ tmp) & 0x80) && ((A ^ data) & 0x80);
#else
            ClrV;
            if (((A ^ tmp) & 0x80) && ((A ^ data) & 0x80))
                SetV;
#endif
            Z = N = (UBYTE) tmp;

            A = (ah << 4) + (al & 0x0f);    /* Compose result */
        }
        DONE
    }
finish:    
    UPDATE_GLOBAL_REGS;
    
