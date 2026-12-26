; The mod's own code in yCh_head.ysh, as DXIL text. See docs/03-game-shaders.md for what it does.
; <1> <2> ... = values of the game's shader (listed per shader in yCh_head.json), %$1 = our own.

;;; block 0
%"class.RWTexture2D<vector<float, 4> >" = type { <4 x float> }
%struct.RWByteAddressBuffer = type { i32 }

;;; block 1
  %$1 = fmul fast float <1>, 1.024000e+03
  %$2 = fsub fast float %$1, 5.000000e-01
  %$3 = call float @dx.op.unary.f32(i32 22, float %$2)
  %$4 = fsub fast float %$2, %$3
  %$5 = fmul fast float %$3, %$3
  %$6 = fmul fast float %$5, %$3
  %$7 = fsub fast float 1.000000e+00, %$3
  %$8 = fmul fast float %$7, %$7
  %$9 = fmul fast float %$8, %$7
  %$10 = fmul fast float %$9, 0x3FC5555560000000
  %$11 = fmul fast float %$6, 0x3FC5555560000000
  %$12 = fmul fast float %$6, 5.000000e-01
  %$13 = fsub fast float %$12, %$5
  %$14 = fadd fast float %$13, 0x3FE5555560000000
  %$15 = fadd fast float %$10, %$14
  %$16 = fadd fast float %$15, %$11
  %$17 = fsub fast float 1.000000e+00, %$16
  %$18 = fadd fast float %$17, %$11
  %$19 = fdiv fast float %$14, %$15
  %$20 = fdiv fast float %$11, %$18
  %$21 = fadd fast float %$4, %$19
  %$22 = fadd fast float %$4, %$20
  %$23 = fadd fast float %$21, -5.000000e-01
  %$24 = fadd fast float %$22, 1.500000e+00
  %$25 = fmul fast float %$23, 9.765625e-04
  %$26 = fmul fast float %$24, 9.765625e-04
  %$27 = fmul fast float <2>, 1.024000e+03
  %$28 = fsub fast float %$27, 5.000000e-01
  %$29 = call float @dx.op.unary.f32(i32 22, float %$28)
  %$30 = fsub fast float %$28, %$29
  %$31 = fmul fast float %$29, %$29
  %$32 = fmul fast float %$31, %$29
  %$33 = fsub fast float 1.000000e+00, %$29
  %$34 = fmul fast float %$33, %$33
  %$35 = fmul fast float %$34, %$33
  %$36 = fmul fast float %$35, 0x3FC5555560000000
  %$37 = fmul fast float %$32, 0x3FC5555560000000
  %$38 = fmul fast float %$32, 5.000000e-01
  %$39 = fsub fast float %$38, %$31
  %$40 = fadd fast float %$39, 0x3FE5555560000000
  %$41 = fadd fast float %$36, %$40
  %$42 = fadd fast float %$41, %$37
  %$43 = fsub fast float 1.000000e+00, %$42
  %$44 = fadd fast float %$43, %$37
  %$45 = fdiv fast float %$40, %$41
  %$46 = fdiv fast float %$37, %$44
  %$47 = fadd fast float %$30, %$45
  %$48 = fadd fast float %$30, %$46
  %$49 = fadd fast float %$47, -5.000000e-01
  %$50 = fadd fast float %$48, 1.500000e+00
  %$51 = fmul fast float %$49, 9.765625e-04
  %$52 = fmul fast float %$50, 9.765625e-04
  %$53 = call %dx.types.ResRet.f32 @dx.op.sampleLevel.f32(i32 62, %dx.types.Handle <3>, %dx.types.Handle <4>, float %$25, float %$51, float undef, float undef, i32 0, i32 0, i32 undef, float 0.000000e+00)
  %$54 = call %dx.types.ResRet.f32 @dx.op.sampleLevel.f32(i32 62, %dx.types.Handle <3>, %dx.types.Handle <4>, float %$26, float %$51, float undef, float undef, i32 0, i32 0, i32 undef, float 0.000000e+00)
  %$55 = call %dx.types.ResRet.f32 @dx.op.sampleLevel.f32(i32 62, %dx.types.Handle <3>, %dx.types.Handle <4>, float %$25, float %$52, float undef, float undef, i32 0, i32 0, i32 undef, float 0.000000e+00)
  %$56 = call %dx.types.ResRet.f32 @dx.op.sampleLevel.f32(i32 62, %dx.types.Handle <3>, %dx.types.Handle <4>, float %$26, float %$52, float undef, float undef, i32 0, i32 0, i32 undef, float 0.000000e+00)

;;; block 2
  <1> = extractvalue %dx.types.ResRet.f32 %$53, 0

;;; block 3
  %$57 = extractvalue %dx.types.ResRet.f32 %$54, 0
  %$58 = extractvalue %dx.types.ResRet.f32 %$55, 0
  %$59 = extractvalue %dx.types.ResRet.f32 %$56, 0
  %$60 = fmul fast float <1>, %$15
  %$61 = fmul fast float %$57, %$18
  %$62 = fadd fast float %$60, %$61
  %$63 = fmul fast float %$58, %$15
  %$64 = fmul fast float %$59, %$18
  %$65 = fadd fast float %$63, %$64
  %$66 = fmul fast float %$62, %$41
  %$67 = fmul fast float %$65, %$44
  %$68 = fadd fast float %$66, %$67

;;; block 4
  <1> = extractvalue %dx.types.ResRet.f32 %$53, 1

;;; block 5
  %$69 = extractvalue %dx.types.ResRet.f32 %$54, 1
  %$70 = extractvalue %dx.types.ResRet.f32 %$55, 1
  %$71 = extractvalue %dx.types.ResRet.f32 %$56, 1
  %$72 = fmul fast float <1>, %$15
  %$73 = fmul fast float %$69, %$18
  %$74 = fadd fast float %$72, %$73
  %$75 = fmul fast float %$70, %$15
  %$76 = fmul fast float %$71, %$18
  %$77 = fadd fast float %$75, %$76
  %$78 = fmul fast float %$74, %$41
  %$79 = fmul fast float %$77, %$44
  %$80 = fadd fast float %$78, %$79

;;; block 6
  <1> = extractvalue %dx.types.ResRet.f32 %$53, 2

;;; block 7
  %$81 = extractvalue %dx.types.ResRet.f32 %$54, 2
  %$82 = extractvalue %dx.types.ResRet.f32 %$55, 2
  %$83 = extractvalue %dx.types.ResRet.f32 %$56, 2
  %$84 = fmul fast float <1>, %$15
  %$85 = fmul fast float %$81, %$18
  %$86 = fadd fast float %$84, %$85
  %$87 = fmul fast float %$82, %$15
  %$88 = fmul fast float %$83, %$18
  %$89 = fadd fast float %$87, %$88
  %$90 = fmul fast float %$86, %$41
  %$91 = fmul fast float %$89, %$44
  %$92 = fadd fast float %$90, %$91

;;; block 8
  <1> = extractvalue %dx.types.ResRet.f32 %$53, 3

;;; block 9
  %$93 = extractvalue %dx.types.ResRet.f32 %$54, 3
  %$94 = extractvalue %dx.types.ResRet.f32 %$55, 3
  %$95 = extractvalue %dx.types.ResRet.f32 %$56, 3
  %$96 = fmul fast float <1>, %$15
  %$97 = fmul fast float %$93, %$18
  %$98 = fadd fast float %$96, %$97
  %$99 = fmul fast float %$94, %$15
  %$100 = fmul fast float %$95, %$18
  %$101 = fadd fast float %$99, %$100
  %$102 = fmul fast float %$98, %$41
  %$103 = fmul fast float %$101, %$44
  %$104 = fadd fast float %$102, %$103
  %$105 = fcmp fast oge float %$92, 0x3FDCCCCCC0000000
  %$106 = fmul fast float %$68, 2.000000e+00
  %$107 = call float @dx.op.unary.f32(i32 7, float %$106)
  %$108 = fcmp fast ogt float %$68, 0x3FE19999A0000000
  %$109 = select i1 %$108, float 1.000000e+00, float %$107
  %$110 = select i1 %$105, float %$109, float 1.000000e+00
  %$111 = fmul fast float %$104, %$110
  %$112 = call float @dx.op.binary.f32(i32 35, float %$111, float %$80)
  %$113 = select i1 %$105, float %$112, float %$111
  %$114 = fsub fast float %$113, 0x3FA99999A0000000
  %$115 = fmul fast float %$114, 0x400AAAAAA0000000
  %$116 = call float @dx.op.unary.f32(i32 7, float %$115)
  %$117 = fmul fast float %$116, %$116
  %$118 = fmul fast float %$116, -2.000000e+00
  %$119 = fadd fast float %$118, 3.000000e+00
  %$120 = fmul fast float %$117, %$119
  %$121 = fmul fast float %$113, %$120
  %$122 = fadd fast float %$68, 0.000000e+00
  %$123 = fadd fast float %$80, 0.000000e+00
  %$124 = fadd fast float %$92, 0.000000e+00
  %$125 = fadd fast float %$121, 0.000000e+00

;;; block 10
  %$126 = call %dx.types.CBufRet.i32 @dx.op.cbufferLoadLegacy.i32(i32 59, %dx.types.Handle <1>, i32 0)
  %$127 = extractvalue %dx.types.CBufRet.i32 %$126, 3
  %$128 = uitofp i32 %$127 to float
  %$129 = call %dx.types.Handle @dx.op.createHandle(i32 57, i8 1, i32 1, i32 128, i1 false)
  %$130 = call %dx.types.ResRet.i32 @dx.op.bufferLoad.i32(i32 68, %dx.types.Handle %$129, i32 0, i32 undef)
  %$131 = extractvalue %dx.types.ResRet.i32 %$130, 0
  %$132 = uitofp i32 %$131 to float
  %$133 = fmul fast float %$132, 6.000000e+00
  %$134 = call float @dx.op.loadInput.f32(i32 4, i32 2, i32 0, i8 0, i32 undef)
  %$135 = call float @dx.op.loadInput.f32(i32 4, i32 2, i32 0, i8 1, i32 undef)
  %$136 = call float @dx.op.loadInput.f32(i32 4, i32 2, i32 0, i8 2, i32 undef)
  %$137 = call float @dx.op.loadInput.f32(i32 4, i32 3, i32 0, i8 0, i32 undef)
  %$138 = call float @dx.op.loadInput.f32(i32 4, i32 3, i32 0, i8 1, i32 undef)
  %$139 = call float @dx.op.loadInput.f32(i32 4, i32 3, i32 0, i8 2, i32 undef)
  %$140 = call float @dx.op.loadInput.f32(i32 4, i32 3, i32 0, i8 3, i32 undef)
  %$141 = fmul fast float %$136, %$137
  %$142 = fmul fast float %$134, %$139
  %$143 = fsub fast float %$141, %$142
  %$144 = fcmp fast olt float %$140, 0.000000e+00
  %$145 = fsub fast float 0.000000e+00, %$143
  %$146 = select i1 %$144, float %$143, float %$145
  %$147 = fsub fast float 0.000000e+00, %$138
  %$148 = call float @dx.op.unary.f32(i32 22, float <2>)
  %$149 = fmul fast float %$148, 2.400000e+01
  %$150 = call float @dx.op.unary.f32(i32 27, float %$149)
  %$151 = fsub fast float %$149, %$150
  %$152 = fmul fast float %$151, %$151
  %$153 = fmul fast float %$151, 2.000000e+00
  %$154 = fsub fast float 3.000000e+00, %$153
  %$155 = fmul fast float %$152, %$154
  %$156 = fadd fast float %$150, 1.000000e+00
  %$157 = fcmp fast oge float %$156, 2.400000e+01
  %$158 = select i1 %$157, float 0.000000e+00, float %$156
  %$159 = call float @dx.op.unary.f32(i32 22, float <3>)
  %$160 = bitcast float %$158 to i32
  %$161 = mul i32 %$160, 1973
  %$162 = xor i32 %$161, 71
  %$163 = lshr i32 %$161, 16
  %$164 = xor i32 %$162, %$163
  %$165 = mul i32 %$164, 2146121005
  %$166 = lshr i32 %$165, 15
  %$167 = xor i32 %$166, %$165
  %$168 = mul i32 %$167, -2073254261
  %$169 = lshr i32 %$168, 16
  %$170 = and i32 %$168, 65535
  %$171 = xor i32 %$170, %$169
  %$172 = uitofp i32 %$171 to float
  %$173 = bitcast float %$150 to i32
  %$174 = mul i32 %$173, 1973
  %$175 = xor i32 %$174, 71
  %$176 = lshr i32 %$174, 16
  %$177 = xor i32 %$175, %$176
  %$178 = mul i32 %$177, 2146121005
  %$179 = lshr i32 %$178, 15
  %$180 = xor i32 %$179, %$178
  %$181 = mul i32 %$180, -2073254261
  %$182 = lshr i32 %$181, 16
  %$183 = and i32 %$181, 65535
  %$184 = xor i32 %$183, %$182
  %$185 = uitofp i32 %$184 to float
  %$186 = fsub fast float %$172, %$185
  %$187 = fmul fast float %$186, %$155
  %$188 = fadd fast float %$158, 7.000000e+00
  %$189 = bitcast float %$188 to i32
  %$190 = mul i32 %$189, 1973
  %$191 = xor i32 %$190, 71
  %$192 = lshr i32 %$190, 16
  %$193 = xor i32 %$191, %$192
  %$194 = mul i32 %$193, 2146121005
  %$195 = lshr i32 %$194, 15
  %$196 = xor i32 %$195, %$194
  %$197 = mul i32 %$196, -2073254261
  %$198 = lshr i32 %$197, 16
  %$199 = and i32 %$197, 65535
  %$200 = xor i32 %$199, %$198
  %$201 = uitofp i32 %$200 to float
  %$202 = fadd fast float %$150, 7.000000e+00
  %$203 = bitcast float %$202 to i32
  %$204 = mul i32 %$203, 1973
  %$205 = xor i32 %$204, 71
  %$206 = lshr i32 %$204, 16
  %$207 = xor i32 %$205, %$206
  %$208 = mul i32 %$207, 2146121005
  %$209 = lshr i32 %$208, 15
  %$210 = xor i32 %$209, %$208
  %$211 = mul i32 %$210, -2073254261
  %$212 = lshr i32 %$211, 16
  %$213 = and i32 %$211, 65535
  %$214 = xor i32 %$213, %$212
  %$215 = uitofp i32 %$214 to float
  %$216 = fsub fast float %$201, %$215
  %$217 = fmul fast float %$216, %$155
  %$218 = fadd fast float %$217, %$215
  %$219 = fmul fast float %$218, 0x3EDAAAC560000000
  %$220 = fadd fast float %$219, 0x3FDAAAAAC0000000
  %$221 = fmul fast float %$133, 0x3F56C16C20000000
  %$222 = fadd fast float %$187, %$185
  %$223 = fmul fast float %$222, 0x3EF0001000000000
  %$224 = fadd fast float %$223, %$221
  %$225 = call float @dx.op.unary.f32(i32 22, float %$224)
  %$226 = fsub fast float %$225, %$159
  %$227 = call float @dx.op.unary.f32(i32 22, float %$226)
  %$228 = fdiv fast float %$227, %$220
  %$229 = fsub fast float 1.000000e+00, %$228
  %$230 = call float @dx.op.unary.f32(i32 7, float %$229)
  %$231 = call float @dx.op.unary.f32(i32 23, float %$230)
  %$232 = fmul fast float %$231, 0x3FE3333340000000
  %$233 = call float @dx.op.unary.f32(i32 21, float %$232)
  %$234 = call float @dx.op.binary.f32(i32 35, float 0.000000e+00, float %$233)
  %$235 = fmul fast float %$227, 2.500000e+01
  %$236 = fsub fast float 1.000000e+00, %$235
  %$237 = call float @dx.op.unary.f32(i32 7, float %$236)
  %$238 = call float @dx.op.binary.f32(i32 35, float 0.000000e+00, float %$237)
  %$239 = fadd fast float %$158, 5.000000e+01
  %$240 = bitcast float %$239 to i32
  %$241 = mul i32 %$240, 1973
  %$242 = xor i32 %$241, 71
  %$243 = lshr i32 %$241, 16
  %$244 = xor i32 %$242, %$243
  %$245 = mul i32 %$244, 2146121005
  %$246 = lshr i32 %$245, 15
  %$247 = xor i32 %$246, %$245
  %$248 = mul i32 %$247, -2073254261
  %$249 = lshr i32 %$248, 16
  %$250 = and i32 %$248, 65535
  %$251 = xor i32 %$250, %$249
  %$252 = uitofp i32 %$251 to float
  %$253 = fadd fast float %$150, 5.000000e+01
  %$254 = bitcast float %$253 to i32
  %$255 = mul i32 %$254, 1973
  %$256 = xor i32 %$255, 71
  %$257 = lshr i32 %$255, 16
  %$258 = xor i32 %$256, %$257
  %$259 = mul i32 %$258, 2146121005
  %$260 = lshr i32 %$259, 15
  %$261 = xor i32 %$260, %$259
  %$262 = mul i32 %$261, -2073254261
  %$263 = lshr i32 %$262, 16
  %$264 = and i32 %$262, 65535
  %$265 = xor i32 %$264, %$263
  %$266 = uitofp i32 %$265 to float
  %$267 = fsub fast float %$252, %$266
  %$268 = fmul fast float %$267, %$155
  %$269 = fadd fast float %$158, 5.700000e+01
  %$270 = bitcast float %$269 to i32
  %$271 = mul i32 %$270, 1973
  %$272 = xor i32 %$271, 71
  %$273 = lshr i32 %$271, 16
  %$274 = xor i32 %$272, %$273
  %$275 = mul i32 %$274, 2146121005
  %$276 = lshr i32 %$275, 15
  %$277 = xor i32 %$276, %$275
  %$278 = mul i32 %$277, -2073254261
  %$279 = lshr i32 %$278, 16
  %$280 = and i32 %$278, 65535
  %$281 = xor i32 %$280, %$279
  %$282 = uitofp i32 %$281 to float
  %$283 = fadd fast float %$150, 5.700000e+01
  %$284 = bitcast float %$283 to i32
  %$285 = mul i32 %$284, 1973
  %$286 = xor i32 %$285, 71
  %$287 = lshr i32 %$285, 16
  %$288 = xor i32 %$286, %$287
  %$289 = mul i32 %$288, 2146121005
  %$290 = lshr i32 %$289, 15
  %$291 = xor i32 %$290, %$289
  %$292 = mul i32 %$291, -2073254261
  %$293 = lshr i32 %$292, 16
  %$294 = and i32 %$292, 65535
  %$295 = xor i32 %$294, %$293
  %$296 = uitofp i32 %$295 to float
  %$297 = fsub fast float %$282, %$296
  %$298 = fmul fast float %$297, %$155
  %$299 = fadd fast float %$298, %$296
  %$300 = fmul fast float %$299, 0x3EDAAAC560000000
  %$301 = fadd fast float %$300, 0x3FDAAAAAC0000000
  %$302 = fadd fast float %$268, %$266
  %$303 = fmul fast float %$302, 0x3EF0001000000000
  %$304 = fadd fast float %$303, %$221
  %$305 = call float @dx.op.unary.f32(i32 22, float %$304)
  %$306 = fsub fast float %$305, %$159
  %$307 = call float @dx.op.unary.f32(i32 22, float %$306)
  %$308 = fdiv fast float %$307, %$301
  %$309 = fsub fast float 1.000000e+00, %$308
  %$310 = call float @dx.op.unary.f32(i32 7, float %$309)
  %$311 = call float @dx.op.unary.f32(i32 23, float %$310)
  %$312 = fmul fast float %$311, 0x3FE3333340000000
  %$313 = call float @dx.op.unary.f32(i32 21, float %$312)
  %$314 = call float @dx.op.binary.f32(i32 35, float %$234, float %$313)
  %$315 = fmul fast float %$307, 2.500000e+01
  %$316 = fsub fast float 1.000000e+00, %$315
  %$317 = call float @dx.op.unary.f32(i32 7, float %$316)
  %$318 = call float @dx.op.binary.f32(i32 35, float %$238, float %$317)
  %$319 = fadd fast float %$158, 1.000000e+02
  %$320 = bitcast float %$319 to i32
  %$321 = mul i32 %$320, 1973
  %$322 = xor i32 %$321, 71
  %$323 = lshr i32 %$321, 16
  %$324 = xor i32 %$322, %$323
  %$325 = mul i32 %$324, 2146121005
  %$326 = lshr i32 %$325, 15
  %$327 = xor i32 %$326, %$325
  %$328 = mul i32 %$327, -2073254261
  %$329 = lshr i32 %$328, 16
  %$330 = and i32 %$328, 65535
  %$331 = xor i32 %$330, %$329
  %$332 = uitofp i32 %$331 to float
  %$333 = fadd fast float %$150, 1.000000e+02
  %$334 = bitcast float %$333 to i32
  %$335 = mul i32 %$334, 1973
  %$336 = xor i32 %$335, 71
  %$337 = lshr i32 %$335, 16
  %$338 = xor i32 %$336, %$337
  %$339 = mul i32 %$338, 2146121005
  %$340 = lshr i32 %$339, 15
  %$341 = xor i32 %$340, %$339
  %$342 = mul i32 %$341, -2073254261
  %$343 = lshr i32 %$342, 16
  %$344 = and i32 %$342, 65535
  %$345 = xor i32 %$344, %$343
  %$346 = uitofp i32 %$345 to float
  %$347 = fsub fast float %$332, %$346
  %$348 = fmul fast float %$347, %$155
  %$349 = fadd fast float %$158, 1.070000e+02
  %$350 = bitcast float %$349 to i32
  %$351 = mul i32 %$350, 1973
  %$352 = xor i32 %$351, 71
  %$353 = lshr i32 %$351, 16
  %$354 = xor i32 %$352, %$353
  %$355 = mul i32 %$354, 2146121005
  %$356 = lshr i32 %$355, 15
  %$357 = xor i32 %$356, %$355
  %$358 = mul i32 %$357, -2073254261
  %$359 = lshr i32 %$358, 16
  %$360 = and i32 %$358, 65535
  %$361 = xor i32 %$360, %$359
  %$362 = uitofp i32 %$361 to float
  %$363 = fadd fast float %$150, 1.070000e+02
  %$364 = bitcast float %$363 to i32
  %$365 = mul i32 %$364, 1973
  %$366 = xor i32 %$365, 71
  %$367 = lshr i32 %$365, 16
  %$368 = xor i32 %$366, %$367
  %$369 = mul i32 %$368, 2146121005
  %$370 = lshr i32 %$369, 15
  %$371 = xor i32 %$370, %$369
  %$372 = mul i32 %$371, -2073254261
  %$373 = lshr i32 %$372, 16
  %$374 = and i32 %$372, 65535
  %$375 = xor i32 %$374, %$373
  %$376 = uitofp i32 %$375 to float
  %$377 = fsub fast float %$362, %$376
  %$378 = fmul fast float %$377, %$155
  %$379 = fadd fast float %$378, %$376
  %$380 = fmul fast float %$379, 0x3EDAAAC560000000
  %$381 = fadd fast float %$380, 0x3FDAAAAAC0000000
  %$382 = fadd fast float %$348, %$346
  %$383 = fmul fast float %$382, 0x3EF0001000000000
  %$384 = fadd fast float %$383, %$221
  %$385 = call float @dx.op.unary.f32(i32 22, float %$384)
  %$386 = fsub fast float %$385, %$159
  %$387 = call float @dx.op.unary.f32(i32 22, float %$386)
  %$388 = fdiv fast float %$387, %$381
  %$389 = fsub fast float 1.000000e+00, %$388
  %$390 = call float @dx.op.unary.f32(i32 7, float %$389)
  %$391 = call float @dx.op.unary.f32(i32 23, float %$390)
  %$392 = fmul fast float %$391, 0x3FE3333340000000
  %$393 = call float @dx.op.unary.f32(i32 21, float %$392)
  %$394 = call float @dx.op.binary.f32(i32 35, float %$314, float %$393)
  %$395 = fmul fast float %$387, 2.500000e+01
  %$396 = fsub fast float 1.000000e+00, %$395
  %$397 = call float @dx.op.unary.f32(i32 7, float %$396)
  %$398 = call float @dx.op.binary.f32(i32 35, float %$318, float %$397)
  %$399 = fadd fast float %$158, 1.500000e+02
  %$400 = bitcast float %$399 to i32
  %$401 = mul i32 %$400, 1973
  %$402 = xor i32 %$401, 71
  %$403 = lshr i32 %$401, 16
  %$404 = xor i32 %$402, %$403
  %$405 = mul i32 %$404, 2146121005
  %$406 = lshr i32 %$405, 15
  %$407 = xor i32 %$406, %$405
  %$408 = mul i32 %$407, -2073254261
  %$409 = lshr i32 %$408, 16
  %$410 = and i32 %$408, 65535
  %$411 = xor i32 %$410, %$409
  %$412 = uitofp i32 %$411 to float
  %$413 = fadd fast float %$150, 1.500000e+02
  %$414 = bitcast float %$413 to i32
  %$415 = mul i32 %$414, 1973
  %$416 = xor i32 %$415, 71
  %$417 = lshr i32 %$415, 16
  %$418 = xor i32 %$416, %$417
  %$419 = mul i32 %$418, 2146121005
  %$420 = lshr i32 %$419, 15
  %$421 = xor i32 %$420, %$419
  %$422 = mul i32 %$421, -2073254261
  %$423 = lshr i32 %$422, 16
  %$424 = and i32 %$422, 65535
  %$425 = xor i32 %$424, %$423
  %$426 = uitofp i32 %$425 to float
  %$427 = fsub fast float %$412, %$426
  %$428 = fmul fast float %$427, %$155
  %$429 = fadd fast float %$158, 1.570000e+02
  %$430 = bitcast float %$429 to i32
  %$431 = mul i32 %$430, 1973
  %$432 = xor i32 %$431, 71
  %$433 = lshr i32 %$431, 16
  %$434 = xor i32 %$432, %$433
  %$435 = mul i32 %$434, 2146121005
  %$436 = lshr i32 %$435, 15
  %$437 = xor i32 %$436, %$435
  %$438 = mul i32 %$437, -2073254261
  %$439 = lshr i32 %$438, 16
  %$440 = and i32 %$438, 65535
  %$441 = xor i32 %$440, %$439
  %$442 = uitofp i32 %$441 to float
  %$443 = fadd fast float %$150, 1.570000e+02
  %$444 = bitcast float %$443 to i32
  %$445 = mul i32 %$444, 1973
  %$446 = xor i32 %$445, 71
  %$447 = lshr i32 %$445, 16
  %$448 = xor i32 %$446, %$447
  %$449 = mul i32 %$448, 2146121005
  %$450 = lshr i32 %$449, 15
  %$451 = xor i32 %$450, %$449
  %$452 = mul i32 %$451, -2073254261
  %$453 = lshr i32 %$452, 16
  %$454 = and i32 %$452, 65535
  %$455 = xor i32 %$454, %$453
  %$456 = uitofp i32 %$455 to float
  %$457 = fsub fast float %$442, %$456
  %$458 = fmul fast float %$457, %$155
  %$459 = fadd fast float %$458, %$456
  %$460 = fmul fast float %$459, 0x3EDAAAC560000000
  %$461 = fadd fast float %$460, 0x3FDAAAAAC0000000
  %$462 = fadd fast float %$428, %$426
  %$463 = fmul fast float %$462, 0x3EF0001000000000
  %$464 = fadd fast float %$463, %$221
  %$465 = call float @dx.op.unary.f32(i32 22, float %$464)
  %$466 = fsub fast float %$465, %$159
  %$467 = call float @dx.op.unary.f32(i32 22, float %$466)
  %$468 = fdiv fast float %$467, %$461
  %$469 = fsub fast float 1.000000e+00, %$468
  %$470 = call float @dx.op.unary.f32(i32 7, float %$469)
  %$471 = call float @dx.op.unary.f32(i32 23, float %$470)
  %$472 = fmul fast float %$471, 0x3FE3333340000000
  %$473 = call float @dx.op.unary.f32(i32 21, float %$472)
  %$474 = call float @dx.op.binary.f32(i32 35, float %$394, float %$473)
  %$475 = fmul fast float %$467, 2.500000e+01
  %$476 = fsub fast float 1.000000e+00, %$475
  %$477 = call float @dx.op.unary.f32(i32 7, float %$476)
  %$478 = call float @dx.op.binary.f32(i32 35, float %$398, float %$477)
  %$479 = fsub fast float -0.000000e+00, %$226
  %$480 = call float @dx.op.unary.f32(i32 22, float %$479)
  %$481 = fdiv fast float %$480, %$220
  %$482 = fsub fast float 1.000000e+00, %$481
  %$483 = call float @dx.op.unary.f32(i32 7, float %$482)
  %$484 = call float @dx.op.unary.f32(i32 23, float %$483)
  %$485 = fmul fast float %$484, 0x3FE3333340000000
  %$486 = call float @dx.op.unary.f32(i32 21, float %$485)
  %$487 = call float @dx.op.binary.f32(i32 35, float 0.000000e+00, float %$486)
  %$488 = fmul fast float %$480, 2.500000e+01
  %$489 = fsub fast float 1.000000e+00, %$488
  %$490 = call float @dx.op.unary.f32(i32 7, float %$489)
  %$491 = call float @dx.op.binary.f32(i32 35, float 0.000000e+00, float %$490)
  %$492 = fsub fast float -0.000000e+00, %$306
  %$493 = call float @dx.op.unary.f32(i32 22, float %$492)
  %$494 = fdiv fast float %$493, %$301
  %$495 = fsub fast float 1.000000e+00, %$494
  %$496 = call float @dx.op.unary.f32(i32 7, float %$495)
  %$497 = call float @dx.op.unary.f32(i32 23, float %$496)
  %$498 = fmul fast float %$497, 0x3FE3333340000000
  %$499 = call float @dx.op.unary.f32(i32 21, float %$498)
  %$500 = call float @dx.op.binary.f32(i32 35, float %$487, float %$499)
  %$501 = fmul fast float %$493, 2.500000e+01
  %$502 = fsub fast float 1.000000e+00, %$501
  %$503 = call float @dx.op.unary.f32(i32 7, float %$502)
  %$504 = call float @dx.op.binary.f32(i32 35, float %$491, float %$503)
  %$505 = fsub fast float -0.000000e+00, %$386
  %$506 = call float @dx.op.unary.f32(i32 22, float %$505)
  %$507 = fdiv fast float %$506, %$381
  %$508 = fsub fast float 1.000000e+00, %$507
  %$509 = call float @dx.op.unary.f32(i32 7, float %$508)
  %$510 = call float @dx.op.unary.f32(i32 23, float %$509)
  %$511 = fmul fast float %$510, 0x3FE3333340000000
  %$512 = call float @dx.op.unary.f32(i32 21, float %$511)
  %$513 = call float @dx.op.binary.f32(i32 35, float %$500, float %$512)
  %$514 = fmul fast float %$506, 2.500000e+01
  %$515 = fsub fast float 1.000000e+00, %$514
  %$516 = call float @dx.op.unary.f32(i32 7, float %$515)
  %$517 = call float @dx.op.binary.f32(i32 35, float %$504, float %$516)
  %$518 = fsub fast float -0.000000e+00, %$466
  %$519 = call float @dx.op.unary.f32(i32 22, float %$518)
  %$520 = fdiv fast float %$519, %$461
  %$521 = fsub fast float 1.000000e+00, %$520
  %$522 = call float @dx.op.unary.f32(i32 7, float %$521)
  %$523 = call float @dx.op.unary.f32(i32 23, float %$522)
  %$524 = fmul fast float %$523, 0x3FE3333340000000
  %$525 = call float @dx.op.unary.f32(i32 21, float %$524)
  %$526 = call float @dx.op.binary.f32(i32 35, float %$513, float %$525)
  %$527 = fmul fast float %$519, 2.500000e+01
  %$528 = fsub fast float 1.000000e+00, %$527
  %$529 = call float @dx.op.unary.f32(i32 7, float %$528)
  %$530 = call float @dx.op.binary.f32(i32 35, float %$517, float %$529)
  %$531 = fmul fast float %$146, 2.000000e+00
  %$532 = fadd fast float %$531, 5.000000e-01
  %$533 = call float @dx.op.unary.f32(i32 7, float %$532)
  %$534 = fsub fast float %$474, %$526
  %$535 = fsub fast float %$478, %$530
  %$536 = fmul fast float %$533, %$534
  %$537 = fmul fast float %$533, %$535
  %$538 = fadd fast float %$536, %$526
  %$539 = fadd fast float %$537, %$530
  %$540 = fmul fast float %$538, 0x3FED70A3E0000000
  %$541 = fadd fast float %$540, 0x3FB47AE140000000
  %$542 = fmul fast float %$539, 0x3FE99999A0000000
  %$543 = fadd fast float %$542, 1.000000e+00
  %$544 = fmul fast float %$541, %$543
  %$545 = fadd fast float %$541, 0.000000e+00
  %$546 = fadd fast float %$544, 0.000000e+00

;;; block 11
  %$547 = fmul fast float <1>, %$545

;;; block 12
  <1> = fcmp fast ogt float %$547, 0.000000e+00

;;; block 13
  %$548 = fadd fast float <1>, -5.000000e-01
  %$549 = fmul fast float %$548, %$546
  %$550 = fadd fast float %$549, 5.000000e-01

;;; block 14
  %$551 = fadd fast float <1>, -5.000000e-01
  %$552 = fmul fast float %$551, %$546
  %$553 = fadd fast float %$552, 5.000000e-01

;;; block 15
  <1> = fmul fast float %$550, 2.000000e+00

;;; block 16
  <1> = fmul fast float %$553, 2.000000e+00

;;; block 17
  <1> = fadd fast float %$547, -1.000000e+00

;;; block 18
  %$554 = fcmp fast ogt float %$125, 1.000000e+09

;;; block 19
  <1> = select i1 %$554, float 0.000000e+00, float <2>

;;; block 20
  <1> = fmul fast float <2>, %$125

;;; block 21
  <1> = fsub fast float <2>, %$122

;;; block 22
  <1> = fsub fast float <2>, %$123

;;; block 23
  <1> = fsub fast float <2>, %$124

;;; block 24
  <1> = fadd fast float <2>, %$122

;;; block 25
  <1> = fadd fast float <2>, %$123

;;; block 26
  <1> = fadd fast float <2>, %$124

;;; block 27
  <1> = phi float [ <2>, <3> ], [ %$122, <4> ]

;;; block 28
  <1> = phi float [ <2>, <3> ], [ %$123, <4> ]

;;; block 29
  <1> = phi float [ <2>, <3> ], [ %$124, <4> ]

;;; block 30
  <1> = phi float [ <2>, <3> ], [ %$125, <4> ]

;;; block 31
  %$555 = fmul fast float <1>, 1.024000e+03
  %$556 = fsub fast float %$555, 5.000000e-01
  %$557 = call float @dx.op.unary.f32(i32 22, float %$556)
  %$558 = fsub fast float %$556, %$557
  %$559 = fmul fast float %$557, %$557
  %$560 = fmul fast float %$559, %$557
  %$561 = fsub fast float 1.000000e+00, %$557
  %$562 = fmul fast float %$561, %$561
  %$563 = fmul fast float %$562, %$561
  %$564 = fmul fast float %$563, 0x3FC5555560000000
  %$565 = fmul fast float %$560, 0x3FC5555560000000
  %$566 = fmul fast float %$560, 5.000000e-01
  %$567 = fsub fast float %$566, %$559
  %$568 = fadd fast float %$567, 0x3FE5555560000000
  %$569 = fadd fast float %$564, %$568
  %$570 = fadd fast float %$569, %$565
  %$571 = fsub fast float 1.000000e+00, %$570
  %$572 = fadd fast float %$571, %$565
  %$573 = fdiv fast float %$568, %$569
  %$574 = fdiv fast float %$565, %$572
  %$575 = fadd fast float %$558, %$573
  %$576 = fadd fast float %$558, %$574
  %$577 = fadd fast float %$575, -5.000000e-01
  %$578 = fadd fast float %$576, 1.500000e+00
  %$579 = fmul fast float %$577, 9.765625e-04
  %$580 = fmul fast float %$578, 9.765625e-04
  %$581 = fmul fast float <2>, 1.024000e+03
  %$582 = fsub fast float %$581, 5.000000e-01
  %$583 = call float @dx.op.unary.f32(i32 22, float %$582)
  %$584 = fsub fast float %$582, %$583
  %$585 = fmul fast float %$583, %$583
  %$586 = fmul fast float %$585, %$583
  %$587 = fsub fast float 1.000000e+00, %$583
  %$588 = fmul fast float %$587, %$587
  %$589 = fmul fast float %$588, %$587
  %$590 = fmul fast float %$589, 0x3FC5555560000000
  %$591 = fmul fast float %$586, 0x3FC5555560000000
  %$592 = fmul fast float %$586, 5.000000e-01
  %$593 = fsub fast float %$592, %$585
  %$594 = fadd fast float %$593, 0x3FE5555560000000
  %$595 = fadd fast float %$590, %$594
  %$596 = fadd fast float %$595, %$591
  %$597 = fsub fast float 1.000000e+00, %$596
  %$598 = fadd fast float %$597, %$591
  %$599 = fdiv fast float %$594, %$595
  %$600 = fdiv fast float %$591, %$598
  %$601 = fadd fast float %$584, %$599
  %$602 = fadd fast float %$584, %$600
  %$603 = fadd fast float %$601, -5.000000e-01
  %$604 = fadd fast float %$602, 1.500000e+00
  %$605 = fmul fast float %$603, 9.765625e-04
  %$606 = fmul fast float %$604, 9.765625e-04
  %$607 = fadd fast float %$579, 9.765625e-04
  %$608 = fadd fast float %$580, 9.765625e-04
  %$609 = fadd fast float %$605, 9.765625e-04
  %$610 = fadd fast float %$606, 9.765625e-04
  %$611 = call %dx.types.ResRet.f32 @dx.op.sampleLevel.f32(i32 62, %dx.types.Handle <3>, %dx.types.Handle <4>, float %$579, float %$605, float undef, float undef, i32 0, i32 0, i32 undef, float 0.000000e+00)
  %$612 = call %dx.types.ResRet.f32 @dx.op.sampleLevel.f32(i32 62, %dx.types.Handle <3>, %dx.types.Handle <4>, float %$580, float %$605, float undef, float undef, i32 0, i32 0, i32 undef, float 0.000000e+00)
  %$613 = call %dx.types.ResRet.f32 @dx.op.sampleLevel.f32(i32 62, %dx.types.Handle <3>, %dx.types.Handle <4>, float %$579, float %$606, float undef, float undef, i32 0, i32 0, i32 undef, float 0.000000e+00)
  %$614 = call %dx.types.ResRet.f32 @dx.op.sampleLevel.f32(i32 62, %dx.types.Handle <3>, %dx.types.Handle <4>, float %$580, float %$606, float undef, float undef, i32 0, i32 0, i32 undef, float 0.000000e+00)
  %$615 = extractvalue %dx.types.ResRet.f32 %$611, 3
  %$616 = extractvalue %dx.types.ResRet.f32 %$612, 3
  %$617 = extractvalue %dx.types.ResRet.f32 %$613, 3
  %$618 = extractvalue %dx.types.ResRet.f32 %$614, 3
  %$619 = fmul fast float %$615, %$569
  %$620 = fmul fast float %$616, %$572
  %$621 = fadd fast float %$619, %$620
  %$622 = fmul fast float %$617, %$569
  %$623 = fmul fast float %$618, %$572
  %$624 = fadd fast float %$622, %$623
  %$625 = fmul fast float %$621, %$595
  %$626 = fmul fast float %$624, %$598
  %$627 = fadd fast float %$625, %$626
  %$628 = call %dx.types.ResRet.f32 @dx.op.sampleLevel.f32(i32 62, %dx.types.Handle <3>, %dx.types.Handle <4>, float %$607, float %$605, float undef, float undef, i32 0, i32 0, i32 undef, float 0.000000e+00)
  %$629 = call %dx.types.ResRet.f32 @dx.op.sampleLevel.f32(i32 62, %dx.types.Handle <3>, %dx.types.Handle <4>, float %$608, float %$605, float undef, float undef, i32 0, i32 0, i32 undef, float 0.000000e+00)
  %$630 = call %dx.types.ResRet.f32 @dx.op.sampleLevel.f32(i32 62, %dx.types.Handle <3>, %dx.types.Handle <4>, float %$607, float %$606, float undef, float undef, i32 0, i32 0, i32 undef, float 0.000000e+00)
  %$631 = call %dx.types.ResRet.f32 @dx.op.sampleLevel.f32(i32 62, %dx.types.Handle <3>, %dx.types.Handle <4>, float %$608, float %$606, float undef, float undef, i32 0, i32 0, i32 undef, float 0.000000e+00)
  %$632 = extractvalue %dx.types.ResRet.f32 %$628, 3
  %$633 = extractvalue %dx.types.ResRet.f32 %$629, 3
  %$634 = extractvalue %dx.types.ResRet.f32 %$630, 3
  %$635 = extractvalue %dx.types.ResRet.f32 %$631, 3
  %$636 = fmul fast float %$632, %$569
  %$637 = fmul fast float %$633, %$572
  %$638 = fadd fast float %$636, %$637
  %$639 = fmul fast float %$634, %$569
  %$640 = fmul fast float %$635, %$572
  %$641 = fadd fast float %$639, %$640
  %$642 = fmul fast float %$638, %$595
  %$643 = fmul fast float %$641, %$598
  %$644 = fadd fast float %$642, %$643
  %$645 = call %dx.types.ResRet.f32 @dx.op.sampleLevel.f32(i32 62, %dx.types.Handle <3>, %dx.types.Handle <4>, float %$579, float %$609, float undef, float undef, i32 0, i32 0, i32 undef, float 0.000000e+00)
  %$646 = call %dx.types.ResRet.f32 @dx.op.sampleLevel.f32(i32 62, %dx.types.Handle <3>, %dx.types.Handle <4>, float %$580, float %$609, float undef, float undef, i32 0, i32 0, i32 undef, float 0.000000e+00)
  %$647 = call %dx.types.ResRet.f32 @dx.op.sampleLevel.f32(i32 62, %dx.types.Handle <3>, %dx.types.Handle <4>, float %$579, float %$610, float undef, float undef, i32 0, i32 0, i32 undef, float 0.000000e+00)
  %$648 = call %dx.types.ResRet.f32 @dx.op.sampleLevel.f32(i32 62, %dx.types.Handle <3>, %dx.types.Handle <4>, float %$580, float %$610, float undef, float undef, i32 0, i32 0, i32 undef, float 0.000000e+00)
  %$649 = extractvalue %dx.types.ResRet.f32 %$645, 3
  %$650 = extractvalue %dx.types.ResRet.f32 %$646, 3
  %$651 = extractvalue %dx.types.ResRet.f32 %$647, 3
  %$652 = extractvalue %dx.types.ResRet.f32 %$648, 3
  %$653 = fmul fast float %$649, %$569
  %$654 = fmul fast float %$650, %$572
  %$655 = fadd fast float %$653, %$654
  %$656 = fmul fast float %$651, %$569
  %$657 = fmul fast float %$652, %$572
  %$658 = fadd fast float %$656, %$657
  %$659 = fmul fast float %$655, %$595
  %$660 = fmul fast float %$658, %$598
  %$661 = fadd fast float %$659, %$660
  %$662 = fadd fast float %$627, 0.000000e+00
  %$663 = fsub fast float %$627, %$644
  %$664 = fsub fast float %$661, %$627
  %$665 = fmul fast float %$662, 4.000000e+00
  %$666 = fsub fast float 1.000000e+00, %$665
  %$667 = call float @dx.op.unary.f32(i32 7, float %$666)
  %$668 = fmul fast float %$667, 7.500000e-01
  %$669 = fadd fast float %$668, 2.500000e-01
  %$670 = fmul fast float %$663, %$669
  %$671 = fmul fast float %$664, %$669
  %$672 = fmul fast float %$670, 0x40099999A0000000
  %$673 = fmul fast float %$671, 0x40099999A0000000
  %$674 = call float @dx.op.binary.f32(i32 35, float %$672, float 0xBFE3333340000000)
  %$675 = call float @dx.op.binary.f32(i32 36, float %$674, float 0x3FE3333340000000)
  %$676 = call float @dx.op.binary.f32(i32 35, float %$673, float 0xBFE3333340000000)
  %$677 = call float @dx.op.binary.f32(i32 36, float %$676, float 0x3FE3333340000000)
  %$678 = fadd fast float <5>, %$675
  %$679 = fadd fast float <6>, %$677

;;; block 32
  <1> = call float @dx.op.dot3.f32(i32 55, float %$678, float %$679, float <2>, float %$678, float %$679, float <2>)

;;; block 33
  <1> = fmul fast float <2>, %$678

;;; block 34
  <1> = fmul fast float <2>, %$679

;;; block 35
  %$680 = fmul fast float <1>, 4.000000e+00
  %$681 = fsub fast float 1.000000e+00, %$680
  %$682 = call float @dx.op.unary.f32(i32 7, float %$681)
  %$683 = fmul fast float <2>, 2.000000e+00
  %$684 = fadd fast float %$683, -1.000000e+00
  %$685 = call float @dx.op.unary.f32(i32 7, float %$684)
  %$686 = fsub fast float 1.000000e+00, %$685
  %$687 = fcmp fast oge float <2>, 0x3FDCCCCCC0000000
  %$688 = select i1 %$687, float %$686, float %$682
  %$689 = fmul fast float %$688, 0x3FD1EB8520000000
  %$690 = fadd fast float %$689, 0x3FB1EB8520000000
  %$691 = call float @dx.op.unary.f32(i32 24, float <1>)
  %$692 = call float @dx.op.unary.f32(i32 24, float %$691)
  %$693 = fsub fast float %$692, <1>
  %$694 = fmul fast float %$693, %$682
  %$695 = fadd fast float %$694, <1>
  %$696 = fmul fast float %$682, 0x3FD6666660000000
  %$697 = fadd fast float %$696, 1.000000e+00
  %$698 = fmul fast float %$695, %$697
  %$699 = fmul fast float %$698, 0x3FF99999A0000000
  %$700 = call float @dx.op.unary.f32(i32 7, float %$699)
  %$701 = fmul fast float %$688, 0x3FE3333340000000
  %$702 = fmul fast float %$682, 0x3FC147AE20000000
  %$703 = fadd fast float %$702, 0x3FB0A3D700000000
  %$704 = fsub fast float 0x3FB1EB8520000000, %$703
  %$705 = fmul fast float %$704, %$701
  %$706 = fadd fast float %$703, %$705
  %$707 = fmul fast float %$682, 0x3F6B089A00000000
  %$708 = fadd fast float %$707, 0x3F53A92A40000000
  %$709 = fsub fast float 0x3F589374C0000000, %$708
  %$710 = fmul fast float %$709, %$701
  %$711 = fadd fast float %$708, %$710
  %$712 = fmul fast float %$682, 0x3F76872B00000000
  %$713 = fadd fast float %$712, 0x3F647AE140000000
  %$714 = fsub fast float 0x3F647AE140000000, %$713
  %$715 = fmul fast float %$714, %$701
  %$716 = fadd fast float %$713, %$715

;;; block 36
  <1> = fsub fast float %$706, <2>

;;; block 37
  <1> = fsub fast float %$711, <2>

;;; block 38
  <1> = fsub fast float %$716, <2>

;;; block 39
  <1> = fmul fast float %$700, <2>

;;; block 40
  %$717 = fsub fast float %$690, <1>

;;; block 41
  <1> = fmul fast float %$717, <2>

;;; block 42
  %$718 = call %dx.types.ResRet.f32 @dx.op.textureLoad.f32(i32 66, %dx.types.Handle <1>, i32 0, i32 0, i32 0, i32 undef, i32 undef, i32 undef, i32 undef)
  %$719 = extractvalue %dx.types.ResRet.f32 %$718, 1
  %$720 = extractvalue %dx.types.ResRet.f32 %$718, 2
  %$721 = fmul fast float %$720, 2.550000e+02
  %$722 = fadd fast float %$721, -4.200000e+01
  %$723 = call float @dx.op.unary.f32(i32 6, float %$722)
  %$724 = fcmp fast olt float %$723, 5.000000e-01
  br i1 %$724, label %$725, label %$869
%$725:
  %$726 = fmul fast float %$719, 3.187500e+01
  %$727 = fptoui float %$726 to i32
  %$728 = and i32 %$727, 63
  %$729 = call %dx.types.Handle @dx.op.createHandle(i32 57, i8 1, i32 0, i32 %$728, i1 false)
  %$730 = call float @dx.op.loadInput.f32(i32 4, i32 2, i32 0, i8 0, i32 undef)
  %$731 = call float @dx.op.loadInput.f32(i32 4, i32 2, i32 0, i8 1, i32 undef)
  %$732 = call float @dx.op.loadInput.f32(i32 4, i32 2, i32 0, i8 2, i32 undef)
  %$733 = call float @dx.op.loadInput.f32(i32 4, i32 3, i32 0, i8 0, i32 undef)
  %$734 = call float @dx.op.loadInput.f32(i32 4, i32 3, i32 0, i8 1, i32 undef)
  %$735 = call float @dx.op.loadInput.f32(i32 4, i32 3, i32 0, i8 2, i32 undef)
  %$736 = call float @dx.op.loadInput.f32(i32 4, i32 3, i32 0, i8 3, i32 undef)
  %$737 = fmul fast float %$732, %$733
  %$738 = fmul fast float %$730, %$735
  %$739 = fsub fast float %$737, %$738
  %$740 = fcmp fast olt float %$736, 0.000000e+00
  %$741 = fsub fast float 0.000000e+00, %$739
  %$742 = select i1 %$740, float %$739, float %$741
  %$743 = fsub fast float 0.000000e+00, %$734
  %$744 = fmul fast float <2>, 1.280000e+02
  %$745 = fmul fast float <3>, 1.280000e+02
  %$746 = fptosi float %$744 to i32
  %$747 = fptosi float %$745 to i32
  call void @dx.op.textureStore.f32(i32 67, %dx.types.Handle %$729, i32 %$746, i32 %$747, i32 undef, float %$743, float %$742, float 1.000000e+00, float %$731, i8 15)
  %$748 = fmul fast float <2>, 1.024000e+03
  %$749 = fmul fast float <3>, 1.024000e+03
  %$750 = fptosi float %$748 to i32
  %$751 = fptosi float %$749 to i32
  %$752 = call %dx.types.ResRet.f32 @dx.op.textureLoad.f32(i32 66, %dx.types.Handle <1>, i32 0, i32 %$750, i32 %$751, i32 undef, i32 undef, i32 undef, i32 undef)
  %$753 = extractvalue %dx.types.ResRet.f32 %$752, 3
  %$754 = extractvalue %dx.types.ResRet.f32 %$752, 1
  %$755 = extractvalue %dx.types.ResRet.f32 %$752, 2
  %$756 = fcmp fast oge float %$755, 0x3FDCCCCCC0000000
  %$757 = select i1 %$756, float %$754, float 0.000000e+00
  %$758 = call float @dx.op.binary.f32(i32 35, float %$753, float %$757)
  %$759 = fcmp fast ogt float %$758, 5.000000e-01
  br i1 %$759, label %$760, label %$868
%$760:
  %$761 = call float @dx.op.loadInput.f32(i32 4, i32 0, i32 0, i8 0, i32 undef)
  %$762 = call float @dx.op.loadInput.f32(i32 4, i32 0, i32 0, i8 1, i32 undef)
  %$763 = call float @dx.op.loadInput.f32(i32 4, i32 0, i32 0, i8 2, i32 undef)
  %$764 = call %dx.types.CBufRet.f32 @dx.op.cbufferLoadLegacy.f32(i32 59, %dx.types.Handle <4>, i32 38)
  %$765 = extractvalue %dx.types.CBufRet.f32 %$764, 0
  %$766 = extractvalue %dx.types.CBufRet.f32 %$764, 1
  %$767 = extractvalue %dx.types.CBufRet.f32 %$764, 2
  %$768 = extractvalue %dx.types.CBufRet.f32 %$764, 3
  %$769 = fmul fast float %$761, %$765
  %$770 = fmul fast float %$769, 2.000000e+00
  %$771 = fadd fast float %$770, -1.000000e+00
  %$772 = fmul fast float %$762, %$766
  %$773 = fmul fast float %$772, 2.000000e+00
  %$774 = fsub fast float 1.000000e+00, %$773
  %$775 = call %dx.types.CBufRet.f32 @dx.op.cbufferLoadLegacy.f32(i32 59, %dx.types.Handle <4>, i32 16)
  %$776 = extractvalue %dx.types.CBufRet.f32 %$775, 0
  %$777 = extractvalue %dx.types.CBufRet.f32 %$775, 1
  %$778 = extractvalue %dx.types.CBufRet.f32 %$775, 2
  %$779 = extractvalue %dx.types.CBufRet.f32 %$775, 3
  %$780 = fmul fast float %$776, %$771
  %$781 = call float @dx.op.tertiary.f32(i32 46, float %$777, float %$774, float %$780)
  %$782 = call float @dx.op.tertiary.f32(i32 46, float %$778, float %$763, float %$781)
  %$783 = fadd fast float %$782, %$779
  %$784 = call %dx.types.CBufRet.f32 @dx.op.cbufferLoadLegacy.f32(i32 59, %dx.types.Handle <4>, i32 17)
  %$785 = extractvalue %dx.types.CBufRet.f32 %$784, 0
  %$786 = extractvalue %dx.types.CBufRet.f32 %$784, 1
  %$787 = extractvalue %dx.types.CBufRet.f32 %$784, 2
  %$788 = extractvalue %dx.types.CBufRet.f32 %$784, 3
  %$789 = fmul fast float %$785, %$771
  %$790 = call float @dx.op.tertiary.f32(i32 46, float %$786, float %$774, float %$789)
  %$791 = call float @dx.op.tertiary.f32(i32 46, float %$787, float %$763, float %$790)
  %$792 = fadd fast float %$791, %$788
  %$793 = call %dx.types.CBufRet.f32 @dx.op.cbufferLoadLegacy.f32(i32 59, %dx.types.Handle <4>, i32 18)
  %$794 = extractvalue %dx.types.CBufRet.f32 %$793, 0
  %$795 = extractvalue %dx.types.CBufRet.f32 %$793, 1
  %$796 = extractvalue %dx.types.CBufRet.f32 %$793, 2
  %$797 = extractvalue %dx.types.CBufRet.f32 %$793, 3
  %$798 = fmul fast float %$794, %$771
  %$799 = call float @dx.op.tertiary.f32(i32 46, float %$795, float %$774, float %$798)
  %$800 = call float @dx.op.tertiary.f32(i32 46, float %$796, float %$763, float %$799)
  %$801 = fadd fast float %$800, %$797
  %$802 = call %dx.types.CBufRet.f32 @dx.op.cbufferLoadLegacy.f32(i32 59, %dx.types.Handle <4>, i32 19)
  %$803 = extractvalue %dx.types.CBufRet.f32 %$802, 0
  %$804 = extractvalue %dx.types.CBufRet.f32 %$802, 1
  %$805 = extractvalue %dx.types.CBufRet.f32 %$802, 2
  %$806 = extractvalue %dx.types.CBufRet.f32 %$802, 3
  %$807 = fmul fast float %$803, %$771
  %$808 = call float @dx.op.tertiary.f32(i32 46, float %$804, float %$774, float %$807)
  %$809 = call float @dx.op.tertiary.f32(i32 46, float %$805, float %$763, float %$808)
  %$810 = fadd fast float %$809, %$806
  %$811 = fdiv fast float 1.000000e+00, %$810
  %$812 = fmul fast float %$783, %$811
  %$813 = fmul fast float %$792, %$811
  %$814 = fmul fast float %$801, %$811
  %$815 = fmul fast float %$812, 1.000000e+00
  %$816 = call float @dx.op.unary.f32(i32 27, float %$815)
  %$817 = fmul fast float %$813, 1.000000e+00
  %$818 = call float @dx.op.unary.f32(i32 27, float %$817)
  %$819 = fmul fast float %$814, 1.000000e+00
  %$820 = call float @dx.op.unary.f32(i32 27, float %$819)
  %$821 = fptosi float %$816 to i32
  %$822 = add i32 %$821, 512
  %$823 = and i32 %$822, 1023
  %$824 = fptosi float %$818 to i32
  %$825 = add i32 %$824, 512
  %$826 = and i32 %$825, 1023
  %$827 = fptosi float %$820 to i32
  %$828 = add i32 %$827, 512
  %$829 = and i32 %$828, 1023
  %$830 = shl i32 %$826, 10
  %$831 = shl i32 %$829, 20
  %$832 = or i32 %$823, %$830
  %$833 = or i32 %$832, %$831
  %$834 = or i32 %$833, 1073741824
  %$835 = mul i32 %$834, -1640531535
  %$836 = lshr i32 %$835, 13
  %$837 = shl i32 %$836, 4
  %$838 = add i32 %$837, 16
  %$839 = call %dx.types.Handle @dx.op.createHandle(i32 57, i8 1, i32 1, i32 128, i1 false)
  %$840 = call %dx.types.ResRet.i32 @dx.op.bufferLoad.i32(i32 68, %dx.types.Handle %$839, i32 0, i32 undef)
  %$841 = extractvalue %dx.types.ResRet.i32 %$840, 0
  %$842 = fmul fast float %$758, 2.550000e+02
  %$843 = fptoui float %$842 to i32
  %$844 = shl i32 %$841, 8
  %$845 = or i32 %$844, %$843
  call void @dx.op.bufferStore.i32(i32 69, %dx.types.Handle %$839, i32 %$838, i32 undef, i32 %$834, i32 undef, i32 undef, i32 undef, i8 1)
  %$846 = add i32 %$838, 4
  %$847 = fmul fast float %$730, 5.000000e-01
  %$848 = fadd fast float %$847, 5.000000e-01
  %$849 = call float @dx.op.unary.f32(i32 7, float %$848)
  %$850 = fmul fast float %$849, 1.023000e+03
  %$851 = fptoui float %$850 to i32
  %$852 = fmul fast float %$731, 5.000000e-01
  %$853 = fadd fast float %$852, 5.000000e-01
  %$854 = call float @dx.op.unary.f32(i32 7, float %$853)
  %$855 = fmul fast float %$854, 1.023000e+03
  %$856 = fptoui float %$855 to i32
  %$857 = shl i32 %$856, 10
  %$858 = fmul fast float %$732, 5.000000e-01
  %$859 = fadd fast float %$858, 5.000000e-01
  %$860 = call float @dx.op.unary.f32(i32 7, float %$859)
  %$861 = fmul fast float %$860, 1.023000e+03
  %$862 = fptoui float %$861 to i32
  %$863 = shl i32 %$862, 20
  %$864 = or i32 %$851, %$857
  %$865 = or i32 %$864, %$863
  %$866 = add i32 %$838, 8
  call void @dx.op.bufferStore.i32(i32 69, %dx.types.Handle %$839, i32 %$866, i32 undef, i32 %$865, i32 undef, i32 undef, i32 undef, i8 1)
  %$867 = call i32 @dx.op.atomicBinOp.i32(i32 78, %dx.types.Handle %$839, i32 7, i32 %$846, i32 undef, i32 undef, i32 %$845)
  br label %$868
%$868:
  br label %$869
%$869:

;;; block 43
declare void @dx.op.textureStore.f32(i32, %dx.types.Handle, i32, i32, i32, float, float, float, float, i8) #1
declare void @dx.op.bufferStore.i32(i32, %dx.types.Handle, i32, i32, i32, i32, i32, i32, i8) #1
declare i32 @dx.op.atomicBinOp.i32(i32, %dx.types.Handle, i32, i32, i32, i32, i32) #1

;;; block 44
!dx.valver = !{!$870}

;;; block 45
!dx.resources = !{!$871}

;;; block 46
!$870 = !{i32 1, i32 8}

;;; block 47
!$871 = !{<1>, !$872, <2>, <3>}

;;; block 48
<1> = !{i32 6, %"class.StructuredBuffer<GenericClusterWWE>"* undef, !"", i32 1, i32 4, i32 1, i32 12, i32 0, !$870}

;;; block 49


;;; block 50
!$872 = !{!$873, !$874}
!$873 = !{i32 0, [128 x %"class.RWTexture2D<vector<float, 4> >"]* undef, !"", i32 1, i32 0, i32 128, i32 2, i1 false, i1 false, i1 false, <1>}
!$874 = !{i32 1, %struct.RWByteAddressBuffer* undef, !"", i32 1, i32 128, i32 1, i32 11, i1 false, i1 false, i1 false, null}

;;; block 51
<1> = !{void ()* @main, !"main", <2>, !$871, !$875}

;;; block 52
!$875 = !{i32 0, i64 557336}

;;; block 53
  %$126 = call %dx.types.CBufRet.i32 @dx.op.cbufferLoadLegacy.i32(i32 59, %dx.types.Handle <1>, i32 0)
  %$127 = extractvalue %dx.types.CBufRet.i32 %$126, 3
  %$128 = uitofp i32 %$127 to float
  %$129 = call float @dx.op.loadInput.f32(i32 4, i32 2, i32 0, i8 0, i32 undef)
  %$130 = call float @dx.op.loadInput.f32(i32 4, i32 2, i32 0, i8 1, i32 undef)
  %$131 = call float @dx.op.loadInput.f32(i32 4, i32 2, i32 0, i8 2, i32 undef)
  %$132 = call float @dx.op.loadInput.f32(i32 4, i32 3, i32 0, i8 0, i32 undef)
  %$133 = call float @dx.op.loadInput.f32(i32 4, i32 3, i32 0, i8 1, i32 undef)
  %$134 = call float @dx.op.loadInput.f32(i32 4, i32 3, i32 0, i8 2, i32 undef)
  %$135 = call float @dx.op.loadInput.f32(i32 4, i32 3, i32 0, i8 3, i32 undef)
  %$136 = fmul fast float %$131, %$132
  %$137 = fmul fast float %$129, %$134
  %$138 = fsub fast float %$136, %$137
  %$139 = fcmp fast olt float %$135, 0.000000e+00
  %$140 = fsub fast float 0.000000e+00, %$138
  %$141 = select i1 %$139, float %$138, float %$140
  %$142 = fsub fast float 0.000000e+00, %$133
  %$143 = call float @dx.op.unary.f32(i32 22, float <2>)
  %$144 = fmul fast float %$143, 2.400000e+01
  %$145 = call float @dx.op.unary.f32(i32 27, float %$144)
  %$146 = fsub fast float %$144, %$145
  %$147 = fmul fast float %$146, %$146
  %$148 = fmul fast float %$146, 2.000000e+00
  %$149 = fsub fast float 3.000000e+00, %$148
  %$150 = fmul fast float %$147, %$149
  %$151 = fadd fast float %$145, 1.000000e+00
  %$152 = fcmp fast oge float %$151, 2.400000e+01
  %$153 = select i1 %$152, float 0.000000e+00, float %$151
  %$154 = call float @dx.op.unary.f32(i32 22, float <3>)
  %$155 = bitcast float %$153 to i32
  %$156 = mul i32 %$155, 1973
  %$157 = xor i32 %$156, 71
  %$158 = lshr i32 %$156, 16
  %$159 = xor i32 %$157, %$158
  %$160 = mul i32 %$159, 2146121005
  %$161 = lshr i32 %$160, 15
  %$162 = xor i32 %$161, %$160
  %$163 = mul i32 %$162, -2073254261
  %$164 = lshr i32 %$163, 16
  %$165 = and i32 %$163, 65535
  %$166 = xor i32 %$165, %$164
  %$167 = uitofp i32 %$166 to float
  %$168 = bitcast float %$145 to i32
  %$169 = mul i32 %$168, 1973
  %$170 = xor i32 %$169, 71
  %$171 = lshr i32 %$169, 16
  %$172 = xor i32 %$170, %$171
  %$173 = mul i32 %$172, 2146121005
  %$174 = lshr i32 %$173, 15
  %$175 = xor i32 %$174, %$173
  %$176 = mul i32 %$175, -2073254261
  %$177 = lshr i32 %$176, 16
  %$178 = and i32 %$176, 65535
  %$179 = xor i32 %$178, %$177
  %$180 = uitofp i32 %$179 to float
  %$181 = fsub fast float %$167, %$180
  %$182 = fmul fast float %$181, %$150
  %$183 = fadd fast float %$153, 7.000000e+00
  %$184 = bitcast float %$183 to i32
  %$185 = mul i32 %$184, 1973
  %$186 = xor i32 %$185, 71
  %$187 = lshr i32 %$185, 16
  %$188 = xor i32 %$186, %$187
  %$189 = mul i32 %$188, 2146121005
  %$190 = lshr i32 %$189, 15
  %$191 = xor i32 %$190, %$189
  %$192 = mul i32 %$191, -2073254261
  %$193 = lshr i32 %$192, 16
  %$194 = and i32 %$192, 65535
  %$195 = xor i32 %$194, %$193
  %$196 = uitofp i32 %$195 to float
  %$197 = fadd fast float %$145, 7.000000e+00
  %$198 = bitcast float %$197 to i32
  %$199 = mul i32 %$198, 1973
  %$200 = xor i32 %$199, 71
  %$201 = lshr i32 %$199, 16
  %$202 = xor i32 %$200, %$201
  %$203 = mul i32 %$202, 2146121005
  %$204 = lshr i32 %$203, 15
  %$205 = xor i32 %$204, %$203
  %$206 = mul i32 %$205, -2073254261
  %$207 = lshr i32 %$206, 16
  %$208 = and i32 %$206, 65535
  %$209 = xor i32 %$208, %$207
  %$210 = uitofp i32 %$209 to float
  %$211 = fsub fast float %$196, %$210
  %$212 = fmul fast float %$211, %$150
  %$213 = fadd fast float %$212, %$210
  %$214 = fmul fast float %$213, 0x3EDAAAC560000000
  %$215 = fadd fast float %$214, 0x3FDAAAAAC0000000
  %$216 = fmul fast float %$128, 0x3F56C16C20000000
  %$217 = fadd fast float %$182, %$180
  %$218 = fmul fast float %$217, 0x3EF0001000000000
  %$219 = fadd fast float %$218, %$216
  %$220 = call float @dx.op.unary.f32(i32 22, float %$219)
  %$221 = fsub fast float %$220, %$154
  %$222 = call float @dx.op.unary.f32(i32 22, float %$221)
  %$223 = fdiv fast float %$222, %$215
  %$224 = fsub fast float 1.000000e+00, %$223
  %$225 = call float @dx.op.unary.f32(i32 7, float %$224)
  %$226 = call float @dx.op.unary.f32(i32 23, float %$225)
  %$227 = fmul fast float %$226, 0x3FE3333340000000
  %$228 = call float @dx.op.unary.f32(i32 21, float %$227)
  %$229 = call float @dx.op.binary.f32(i32 35, float 0.000000e+00, float %$228)
  %$230 = fmul fast float %$222, 2.500000e+01
  %$231 = fsub fast float 1.000000e+00, %$230
  %$232 = call float @dx.op.unary.f32(i32 7, float %$231)
  %$233 = call float @dx.op.binary.f32(i32 35, float 0.000000e+00, float %$232)
  %$234 = fadd fast float %$153, 5.000000e+01
  %$235 = bitcast float %$234 to i32
  %$236 = mul i32 %$235, 1973
  %$237 = xor i32 %$236, 71
  %$238 = lshr i32 %$236, 16
  %$239 = xor i32 %$237, %$238
  %$240 = mul i32 %$239, 2146121005
  %$241 = lshr i32 %$240, 15
  %$242 = xor i32 %$241, %$240
  %$243 = mul i32 %$242, -2073254261
  %$244 = lshr i32 %$243, 16
  %$245 = and i32 %$243, 65535
  %$246 = xor i32 %$245, %$244
  %$247 = uitofp i32 %$246 to float
  %$248 = fadd fast float %$145, 5.000000e+01
  %$249 = bitcast float %$248 to i32
  %$250 = mul i32 %$249, 1973
  %$251 = xor i32 %$250, 71
  %$252 = lshr i32 %$250, 16
  %$253 = xor i32 %$251, %$252
  %$254 = mul i32 %$253, 2146121005
  %$255 = lshr i32 %$254, 15
  %$256 = xor i32 %$255, %$254
  %$257 = mul i32 %$256, -2073254261
  %$258 = lshr i32 %$257, 16
  %$259 = and i32 %$257, 65535
  %$260 = xor i32 %$259, %$258
  %$261 = uitofp i32 %$260 to float
  %$262 = fsub fast float %$247, %$261
  %$263 = fmul fast float %$262, %$150
  %$264 = fadd fast float %$153, 5.700000e+01
  %$265 = bitcast float %$264 to i32
  %$266 = mul i32 %$265, 1973
  %$267 = xor i32 %$266, 71
  %$268 = lshr i32 %$266, 16
  %$269 = xor i32 %$267, %$268
  %$270 = mul i32 %$269, 2146121005
  %$271 = lshr i32 %$270, 15
  %$272 = xor i32 %$271, %$270
  %$273 = mul i32 %$272, -2073254261
  %$274 = lshr i32 %$273, 16
  %$275 = and i32 %$273, 65535
  %$276 = xor i32 %$275, %$274
  %$277 = uitofp i32 %$276 to float
  %$278 = fadd fast float %$145, 5.700000e+01
  %$279 = bitcast float %$278 to i32
  %$280 = mul i32 %$279, 1973
  %$281 = xor i32 %$280, 71
  %$282 = lshr i32 %$280, 16
  %$283 = xor i32 %$281, %$282
  %$284 = mul i32 %$283, 2146121005
  %$285 = lshr i32 %$284, 15
  %$286 = xor i32 %$285, %$284
  %$287 = mul i32 %$286, -2073254261
  %$288 = lshr i32 %$287, 16
  %$289 = and i32 %$287, 65535
  %$290 = xor i32 %$289, %$288
  %$291 = uitofp i32 %$290 to float
  %$292 = fsub fast float %$277, %$291
  %$293 = fmul fast float %$292, %$150
  %$294 = fadd fast float %$293, %$291
  %$295 = fmul fast float %$294, 0x3EDAAAC560000000
  %$296 = fadd fast float %$295, 0x3FDAAAAAC0000000
  %$297 = fadd fast float %$263, %$261
  %$298 = fmul fast float %$297, 0x3EF0001000000000
  %$299 = fadd fast float %$298, %$216
  %$300 = call float @dx.op.unary.f32(i32 22, float %$299)
  %$301 = fsub fast float %$300, %$154
  %$302 = call float @dx.op.unary.f32(i32 22, float %$301)
  %$303 = fdiv fast float %$302, %$296
  %$304 = fsub fast float 1.000000e+00, %$303
  %$305 = call float @dx.op.unary.f32(i32 7, float %$304)
  %$306 = call float @dx.op.unary.f32(i32 23, float %$305)
  %$307 = fmul fast float %$306, 0x3FE3333340000000
  %$308 = call float @dx.op.unary.f32(i32 21, float %$307)
  %$309 = call float @dx.op.binary.f32(i32 35, float %$229, float %$308)
  %$310 = fmul fast float %$302, 2.500000e+01
  %$311 = fsub fast float 1.000000e+00, %$310
  %$312 = call float @dx.op.unary.f32(i32 7, float %$311)
  %$313 = call float @dx.op.binary.f32(i32 35, float %$233, float %$312)
  %$314 = fadd fast float %$153, 1.000000e+02
  %$315 = bitcast float %$314 to i32
  %$316 = mul i32 %$315, 1973
  %$317 = xor i32 %$316, 71
  %$318 = lshr i32 %$316, 16
  %$319 = xor i32 %$317, %$318
  %$320 = mul i32 %$319, 2146121005
  %$321 = lshr i32 %$320, 15
  %$322 = xor i32 %$321, %$320
  %$323 = mul i32 %$322, -2073254261
  %$324 = lshr i32 %$323, 16
  %$325 = and i32 %$323, 65535
  %$326 = xor i32 %$325, %$324
  %$327 = uitofp i32 %$326 to float
  %$328 = fadd fast float %$145, 1.000000e+02
  %$329 = bitcast float %$328 to i32
  %$330 = mul i32 %$329, 1973
  %$331 = xor i32 %$330, 71
  %$332 = lshr i32 %$330, 16
  %$333 = xor i32 %$331, %$332
  %$334 = mul i32 %$333, 2146121005
  %$335 = lshr i32 %$334, 15
  %$336 = xor i32 %$335, %$334
  %$337 = mul i32 %$336, -2073254261
  %$338 = lshr i32 %$337, 16
  %$339 = and i32 %$337, 65535
  %$340 = xor i32 %$339, %$338
  %$341 = uitofp i32 %$340 to float
  %$342 = fsub fast float %$327, %$341
  %$343 = fmul fast float %$342, %$150
  %$344 = fadd fast float %$153, 1.070000e+02
  %$345 = bitcast float %$344 to i32
  %$346 = mul i32 %$345, 1973
  %$347 = xor i32 %$346, 71
  %$348 = lshr i32 %$346, 16
  %$349 = xor i32 %$347, %$348
  %$350 = mul i32 %$349, 2146121005
  %$351 = lshr i32 %$350, 15
  %$352 = xor i32 %$351, %$350
  %$353 = mul i32 %$352, -2073254261
  %$354 = lshr i32 %$353, 16
  %$355 = and i32 %$353, 65535
  %$356 = xor i32 %$355, %$354
  %$357 = uitofp i32 %$356 to float
  %$358 = fadd fast float %$145, 1.070000e+02
  %$359 = bitcast float %$358 to i32
  %$360 = mul i32 %$359, 1973
  %$361 = xor i32 %$360, 71
  %$362 = lshr i32 %$360, 16
  %$363 = xor i32 %$361, %$362
  %$364 = mul i32 %$363, 2146121005
  %$365 = lshr i32 %$364, 15
  %$366 = xor i32 %$365, %$364
  %$367 = mul i32 %$366, -2073254261
  %$368 = lshr i32 %$367, 16
  %$369 = and i32 %$367, 65535
  %$370 = xor i32 %$369, %$368
  %$371 = uitofp i32 %$370 to float
  %$372 = fsub fast float %$357, %$371
  %$373 = fmul fast float %$372, %$150
  %$374 = fadd fast float %$373, %$371
  %$375 = fmul fast float %$374, 0x3EDAAAC560000000
  %$376 = fadd fast float %$375, 0x3FDAAAAAC0000000
  %$377 = fadd fast float %$343, %$341
  %$378 = fmul fast float %$377, 0x3EF0001000000000
  %$379 = fadd fast float %$378, %$216
  %$380 = call float @dx.op.unary.f32(i32 22, float %$379)
  %$381 = fsub fast float %$380, %$154
  %$382 = call float @dx.op.unary.f32(i32 22, float %$381)
  %$383 = fdiv fast float %$382, %$376
  %$384 = fsub fast float 1.000000e+00, %$383
  %$385 = call float @dx.op.unary.f32(i32 7, float %$384)
  %$386 = call float @dx.op.unary.f32(i32 23, float %$385)
  %$387 = fmul fast float %$386, 0x3FE3333340000000
  %$388 = call float @dx.op.unary.f32(i32 21, float %$387)
  %$389 = call float @dx.op.binary.f32(i32 35, float %$309, float %$388)
  %$390 = fmul fast float %$382, 2.500000e+01
  %$391 = fsub fast float 1.000000e+00, %$390
  %$392 = call float @dx.op.unary.f32(i32 7, float %$391)
  %$393 = call float @dx.op.binary.f32(i32 35, float %$313, float %$392)
  %$394 = fadd fast float %$153, 1.500000e+02
  %$395 = bitcast float %$394 to i32
  %$396 = mul i32 %$395, 1973
  %$397 = xor i32 %$396, 71
  %$398 = lshr i32 %$396, 16
  %$399 = xor i32 %$397, %$398
  %$400 = mul i32 %$399, 2146121005
  %$401 = lshr i32 %$400, 15
  %$402 = xor i32 %$401, %$400
  %$403 = mul i32 %$402, -2073254261
  %$404 = lshr i32 %$403, 16
  %$405 = and i32 %$403, 65535
  %$406 = xor i32 %$405, %$404
  %$407 = uitofp i32 %$406 to float
  %$408 = fadd fast float %$145, 1.500000e+02
  %$409 = bitcast float %$408 to i32
  %$410 = mul i32 %$409, 1973
  %$411 = xor i32 %$410, 71
  %$412 = lshr i32 %$410, 16
  %$413 = xor i32 %$411, %$412
  %$414 = mul i32 %$413, 2146121005
  %$415 = lshr i32 %$414, 15
  %$416 = xor i32 %$415, %$414
  %$417 = mul i32 %$416, -2073254261
  %$418 = lshr i32 %$417, 16
  %$419 = and i32 %$417, 65535
  %$420 = xor i32 %$419, %$418
  %$421 = uitofp i32 %$420 to float
  %$422 = fsub fast float %$407, %$421
  %$423 = fmul fast float %$422, %$150
  %$424 = fadd fast float %$153, 1.570000e+02
  %$425 = bitcast float %$424 to i32
  %$426 = mul i32 %$425, 1973
  %$427 = xor i32 %$426, 71
  %$428 = lshr i32 %$426, 16
  %$429 = xor i32 %$427, %$428
  %$430 = mul i32 %$429, 2146121005
  %$431 = lshr i32 %$430, 15
  %$432 = xor i32 %$431, %$430
  %$433 = mul i32 %$432, -2073254261
  %$434 = lshr i32 %$433, 16
  %$435 = and i32 %$433, 65535
  %$436 = xor i32 %$435, %$434
  %$437 = uitofp i32 %$436 to float
  %$438 = fadd fast float %$145, 1.570000e+02
  %$439 = bitcast float %$438 to i32
  %$440 = mul i32 %$439, 1973
  %$441 = xor i32 %$440, 71
  %$442 = lshr i32 %$440, 16
  %$443 = xor i32 %$441, %$442
  %$444 = mul i32 %$443, 2146121005
  %$445 = lshr i32 %$444, 15
  %$446 = xor i32 %$445, %$444
  %$447 = mul i32 %$446, -2073254261
  %$448 = lshr i32 %$447, 16
  %$449 = and i32 %$447, 65535
  %$450 = xor i32 %$449, %$448
  %$451 = uitofp i32 %$450 to float
  %$452 = fsub fast float %$437, %$451
  %$453 = fmul fast float %$452, %$150
  %$454 = fadd fast float %$453, %$451
  %$455 = fmul fast float %$454, 0x3EDAAAC560000000
  %$456 = fadd fast float %$455, 0x3FDAAAAAC0000000
  %$457 = fadd fast float %$423, %$421
  %$458 = fmul fast float %$457, 0x3EF0001000000000
  %$459 = fadd fast float %$458, %$216
  %$460 = call float @dx.op.unary.f32(i32 22, float %$459)
  %$461 = fsub fast float %$460, %$154
  %$462 = call float @dx.op.unary.f32(i32 22, float %$461)
  %$463 = fdiv fast float %$462, %$456
  %$464 = fsub fast float 1.000000e+00, %$463
  %$465 = call float @dx.op.unary.f32(i32 7, float %$464)
  %$466 = call float @dx.op.unary.f32(i32 23, float %$465)
  %$467 = fmul fast float %$466, 0x3FE3333340000000
  %$468 = call float @dx.op.unary.f32(i32 21, float %$467)
  %$469 = call float @dx.op.binary.f32(i32 35, float %$389, float %$468)
  %$470 = fmul fast float %$462, 2.500000e+01
  %$471 = fsub fast float 1.000000e+00, %$470
  %$472 = call float @dx.op.unary.f32(i32 7, float %$471)
  %$473 = call float @dx.op.binary.f32(i32 35, float %$393, float %$472)
  %$474 = fsub fast float -0.000000e+00, %$221
  %$475 = call float @dx.op.unary.f32(i32 22, float %$474)
  %$476 = fdiv fast float %$475, %$215
  %$477 = fsub fast float 1.000000e+00, %$476
  %$478 = call float @dx.op.unary.f32(i32 7, float %$477)
  %$479 = call float @dx.op.unary.f32(i32 23, float %$478)
  %$480 = fmul fast float %$479, 0x3FE3333340000000
  %$481 = call float @dx.op.unary.f32(i32 21, float %$480)
  %$482 = call float @dx.op.binary.f32(i32 35, float 0.000000e+00, float %$481)
  %$483 = fmul fast float %$475, 2.500000e+01
  %$484 = fsub fast float 1.000000e+00, %$483
  %$485 = call float @dx.op.unary.f32(i32 7, float %$484)
  %$486 = call float @dx.op.binary.f32(i32 35, float 0.000000e+00, float %$485)
  %$487 = fsub fast float -0.000000e+00, %$301
  %$488 = call float @dx.op.unary.f32(i32 22, float %$487)
  %$489 = fdiv fast float %$488, %$296
  %$490 = fsub fast float 1.000000e+00, %$489
  %$491 = call float @dx.op.unary.f32(i32 7, float %$490)
  %$492 = call float @dx.op.unary.f32(i32 23, float %$491)
  %$493 = fmul fast float %$492, 0x3FE3333340000000
  %$494 = call float @dx.op.unary.f32(i32 21, float %$493)
  %$495 = call float @dx.op.binary.f32(i32 35, float %$482, float %$494)
  %$496 = fmul fast float %$488, 2.500000e+01
  %$497 = fsub fast float 1.000000e+00, %$496
  %$498 = call float @dx.op.unary.f32(i32 7, float %$497)
  %$499 = call float @dx.op.binary.f32(i32 35, float %$486, float %$498)
  %$500 = fsub fast float -0.000000e+00, %$381
  %$501 = call float @dx.op.unary.f32(i32 22, float %$500)
  %$502 = fdiv fast float %$501, %$376
  %$503 = fsub fast float 1.000000e+00, %$502
  %$504 = call float @dx.op.unary.f32(i32 7, float %$503)
  %$505 = call float @dx.op.unary.f32(i32 23, float %$504)
  %$506 = fmul fast float %$505, 0x3FE3333340000000
  %$507 = call float @dx.op.unary.f32(i32 21, float %$506)
  %$508 = call float @dx.op.binary.f32(i32 35, float %$495, float %$507)
  %$509 = fmul fast float %$501, 2.500000e+01
  %$510 = fsub fast float 1.000000e+00, %$509
  %$511 = call float @dx.op.unary.f32(i32 7, float %$510)
  %$512 = call float @dx.op.binary.f32(i32 35, float %$499, float %$511)
  %$513 = fsub fast float -0.000000e+00, %$461
  %$514 = call float @dx.op.unary.f32(i32 22, float %$513)
  %$515 = fdiv fast float %$514, %$456
  %$516 = fsub fast float 1.000000e+00, %$515
  %$517 = call float @dx.op.unary.f32(i32 7, float %$516)
  %$518 = call float @dx.op.unary.f32(i32 23, float %$517)
  %$519 = fmul fast float %$518, 0x3FE3333340000000
  %$520 = call float @dx.op.unary.f32(i32 21, float %$519)
  %$521 = call float @dx.op.binary.f32(i32 35, float %$508, float %$520)
  %$522 = fmul fast float %$514, 2.500000e+01
  %$523 = fsub fast float 1.000000e+00, %$522
  %$524 = call float @dx.op.unary.f32(i32 7, float %$523)
  %$525 = call float @dx.op.binary.f32(i32 35, float %$512, float %$524)
  %$526 = fmul fast float %$141, 2.000000e+00
  %$527 = fadd fast float %$526, 5.000000e-01
  %$528 = call float @dx.op.unary.f32(i32 7, float %$527)
  %$529 = fsub fast float %$469, %$521
  %$530 = fsub fast float %$473, %$525
  %$531 = fmul fast float %$528, %$529
  %$532 = fmul fast float %$528, %$530
  %$533 = fadd fast float %$531, %$521
  %$534 = fadd fast float %$532, %$525
  %$535 = fmul fast float %$533, 0x3FED70A3E0000000
  %$536 = fadd fast float %$535, 0x3FB47AE140000000
  %$537 = fmul fast float %$534, 0x3FE99999A0000000
  %$538 = fadd fast float %$537, 1.000000e+00
  %$539 = fmul fast float %$536, %$538
  %$540 = fadd fast float %$536, 0.000000e+00
  %$541 = fadd fast float %$539, 0.000000e+00

;;; block 54
  %$542 = fmul fast float <1>, %$540

;;; block 55
  <1> = fcmp fast ogt float %$542, 0.000000e+00

;;; block 56
  %$543 = fadd fast float <1>, -5.000000e-01
  %$544 = fmul fast float %$543, %$541
  %$545 = fadd fast float %$544, 5.000000e-01

;;; block 57
  %$546 = fadd fast float <1>, -5.000000e-01
  %$547 = fmul fast float %$546, %$541
  %$548 = fadd fast float %$547, 5.000000e-01

;;; block 58
  <1> = fmul fast float %$545, 2.000000e+00

;;; block 59
  <1> = fmul fast float %$548, 2.000000e+00

;;; block 60
  <1> = fadd fast float %$542, -1.000000e+00

;;; block 61
  %$549 = fcmp fast ogt float %$125, 1.000000e+09

;;; block 62
  <1> = select i1 %$549, float 0.000000e+00, float <2>

;;; block 63
  %$550 = fmul fast float <1>, 1.024000e+03
  %$551 = fsub fast float %$550, 5.000000e-01
  %$552 = call float @dx.op.unary.f32(i32 22, float %$551)
  %$553 = fsub fast float %$551, %$552
  %$554 = fmul fast float %$552, %$552
  %$555 = fmul fast float %$554, %$552
  %$556 = fsub fast float 1.000000e+00, %$552
  %$557 = fmul fast float %$556, %$556
  %$558 = fmul fast float %$557, %$556
  %$559 = fmul fast float %$558, 0x3FC5555560000000
  %$560 = fmul fast float %$555, 0x3FC5555560000000
  %$561 = fmul fast float %$555, 5.000000e-01
  %$562 = fsub fast float %$561, %$554
  %$563 = fadd fast float %$562, 0x3FE5555560000000
  %$564 = fadd fast float %$559, %$563
  %$565 = fadd fast float %$564, %$560
  %$566 = fsub fast float 1.000000e+00, %$565
  %$567 = fadd fast float %$566, %$560
  %$568 = fdiv fast float %$563, %$564
  %$569 = fdiv fast float %$560, %$567
  %$570 = fadd fast float %$553, %$568
  %$571 = fadd fast float %$553, %$569
  %$572 = fadd fast float %$570, -5.000000e-01
  %$573 = fadd fast float %$571, 1.500000e+00
  %$574 = fmul fast float %$572, 9.765625e-04
  %$575 = fmul fast float %$573, 9.765625e-04
  %$576 = fmul fast float <2>, 1.024000e+03
  %$577 = fsub fast float %$576, 5.000000e-01
  %$578 = call float @dx.op.unary.f32(i32 22, float %$577)
  %$579 = fsub fast float %$577, %$578
  %$580 = fmul fast float %$578, %$578
  %$581 = fmul fast float %$580, %$578
  %$582 = fsub fast float 1.000000e+00, %$578
  %$583 = fmul fast float %$582, %$582
  %$584 = fmul fast float %$583, %$582
  %$585 = fmul fast float %$584, 0x3FC5555560000000
  %$586 = fmul fast float %$581, 0x3FC5555560000000
  %$587 = fmul fast float %$581, 5.000000e-01
  %$588 = fsub fast float %$587, %$580
  %$589 = fadd fast float %$588, 0x3FE5555560000000
  %$590 = fadd fast float %$585, %$589
  %$591 = fadd fast float %$590, %$586
  %$592 = fsub fast float 1.000000e+00, %$591
  %$593 = fadd fast float %$592, %$586
  %$594 = fdiv fast float %$589, %$590
  %$595 = fdiv fast float %$586, %$593
  %$596 = fadd fast float %$579, %$594
  %$597 = fadd fast float %$579, %$595
  %$598 = fadd fast float %$596, -5.000000e-01
  %$599 = fadd fast float %$597, 1.500000e+00
  %$600 = fmul fast float %$598, 9.765625e-04
  %$601 = fmul fast float %$599, 9.765625e-04
  %$602 = fadd fast float %$574, 9.765625e-04
  %$603 = fadd fast float %$575, 9.765625e-04
  %$604 = fadd fast float %$600, 9.765625e-04
  %$605 = fadd fast float %$601, 9.765625e-04
  %$606 = call %dx.types.ResRet.f32 @dx.op.sampleLevel.f32(i32 62, %dx.types.Handle <3>, %dx.types.Handle <4>, float %$574, float %$600, float undef, float undef, i32 0, i32 0, i32 undef, float 0.000000e+00)
  %$607 = call %dx.types.ResRet.f32 @dx.op.sampleLevel.f32(i32 62, %dx.types.Handle <3>, %dx.types.Handle <4>, float %$575, float %$600, float undef, float undef, i32 0, i32 0, i32 undef, float 0.000000e+00)
  %$608 = call %dx.types.ResRet.f32 @dx.op.sampleLevel.f32(i32 62, %dx.types.Handle <3>, %dx.types.Handle <4>, float %$574, float %$601, float undef, float undef, i32 0, i32 0, i32 undef, float 0.000000e+00)
  %$609 = call %dx.types.ResRet.f32 @dx.op.sampleLevel.f32(i32 62, %dx.types.Handle <3>, %dx.types.Handle <4>, float %$575, float %$601, float undef, float undef, i32 0, i32 0, i32 undef, float 0.000000e+00)
  %$610 = extractvalue %dx.types.ResRet.f32 %$606, 3
  %$611 = extractvalue %dx.types.ResRet.f32 %$607, 3
  %$612 = extractvalue %dx.types.ResRet.f32 %$608, 3
  %$613 = extractvalue %dx.types.ResRet.f32 %$609, 3
  %$614 = fmul fast float %$610, %$564
  %$615 = fmul fast float %$611, %$567
  %$616 = fadd fast float %$614, %$615
  %$617 = fmul fast float %$612, %$564
  %$618 = fmul fast float %$613, %$567
  %$619 = fadd fast float %$617, %$618
  %$620 = fmul fast float %$616, %$590
  %$621 = fmul fast float %$619, %$593
  %$622 = fadd fast float %$620, %$621
  %$623 = call %dx.types.ResRet.f32 @dx.op.sampleLevel.f32(i32 62, %dx.types.Handle <3>, %dx.types.Handle <4>, float %$602, float %$600, float undef, float undef, i32 0, i32 0, i32 undef, float 0.000000e+00)
  %$624 = call %dx.types.ResRet.f32 @dx.op.sampleLevel.f32(i32 62, %dx.types.Handle <3>, %dx.types.Handle <4>, float %$603, float %$600, float undef, float undef, i32 0, i32 0, i32 undef, float 0.000000e+00)
  %$625 = call %dx.types.ResRet.f32 @dx.op.sampleLevel.f32(i32 62, %dx.types.Handle <3>, %dx.types.Handle <4>, float %$602, float %$601, float undef, float undef, i32 0, i32 0, i32 undef, float 0.000000e+00)
  %$626 = call %dx.types.ResRet.f32 @dx.op.sampleLevel.f32(i32 62, %dx.types.Handle <3>, %dx.types.Handle <4>, float %$603, float %$601, float undef, float undef, i32 0, i32 0, i32 undef, float 0.000000e+00)
  %$627 = extractvalue %dx.types.ResRet.f32 %$623, 3
  %$628 = extractvalue %dx.types.ResRet.f32 %$624, 3
  %$629 = extractvalue %dx.types.ResRet.f32 %$625, 3
  %$630 = extractvalue %dx.types.ResRet.f32 %$626, 3
  %$631 = fmul fast float %$627, %$564
  %$632 = fmul fast float %$628, %$567
  %$633 = fadd fast float %$631, %$632
  %$634 = fmul fast float %$629, %$564
  %$635 = fmul fast float %$630, %$567
  %$636 = fadd fast float %$634, %$635
  %$637 = fmul fast float %$633, %$590
  %$638 = fmul fast float %$636, %$593
  %$639 = fadd fast float %$637, %$638
  %$640 = call %dx.types.ResRet.f32 @dx.op.sampleLevel.f32(i32 62, %dx.types.Handle <3>, %dx.types.Handle <4>, float %$574, float %$604, float undef, float undef, i32 0, i32 0, i32 undef, float 0.000000e+00)
  %$641 = call %dx.types.ResRet.f32 @dx.op.sampleLevel.f32(i32 62, %dx.types.Handle <3>, %dx.types.Handle <4>, float %$575, float %$604, float undef, float undef, i32 0, i32 0, i32 undef, float 0.000000e+00)
  %$642 = call %dx.types.ResRet.f32 @dx.op.sampleLevel.f32(i32 62, %dx.types.Handle <3>, %dx.types.Handle <4>, float %$574, float %$605, float undef, float undef, i32 0, i32 0, i32 undef, float 0.000000e+00)
  %$643 = call %dx.types.ResRet.f32 @dx.op.sampleLevel.f32(i32 62, %dx.types.Handle <3>, %dx.types.Handle <4>, float %$575, float %$605, float undef, float undef, i32 0, i32 0, i32 undef, float 0.000000e+00)
  %$644 = extractvalue %dx.types.ResRet.f32 %$640, 3
  %$645 = extractvalue %dx.types.ResRet.f32 %$641, 3
  %$646 = extractvalue %dx.types.ResRet.f32 %$642, 3
  %$647 = extractvalue %dx.types.ResRet.f32 %$643, 3
  %$648 = fmul fast float %$644, %$564
  %$649 = fmul fast float %$645, %$567
  %$650 = fadd fast float %$648, %$649
  %$651 = fmul fast float %$646, %$564
  %$652 = fmul fast float %$647, %$567
  %$653 = fadd fast float %$651, %$652
  %$654 = fmul fast float %$650, %$590
  %$655 = fmul fast float %$653, %$593
  %$656 = fadd fast float %$654, %$655
  %$657 = fadd fast float %$622, 0.000000e+00
  %$658 = fsub fast float %$622, %$639
  %$659 = fsub fast float %$656, %$622
  %$660 = fmul fast float %$657, 4.000000e+00
  %$661 = fsub fast float 1.000000e+00, %$660
  %$662 = call float @dx.op.unary.f32(i32 7, float %$661)
  %$663 = fmul fast float %$662, 7.500000e-01
  %$664 = fadd fast float %$663, 2.500000e-01
  %$665 = fmul fast float %$658, %$664
  %$666 = fmul fast float %$659, %$664
  %$667 = fmul fast float %$665, 0x40099999A0000000
  %$668 = fmul fast float %$666, 0x40099999A0000000
  %$669 = call float @dx.op.binary.f32(i32 35, float %$667, float 0xBFE3333340000000)
  %$670 = call float @dx.op.binary.f32(i32 36, float %$669, float 0x3FE3333340000000)
  %$671 = call float @dx.op.binary.f32(i32 35, float %$668, float 0xBFE3333340000000)
  %$672 = call float @dx.op.binary.f32(i32 36, float %$671, float 0x3FE3333340000000)
  %$673 = fadd fast float <5>, %$670
  %$674 = fadd fast float <6>, %$672

;;; block 64
  <1> = call float @dx.op.dot3.f32(i32 55, float %$673, float %$674, float <2>, float %$673, float %$674, float <2>)

;;; block 65
  <1> = fmul fast float <2>, %$673

;;; block 66
  <1> = fmul fast float <2>, %$674

;;; block 67
  %$675 = fmul fast float <1>, 4.000000e+00
  %$676 = fsub fast float 1.000000e+00, %$675
  %$677 = call float @dx.op.unary.f32(i32 7, float %$676)
  %$678 = fmul fast float <2>, 2.000000e+00
  %$679 = fadd fast float %$678, -1.000000e+00
  %$680 = call float @dx.op.unary.f32(i32 7, float %$679)
  %$681 = fsub fast float 1.000000e+00, %$680
  %$682 = fcmp fast oge float <2>, 0x3FDCCCCCC0000000
  %$683 = select i1 %$682, float %$681, float %$677
  %$684 = fmul fast float %$683, 0x3FD1EB8520000000
  %$685 = fadd fast float %$684, 0x3FB1EB8520000000
  %$686 = call float @dx.op.unary.f32(i32 24, float <1>)
  %$687 = call float @dx.op.unary.f32(i32 24, float %$686)
  %$688 = fsub fast float %$687, <1>
  %$689 = fmul fast float %$688, %$677
  %$690 = fadd fast float %$689, <1>
  %$691 = fmul fast float %$677, 0x3FD6666660000000
  %$692 = fadd fast float %$691, 1.000000e+00
  %$693 = fmul fast float %$690, %$692
  %$694 = fmul fast float %$693, 0x3FF99999A0000000
  %$695 = call float @dx.op.unary.f32(i32 7, float %$694)
  %$696 = fmul fast float %$683, 0x3FE3333340000000
  %$697 = fmul fast float %$677, 0x3FC147AE20000000
  %$698 = fadd fast float %$697, 0x3FB0A3D700000000
  %$699 = fsub fast float 0x3FB1EB8520000000, %$698
  %$700 = fmul fast float %$699, %$696
  %$701 = fadd fast float %$698, %$700
  %$702 = fmul fast float %$677, 0x3F6B089A00000000
  %$703 = fadd fast float %$702, 0x3F53A92A40000000
  %$704 = fsub fast float 0x3F589374C0000000, %$703
  %$705 = fmul fast float %$704, %$696
  %$706 = fadd fast float %$703, %$705
  %$707 = fmul fast float %$677, 0x3F76872B00000000
  %$708 = fadd fast float %$707, 0x3F647AE140000000
  %$709 = fsub fast float 0x3F647AE140000000, %$708
  %$710 = fmul fast float %$709, %$696
  %$711 = fadd fast float %$708, %$710

;;; block 68
  <1> = fsub fast float %$701, <2>

;;; block 69
  <1> = fmul fast float %$695, <2>

;;; block 70
  %$712 = fsub fast float %$685, <1>

;;; block 71
  <1> = fmul fast float %$712, <2>

;;; block 72
!dx.valver = !{!$713}

;;; block 73
!$713 = !{i32 1, i32 8}

;;; block 74
<1> = !{i32 8, %"class.StructuredBuffer<GenericClusterWWE>"* undef, !"", i32 1, i32 6, i32 1, i32 12, i32 0, !$713}
