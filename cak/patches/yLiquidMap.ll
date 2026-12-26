; The mod's own code in yLiquidMap.ysh, as DXIL text. See docs/03-game-shaders.md for what it does.
; <1> <2> ... = values of the game's shader (listed per shader in yLiquidMap.json), %$1 = our own.

;;; block 0
  %$1 = call %dx.types.ResRet.f32 @dx.op.sample.f32(i32 60, %dx.types.Handle <1>, %dx.types.Handle <2>, float <3>, float <4>, float <5>, float undef, i32 0, i32 0, i32 undef, float undef)

;;; block 1
  <1> = extractvalue %dx.types.ResRet.f32 %$1, 0

;;; block 2
  %$2 = fmul fast float <1>, <1>
  %$3 = fmul fast float <2>, <2>
  %$4 = fsub fast float <1>, %$2
  %$5 = fsub fast float <2>, %$3
  %$6 = fmul fast float %$4, %$5
  %$7 = fmul fast float %$6, 1.600000e+01
  %$8 = call float @dx.op.unary.f32(i32 83, float <1>)
  %$9 = fmul fast float %$8, 1.600000e+01
  %$10 = call float @dx.op.unary.f32(i32 7, float %$9)
  %$11 = fmul fast float <3>, %$7
  %$12 = fsub fast float %$11, <3>
  %$13 = fmul fast float %$12, %$10
  %$14 = fadd fast float <3>, %$13

;;; block 3
  call void @dx.op.storeOutput.f32(i32 5, i32 0, i32 0, i8 3, float %$14)

;;; block 4
declare float @dx.op.unary.f32(i32, float) #0

;;; block 5
declare %dx.types.ResRet.f32 @dx.op.sample.f32(i32, %dx.types.Handle, %dx.types.Handle, float, float, float, float, i32, i32, i32, float) #2

;;; block 6
!dx.valver = !{!$15}

;;; block 7
!$15 = !{i32 1, i32 8}
