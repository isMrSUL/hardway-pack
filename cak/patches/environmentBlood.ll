; The mod's own code in environmentBlood.ysh, as DXIL text. See docs/03-game-shaders.md for what it does.
; <1> <2> ... = values of the game's shader (listed per shader in environmentBlood.json), %$1 = our own.

;;; block 0
  %$1 = fmul fast float <1>, 1.000000e+00

;;; block 1
  <1> = fsub fast float %$1, <2>

;;; block 2
  <1> = fdiv fast float <2>, %$1

;;; block 3
  %$2 = fmul fast float <1>, 1.000000e+00

;;; block 4
  <1> = fsub fast float %$2, <2>

;;; block 5
  <1> = fdiv fast float <2>, %$2

;;; block 6
  %$3 = fmul fast float <1>, 0x3FDCCCCCC0000000

;;; block 7
  <1> = fmul fast float %$3, <2>

;;; block 8
  <1> = fmul fast float <2>, %$3

;;; block 9
!dx.valver = !{!$4}

;;; block 10
!$4 = !{i32 1, i32 8}

;;; block 11
%dx.types.Dimensions = type { i32, i32, i32, i32 }

;;; block 12
  %$1 = call %dx.types.Dimensions @dx.op.getDimensions(i32 72, %dx.types.Handle <1>, i32 0)
  %$2 = extractvalue %dx.types.Dimensions %$1, 0
  %$3 = extractvalue %dx.types.Dimensions %$1, 1
  %$4 = uitofp i32 %$2 to float
  %$5 = uitofp i32 %$3 to float
  %$6 = fdiv fast float 1.000000e+00, %$4
  %$7 = fdiv fast float 1.000000e+00, %$5

;;; block 13
  %$8 = fmul fast float <1>, 0x3F799999A0000000
  %$9 = fmul fast float <2>, %$4
  %$10 = fmul fast float <3>, %$5
  %$11 = fadd fast float %$9, -5.000000e-01
  %$12 = fadd fast float %$10, -5.000000e-01
  %$13 = call float @dx.op.unary.f32(i32 22, float %$11)
  %$14 = call float @dx.op.unary.f32(i32 22, float %$12)
  %$15 = fsub fast float %$11, %$13
  %$16 = fsub fast float %$12, %$14
  %$17 = fadd fast float %$15, 5.000000e-01
  %$18 = fadd fast float %$16, 5.000000e-01
  %$19 = fmul fast float %$17, %$6
  %$20 = fmul fast float %$18, %$7

;;; block 14
  <1> = call %dx.types.ResRet.f32 @dx.op.sample.f32(i32 60, %dx.types.Handle <2>, %dx.types.Handle <3>, float %$19, float %$20, float undef, float undef, i32 0, i32 0, i32 undef, float undef)

;;; block 15
  %$21 = call %dx.types.ResRet.f32 @dx.op.sample.f32(i32 60, %dx.types.Handle <1>, %dx.types.Handle <2>, float %$19, float %$20, float undef, float undef, i32 1, i32 0, i32 undef, float undef)
  %$22 = call %dx.types.ResRet.f32 @dx.op.sample.f32(i32 60, %dx.types.Handle <1>, %dx.types.Handle <2>, float %$19, float %$20, float undef, float undef, i32 0, i32 1, i32 undef, float undef)
  %$23 = call %dx.types.ResRet.f32 @dx.op.sample.f32(i32 60, %dx.types.Handle <1>, %dx.types.Handle <2>, float %$19, float %$20, float undef, float undef, i32 1, i32 1, i32 undef, float undef)

;;; block 16
  %$24 = extractvalue %dx.types.ResRet.f32 %$21, 0
  %$25 = extractvalue %dx.types.ResRet.f32 %$22, 0
  %$26 = extractvalue %dx.types.ResRet.f32 %$23, 0
  %$27 = fsub fast float %$24, <1>
  %$28 = fmul fast float %$27, %$13
  %$29 = fadd fast float <1>, %$28
  %$30 = fsub fast float %$26, %$25
  %$31 = fmul fast float %$30, %$13
  %$32 = fadd fast float %$25, %$31
  %$33 = fsub fast float %$32, %$29
  %$34 = fmul fast float %$33, %$14
  %$35 = fadd fast float %$29, %$34

;;; block 17
  %$36 = extractvalue %dx.types.ResRet.f32 %$21, 1
  %$37 = extractvalue %dx.types.ResRet.f32 %$22, 1
  %$38 = extractvalue %dx.types.ResRet.f32 %$23, 1
  %$39 = fsub fast float %$36, <1>
  %$40 = fmul fast float %$39, %$13
  %$41 = fadd fast float <1>, %$40
  %$42 = fsub fast float %$38, %$37
  %$43 = fmul fast float %$42, %$13
  %$44 = fadd fast float %$37, %$43
  %$45 = fsub fast float %$44, %$41
  %$46 = fmul fast float %$45, %$14
  %$47 = fadd fast float %$41, %$46

;;; block 18
  %$48 = extractvalue %dx.types.ResRet.f32 %$21, 2
  %$49 = extractvalue %dx.types.ResRet.f32 %$22, 2
  %$50 = extractvalue %dx.types.ResRet.f32 %$23, 2
  %$51 = fsub fast float %$48, <1>
  %$52 = fmul fast float %$51, %$13
  %$53 = fadd fast float <1>, %$52
  %$54 = fsub fast float %$50, %$49
  %$55 = fmul fast float %$54, %$13
  %$56 = fadd fast float %$49, %$55
  %$57 = fsub fast float %$56, %$53
  %$58 = fmul fast float %$57, %$14
  %$59 = fadd fast float %$53, %$58

;;; block 19
  %$60 = extractvalue %dx.types.ResRet.f32 %$21, 3
  %$61 = extractvalue %dx.types.ResRet.f32 %$22, 3
  %$62 = extractvalue %dx.types.ResRet.f32 %$23, 3
  %$63 = fsub fast float %$60, <1>
  %$64 = fmul fast float %$63, %$13
  %$65 = fadd fast float <1>, %$64
  %$66 = fsub fast float %$62, %$61
  %$67 = fmul fast float %$66, %$13
  %$68 = fadd fast float %$61, %$67
  %$69 = fsub fast float %$68, %$65
  %$70 = fmul fast float %$69, %$14
  %$71 = fadd fast float %$65, %$70
  %$72 = fadd fast float %$35, 0.000000e+00
  %$73 = fadd fast float %$47, 0.000000e+00
  %$74 = fadd fast float %$59, 0.000000e+00
  %$75 = fadd fast float %$71, 0.000000e+00

;;; block 20
  <1> = phi float [ %$72, <2> ], [ <3>, <4> ]

;;; block 21
  <1> = phi float [ %$73, <2> ], [ <3>, <4> ]

;;; block 22
  <1> = phi float [ %$74, <2> ], [ <3>, <4> ]

;;; block 23
  <1> = phi float [ %$75, <2> ], [ <3>, <4> ]

;;; block 24
  <1> = fmul fast float <2>, %$8

;;; block 25
  %$76 = fmul fast float <1>, %$4
  %$77 = fmul fast float <2>, %$5
  %$78 = fadd fast float %$76, -5.000000e-01
  %$79 = fadd fast float %$77, -5.000000e-01
  %$80 = call float @dx.op.unary.f32(i32 22, float %$78)
  %$81 = call float @dx.op.unary.f32(i32 22, float %$79)
  %$82 = fsub fast float %$78, %$80
  %$83 = fsub fast float %$79, %$81
  %$84 = fadd fast float %$82, 5.000000e-01
  %$85 = fadd fast float %$83, 5.000000e-01
  %$86 = fmul fast float %$84, %$6
  %$87 = fmul fast float %$85, %$7

;;; block 26
  <1> = call %dx.types.ResRet.f32 @dx.op.sample.f32(i32 60, %dx.types.Handle <2>, %dx.types.Handle <3>, float %$86, float %$87, float undef, float undef, i32 0, i32 0, i32 undef, float undef)

;;; block 27
  %$88 = call %dx.types.ResRet.f32 @dx.op.sample.f32(i32 60, %dx.types.Handle <1>, %dx.types.Handle <2>, float %$86, float %$87, float undef, float undef, i32 1, i32 0, i32 undef, float undef)
  %$89 = call %dx.types.ResRet.f32 @dx.op.sample.f32(i32 60, %dx.types.Handle <1>, %dx.types.Handle <2>, float %$86, float %$87, float undef, float undef, i32 0, i32 1, i32 undef, float undef)
  %$90 = call %dx.types.ResRet.f32 @dx.op.sample.f32(i32 60, %dx.types.Handle <1>, %dx.types.Handle <2>, float %$86, float %$87, float undef, float undef, i32 1, i32 1, i32 undef, float undef)

;;; block 28
  %$91 = extractvalue %dx.types.ResRet.f32 %$88, 0
  %$92 = extractvalue %dx.types.ResRet.f32 %$89, 0
  %$93 = extractvalue %dx.types.ResRet.f32 %$90, 0
  %$94 = fsub fast float %$91, <1>
  %$95 = fmul fast float %$94, %$80
  %$96 = fadd fast float <1>, %$95
  %$97 = fsub fast float %$93, %$92
  %$98 = fmul fast float %$97, %$80
  %$99 = fadd fast float %$92, %$98
  %$100 = fsub fast float %$99, %$96
  %$101 = fmul fast float %$100, %$81
  %$102 = fadd fast float %$96, %$101

;;; block 29
  %$103 = extractvalue %dx.types.ResRet.f32 %$88, 1
  %$104 = extractvalue %dx.types.ResRet.f32 %$89, 1
  %$105 = extractvalue %dx.types.ResRet.f32 %$90, 1
  %$106 = fsub fast float %$103, <1>
  %$107 = fmul fast float %$106, %$80
  %$108 = fadd fast float <1>, %$107
  %$109 = fsub fast float %$105, %$104
  %$110 = fmul fast float %$109, %$80
  %$111 = fadd fast float %$104, %$110
  %$112 = fsub fast float %$111, %$108
  %$113 = fmul fast float %$112, %$81
  %$114 = fadd fast float %$108, %$113

;;; block 30
  %$115 = extractvalue %dx.types.ResRet.f32 %$88, 2
  %$116 = extractvalue %dx.types.ResRet.f32 %$89, 2
  %$117 = extractvalue %dx.types.ResRet.f32 %$90, 2
  %$118 = fsub fast float %$115, <1>
  %$119 = fmul fast float %$118, %$80
  %$120 = fadd fast float <1>, %$119
  %$121 = fsub fast float %$117, %$116
  %$122 = fmul fast float %$121, %$80
  %$123 = fadd fast float %$116, %$122
  %$124 = fsub fast float %$123, %$120
  %$125 = fmul fast float %$124, %$81
  %$126 = fadd fast float %$120, %$125

;;; block 31
  %$127 = extractvalue %dx.types.ResRet.f32 %$88, 3
  %$128 = extractvalue %dx.types.ResRet.f32 %$89, 3
  %$129 = extractvalue %dx.types.ResRet.f32 %$90, 3
  %$130 = fsub fast float %$127, <1>
  %$131 = fmul fast float %$130, %$80
  %$132 = fadd fast float <1>, %$131
  %$133 = fsub fast float %$129, %$128
  %$134 = fmul fast float %$133, %$80
  %$135 = fadd fast float %$128, %$134
  %$136 = fsub fast float %$135, %$132
  %$137 = fmul fast float %$136, %$81
  %$138 = fadd fast float %$132, %$137
  %$139 = fadd fast float %$102, 0.000000e+00
  %$140 = fadd fast float %$114, 0.000000e+00
  %$141 = fadd fast float %$126, 0.000000e+00
  %$142 = fadd fast float %$138, 0.000000e+00

;;; block 32
  <1> = fcmp fast ogt float %$142, 0x3FA99999A0000000

;;; block 33
  <1> = fadd fast float %$139, <2>

;;; block 34
  <1> = fadd fast float %$140, <2>

;;; block 35
  <1> = fadd fast float %$141, <2>

;;; block 36
  <1> = fadd fast float %$142, <2>

;;; block 37
  %$143 = fadd fast float <1>, 0xBFC47AE140000000
  %$144 = fmul fast float %$143, 1.000000e+01
  %$145 = call float @dx.op.unary.f32(i32 7, float %$144)
  %$146 = fmul fast float %$145, -2.000000e+00
  %$147 = fadd fast float %$146, 3.000000e+00
  %$148 = fmul fast float %$145, %$145
  %$149 = fmul fast float %$148, %$147
  %$150 = fadd fast float <1>, 0xBFD0A3D700000000
  %$151 = fmul fast float %$150, 2.500000e+00
  %$152 = call float @dx.op.unary.f32(i32 7, float %$151)
  %$153 = fmul fast float %$152, 0xBFCAE147A0000000
  %$154 = fadd fast float %$153, 0x3FD3333340000000
  %$155 = fmul fast float %$152, 0xBF70624DE0000000
  %$156 = fadd fast float %$155, 0x3F789374C0000000
  %$157 = fmul fast float %$152, 0xBF747AE140000000
  %$158 = fadd fast float %$157, 0x3F80624DE0000000

;;; block 38
  call void @dx.op.storeOutput.f32(i32 5, i32 0, i32 0, i8 0, float %$154)

;;; block 39
  call void @dx.op.storeOutput.f32(i32 5, i32 0, i32 0, i8 1, float %$156)

;;; block 40
  call void @dx.op.storeOutput.f32(i32 5, i32 0, i32 0, i8 2, float %$158)

;;; block 41
  call void @dx.op.storeOutput.f32(i32 5, i32 0, i32 0, i8 3, float %$149)

;;; block 42
declare %dx.types.Dimensions @dx.op.getDimensions(i32, %dx.types.Handle, i32) #2

;;; block 43
!dx.valver = !{!$159}

;;; block 44
!$159 = !{i32 1, i32 8}
