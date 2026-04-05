#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>

constexpr uint8_t kSdaPin = 21;
constexpr uint8_t kSclPin = 22;
constexpr uint8_t kPrimaryDisplayAddress = 0x3C;
constexpr uint8_t kSecondaryDisplayAddress = 0x3D;
constexpr uint8_t kDisplayWidth = 128;
constexpr uint8_t kDisplayHeight = 64;
constexpr uint8_t kEyeRoundHeight = 20;
constexpr uint8_t kEyeSquintHeight = 10;
constexpr uint8_t kEyeVerticalPillHeight = 32;
constexpr uint8_t kEyeMinWidth = 20;
constexpr uint8_t kEyeMaxWidth = 36;
constexpr uint8_t kLeftEyeX = kDisplayWidth / 4;
constexpr uint8_t kRightEyeX = (kDisplayWidth * 3) / 4;
constexpr uint8_t kEyeY = 28;
constexpr uint8_t kEyeMorphLiftPx = 4;
constexpr uint8_t kMouthWidth = 40;
constexpr uint8_t kMouthHeight = 8;
constexpr uint8_t kMouthX = kDisplayWidth / 2;
constexpr uint8_t kMouthY = 56;
constexpr uint8_t kCatEyeSharpSize = 8;
constexpr uint8_t kCatEyeSoftSize = 10;
constexpr uint8_t kCatEyeInsetPx = 3;
constexpr uint8_t kCatMouthWidth = 48;
constexpr uint8_t kCatMouthHeight = 16;
constexpr uint8_t kCatMouthLiftPx = 2;
constexpr uint8_t kCatMouthStrokeThickness = 3;
constexpr uint8_t kCatBrowHalfWidth = 5;
constexpr uint8_t kCatBrowLiftPx = 10;
constexpr uint8_t kCatBrowOuterRaisePx = 2;
constexpr uint8_t kCatBrowStrokeRadius = 1;
constexpr uint8_t kCaretMouthLiftPx = 3;
constexpr uint8_t kCaretEyeWidth = 20;
constexpr uint8_t kCaretEyeHeight = 12;
constexpr uint8_t kCaretEyeInsetPx = 4;
constexpr uint8_t kCaretSegmentRadius = 3;
constexpr uint8_t kLookMaxOffsetPx = 10;
constexpr uint8_t kLookOvershootPx = 2;
constexpr unsigned long kFrameIntervalMs = 33;
constexpr unsigned long kIdleCaretIdleHoldMs = 1200;
constexpr unsigned long kIdleCaretTransitionInMs = 260;
constexpr unsigned long kIdleCaretCaretHoldMs = 700;
constexpr unsigned long kIdleCaretTransitionOutMs = 260;
constexpr unsigned long kIdleCaretCycleMs =
    kIdleCaretIdleHoldMs + kIdleCaretTransitionInMs + kIdleCaretCaretHoldMs +
    kIdleCaretTransitionOutMs;
constexpr unsigned long kIdleCatIdleHoldMs = 1200;
constexpr unsigned long kIdleCatTransitionInMs = 260;
constexpr unsigned long kIdleCatHoldMs = 700;
constexpr unsigned long kIdleCatTransitionOutMs = 260;
constexpr unsigned long kIdleCatCycleMs =
    kIdleCatIdleHoldMs + kIdleCatTransitionInMs + kIdleCatHoldMs +
    kIdleCatTransitionOutMs;
constexpr unsigned long kCatModeIdleHoldMs = 1100;
constexpr unsigned long kCatModeMorphToSoftMs = 280;
constexpr unsigned long kCatModeSoftHoldMs = 900;
constexpr unsigned long kCatModeMorphToSharpMs = 260;
constexpr unsigned long kCatModeSharpHoldMs = 850;
constexpr unsigned long kCatModeMorphToIdleMs = 340;
constexpr unsigned long kCatModeCycleMs =
    kCatModeIdleHoldMs + kCatModeMorphToSoftMs + kCatModeSoftHoldMs +
    kCatModeMorphToSharpMs + kCatModeSharpHoldMs + kCatModeMorphToIdleMs;
constexpr unsigned long kAttentionIdleHoldMs = 1000;
constexpr unsigned long kAttentionMorphInMs = 180;
constexpr unsigned long kAttentionAlertHoldMs = 120;
constexpr unsigned long kAttentionLookLeftMs = 200;
constexpr unsigned long kAttentionLeftHoldMs = 240;
constexpr unsigned long kAttentionLookRightMs = 320;
constexpr unsigned long kAttentionRightHoldMs = 240;
constexpr unsigned long kAttentionLookCenterMs = 220;
constexpr unsigned long kAttentionCenterHoldMs = 140;
constexpr unsigned long kAttentionMorphOutMs = 220;
constexpr unsigned long kAttentionRelaxHoldMs = 900;
constexpr unsigned long kAttentionCycleMs =
    kAttentionIdleHoldMs + kAttentionMorphInMs + kAttentionAlertHoldMs +
    kAttentionLookLeftMs + kAttentionLeftHoldMs + kAttentionLookRightMs +
    kAttentionRightHoldMs + kAttentionLookCenterMs + kAttentionCenterHoldMs +
    kAttentionMorphOutMs + kAttentionRelaxHoldMs;
constexpr unsigned long kLookAroundPeriodMs = 2600;
constexpr unsigned long kVerticalMorphPeriodMs = 1800;
constexpr unsigned long kWinkOpenTimeMs = 2400;
constexpr unsigned long kWinkCloseTimeMs = 160;
constexpr unsigned long kWinkClosedHoldTimeMs = 180;
constexpr unsigned long kWinkOpenBackTimeMs = 180;
constexpr unsigned long kWinkCycleMs = kWinkOpenTimeMs + kWinkCloseTimeMs +
                                        kWinkClosedHoldTimeMs +
                                        kWinkOpenBackTimeMs;

enum class AnimationMode {
  kAttentionSequence,
  kCatFace,
  kCatModeLoop,
  kCaretFace,
  kIdleCatLoop,
  kIdleCaretLoop,
  kLookAround,
  kWtfText,
  kWink,
  kVerticalMorph,
};

enum class CatEyeMode {
  kSharp,
  kSoft,
};

constexpr AnimationMode kActiveAnimation = AnimationMode::kCatModeLoop;
constexpr CatEyeMode kActiveCatEyeMode = CatEyeMode::kSoft;

enum class EyeRenderStyle {
  kDisc,
  kRoundedBox,
  kCaret,
};

enum class MouthRenderStyle {
  kRoundedBox,
  kCat,
};

struct EyeState {
  uint8_t centerX;
  uint8_t centerY;
  uint8_t width;
  uint8_t height;
  EyeRenderStyle style;
};

struct MouthState {
  uint8_t centerX;
  uint8_t centerY;
  uint8_t width;
  uint8_t height;
  MouthRenderStyle style;
};

struct BrowState {
  uint8_t startX;
  uint8_t startY;
  uint8_t endX;
  uint8_t endY;
  uint8_t strokeRadius;
};

struct FaceFrame {
  EyeState leftEye;
  EyeState rightEye;
  MouthState mouth;
  BrowState leftBrow;
  BrowState rightBrow;
};

U8G2_SSD1309_128X64_NONAME0_F_HW_I2C display(U8G2_R0, U8X8_PIN_NONE);

bool gDisplayReady = false;
unsigned long gLastFrameMs = 0;
uint8_t gDisplayAddress = kPrimaryDisplayAddress;

bool isI2CDevicePresent(uint8_t address) {
  Wire.beginTransmission(address);
  return Wire.endTransmission() == 0;
}

uint8_t detectDisplayAddress() {
  if (isI2CDevicePresent(kPrimaryDisplayAddress)) {
    return kPrimaryDisplayAddress;
  }

  if (isI2CDevicePresent(kSecondaryDisplayAddress)) {
    return kSecondaryDisplayAddress;
  }

  return 0;
}

float easeInOut(float value) {
  if (value < 0.5f) {
    return 2.0f * value * value;
  }

  const float inverted = -2.0f * value + 2.0f;
  return 1.0f - ((inverted * inverted) / 2.0f);
}

float calculatePhaseProgress(unsigned long elapsedMs, unsigned long durationMs) {
  const float progress =
      durationMs == 0
          ? 1.0f
          : static_cast<float>(elapsedMs) / static_cast<float>(durationMs);

  return easeInOut(min(progress, 1.0f));
}

int16_t clampInt16(int16_t value, int16_t minValue, int16_t maxValue) {
  if (value < minValue) {
    return minValue;
  }

  if (value > maxValue) {
    return maxValue;
  }

  return value;
}

int16_t interpolateInt16(int16_t startValue, int16_t endValue, float progress) {
  const float delta = static_cast<float>(endValue - startValue);
  const float roundedOffset = delta >= 0.0f ? 0.5f : -0.5f;

  return static_cast<int16_t>(startValue + (delta * progress) + roundedOffset);
}

float calculateEndOvershootAmount(float progress) {
  constexpr float kOvershootStart = 0.72f;

  if (progress <= kOvershootStart) {
    return 0.0f;
  }

  const float localProgress =
      (progress - kOvershootStart) / (1.0f - kOvershootStart);
  const float triangle = localProgress < 0.5f ? localProgress * 2.0f
                                              : (1.0f - localProgress) * 2.0f;

  return easeInOut(triangle);
}

int16_t interpolateInt16WithOvershoot(int16_t startValue, int16_t endValue,
                                      float progress, int16_t overshootAmount) {
  const int16_t baseValue = interpolateInt16(startValue, endValue, progress);

  if (startValue == endValue || overshootAmount <= 0) {
    return baseValue;
  }

  const int16_t direction = endValue > startValue ? 1 : -1;
  const float overshootProgress = calculateEndOvershootAmount(progress);
  const int16_t overshootOffset = static_cast<int16_t>(
      (overshootAmount * overshootProgress * direction) +
      (direction > 0 ? 0.5f : -0.5f));

  return baseValue + overshootOffset;
}

float calculatePingPongAmount(unsigned long nowMs, unsigned long periodMs) {
  const float cyclePosition =
      static_cast<float>(nowMs % periodMs) / static_cast<float>(periodMs);
  const float triangle = cyclePosition < 0.5f ? cyclePosition * 2.0f
                                              : (1.0f - cyclePosition) * 2.0f;

  return easeInOut(triangle);
}

float calculateWinkAmount(unsigned long nowMs) {
  const unsigned long phaseMs = nowMs % kWinkCycleMs;

  if (phaseMs < kWinkOpenTimeMs) {
    return 0.0f;
  }

  const unsigned long winkPhaseMs = phaseMs - kWinkOpenTimeMs;

  if (winkPhaseMs < kWinkCloseTimeMs) {
    const float closeProgress =
        static_cast<float>(winkPhaseMs) / static_cast<float>(kWinkCloseTimeMs);
    return easeInOut(closeProgress);
  }

  if (winkPhaseMs < kWinkCloseTimeMs + kWinkClosedHoldTimeMs) {
    return 1.0f;
  }

  const unsigned long openPhaseMs =
      winkPhaseMs - kWinkCloseTimeMs - kWinkClosedHoldTimeMs;
  const float openProgress =
      static_cast<float>(openPhaseMs) / static_cast<float>(kWinkOpenBackTimeMs);
  const float easedOpen = easeInOut(openProgress);

  return 1.0f - easedOpen;
}

EyeState createEyeState(uint8_t centerX, uint8_t centerY, float morphAmount) {
  const float widthRange = static_cast<float>(kEyeMaxWidth - kEyeMinWidth);
  const float heightRange =
      static_cast<float>(kEyeRoundHeight - kEyeSquintHeight);

  const uint8_t width =
      static_cast<uint8_t>(kEyeMinWidth + (widthRange * morphAmount) + 0.5f);
  const uint8_t height = static_cast<uint8_t>(
      kEyeRoundHeight - (heightRange * morphAmount) + 0.5f);

  return EyeState{centerX, centerY, width, height, EyeRenderStyle::kRoundedBox};
}

EyeState createDotEyeState(uint8_t centerX, uint8_t centerY, uint8_t size) {
  return EyeState{
      centerX,
      centerY,
      size,
      size,
      EyeRenderStyle::kDisc,
  };
}

EyeState createCaretEyeState(uint8_t centerX, uint8_t centerY) {
  return EyeState{
      centerX,
      static_cast<uint8_t>(centerY - 2),
      kCaretEyeWidth,
      kCaretEyeHeight,
      EyeRenderStyle::kCaret,
  };
}

MouthState createNeutralMouthState() {
  return MouthState{
      kMouthX,
      kMouthY,
      kMouthWidth,
      kMouthHeight,
      MouthRenderStyle::kRoundedBox,
  };
}

MouthState createCatMouthState() {
  return MouthState{
      kMouthX,
      static_cast<uint8_t>(kMouthY - kCatMouthLiftPx),
      kCatMouthWidth,
      kCatMouthHeight,
      MouthRenderStyle::kCat,
  };
}

MouthState createCaretMouthState() {
  return MouthState{
      kMouthX,
      static_cast<uint8_t>(kMouthY - kCaretMouthLiftPx),
      kMouthWidth,
      kMouthHeight,
      MouthRenderStyle::kRoundedBox,
  };
}

BrowState createBrowState(uint8_t startX, uint8_t startY, uint8_t endX,
                          uint8_t endY, uint8_t strokeRadius) {
  return BrowState{startX, startY, endX, endY, strokeRadius};
}

BrowState createHiddenBrowState(const EyeState &eye) {
  return createBrowState(eye.centerX - kCatBrowHalfWidth, 0,
                         eye.centerX + kCatBrowHalfWidth, 0,
                         kCatBrowStrokeRadius);
}

BrowState createCatBrowState(uint8_t centerX, uint8_t centerY, bool isLeft,
                             CatEyeMode mode) {
  const uint8_t leftX = centerX - kCatBrowHalfWidth;
  const uint8_t rightX = centerX + kCatBrowHalfWidth;
  const uint8_t innerY = centerY - kCatBrowLiftPx;
  const uint8_t outerY = innerY - kCatBrowOuterRaisePx;
  const bool isSoft = mode == CatEyeMode::kSoft;

  if (isLeft) {
    return isSoft
               ? createBrowState(leftX, innerY, rightX, outerY,
                                 kCatBrowStrokeRadius)
               : createBrowState(leftX, outerY, rightX, innerY,
                                 kCatBrowStrokeRadius);
  }

  return isSoft
             ? createBrowState(leftX, outerY, rightX, innerY,
                               kCatBrowStrokeRadius)
             : createBrowState(leftX, innerY, rightX, outerY,
                               kCatBrowStrokeRadius);
}

FaceFrame createFaceFrame(const EyeState &leftEye, const EyeState &rightEye) {
  return FaceFrame{leftEye, rightEye, createNeutralMouthState(),
                   createHiddenBrowState(leftEye),
                   createHiddenBrowState(rightEye)};
}

FaceFrame createFaceFrame(const EyeState &leftEye, const EyeState &rightEye,
                          const MouthState &mouth) {
  return FaceFrame{leftEye, rightEye, mouth, createHiddenBrowState(leftEye),
                   createHiddenBrowState(rightEye)};
}

FaceFrame createFaceFrame(const EyeState &leftEye, const EyeState &rightEye,
                          const MouthState &mouth, const BrowState &leftBrow,
                          const BrowState &rightBrow) {
  return FaceFrame{leftEye, rightEye, mouth, leftBrow, rightBrow};
}

EyeState interpolateEyeState(const EyeState &startEye, const EyeState &endEye,
                             float progress) {
  return EyeState{
      static_cast<uint8_t>(
          interpolateInt16(startEye.centerX, endEye.centerX, progress)),
      static_cast<uint8_t>(
          interpolateInt16(startEye.centerY, endEye.centerY, progress)),
      static_cast<uint8_t>(
          interpolateInt16(startEye.width, endEye.width, progress)),
      static_cast<uint8_t>(
          interpolateInt16(startEye.height, endEye.height, progress)),
      progress < 0.5f ? startEye.style : endEye.style,
  };
}

MouthState interpolateMouthState(const MouthState &startMouth,
                                 const MouthState &endMouth, float progress) {
  return MouthState{
      static_cast<uint8_t>(
          interpolateInt16(startMouth.centerX, endMouth.centerX, progress)),
      static_cast<uint8_t>(
          interpolateInt16(startMouth.centerY, endMouth.centerY, progress)),
      static_cast<uint8_t>(
          interpolateInt16(startMouth.width, endMouth.width, progress)),
      static_cast<uint8_t>(
          interpolateInt16(startMouth.height, endMouth.height, progress)),
      progress < 0.5f ? startMouth.style : endMouth.style,
  };
}

BrowState interpolateBrowState(const BrowState &startBrow,
                               const BrowState &endBrow, float progress) {
  return BrowState{
      static_cast<uint8_t>(
          interpolateInt16(startBrow.startX, endBrow.startX, progress)),
      static_cast<uint8_t>(
          interpolateInt16(startBrow.startY, endBrow.startY, progress)),
      static_cast<uint8_t>(
          interpolateInt16(startBrow.endX, endBrow.endX, progress)),
      static_cast<uint8_t>(
          interpolateInt16(startBrow.endY, endBrow.endY, progress)),
      static_cast<uint8_t>(interpolateInt16(startBrow.strokeRadius,
                                            endBrow.strokeRadius, progress)),
  };
}

FaceFrame interpolateFaceFrame(const FaceFrame &startFrame,
                               const FaceFrame &endFrame, float progress) {
  return FaceFrame{
      interpolateEyeState(startFrame.leftEye, endFrame.leftEye, progress),
      interpolateEyeState(startFrame.rightEye, endFrame.rightEye, progress),
      interpolateMouthState(startFrame.mouth, endFrame.mouth, progress),
      interpolateBrowState(startFrame.leftBrow, endFrame.leftBrow, progress),
      interpolateBrowState(startFrame.rightBrow, endFrame.rightBrow, progress),
  };
}

EyeState offsetEye(const EyeState &eye, int8_t offsetX, int8_t offsetY) {
  const int16_t halfWidth = eye.width / 2;
  const int16_t halfHeight = eye.height / 2;
  const int16_t shiftedX = clampInt16(static_cast<int16_t>(eye.centerX) + offsetX,
                                      halfWidth, kDisplayWidth - halfWidth);
  const int16_t shiftedY =
      clampInt16(static_cast<int16_t>(eye.centerY) + offsetY, halfHeight,
                 kDisplayHeight - halfHeight);

  return EyeState{
      static_cast<uint8_t>(shiftedX),
      static_cast<uint8_t>(shiftedY),
      eye.width,
      eye.height,
      eye.style,
  };
}

BrowState offsetBrow(const BrowState &brow, int8_t offsetX, int8_t offsetY) {
  return BrowState{
      static_cast<uint8_t>(clampInt16(static_cast<int16_t>(brow.startX) + offsetX,
                                      0, kDisplayWidth - 1)),
      static_cast<uint8_t>(clampInt16(static_cast<int16_t>(brow.startY) + offsetY,
                                      0, kDisplayHeight - 1)),
      static_cast<uint8_t>(clampInt16(static_cast<int16_t>(brow.endX) + offsetX,
                                      0, kDisplayWidth - 1)),
      static_cast<uint8_t>(clampInt16(static_cast<int16_t>(brow.endY) + offsetY,
                                      0, kDisplayHeight - 1)),
      brow.strokeRadius,
  };
}

FaceFrame offsetFrame(const FaceFrame &frame, int8_t offsetX, int8_t offsetY) {
  return FaceFrame{
      offsetEye(frame.leftEye, offsetX, offsetY),
      offsetEye(frame.rightEye, offsetX, offsetY),
      frame.mouth,
      offsetBrow(frame.leftBrow, offsetX, offsetY),
      offsetBrow(frame.rightBrow, offsetX, offsetY),
  };
}

EyeState createVerticalMorphEyeState(uint8_t centerX, uint8_t centerY,
                                     float morphAmount) {
  const float heightRange =
      static_cast<float>(kEyeVerticalPillHeight - kEyeRoundHeight);
  const uint8_t height = static_cast<uint8_t>(
      kEyeRoundHeight + (heightRange * morphAmount) + 0.5f);
  const uint8_t liftedCenterY = static_cast<uint8_t>(
      centerY - static_cast<uint8_t>((kEyeMorphLiftPx * morphAmount) + 0.5f));

  return EyeState{
      centerX,
      liftedCenterY,
      kEyeMinWidth,
      height,
      EyeRenderStyle::kRoundedBox,
  };
}

FaceFrame createVerticalMorphBaseFrame(float morphAmount) {
  return createFaceFrame(
      createVerticalMorphEyeState(kLeftEyeX, kEyeY, morphAmount),
      createVerticalMorphEyeState(kRightEyeX, kEyeY, morphAmount));
}

FaceFrame createComposedFaceFrame(float morphAmount, int8_t lookOffsetX) {
  return offsetFrame(createVerticalMorphBaseFrame(morphAmount), lookOffsetX, 0);
}

FaceFrame calculateWinkFrame(unsigned long nowMs) {
  return createFaceFrame(
      createEyeState(kLeftEyeX, kEyeY, 0.0f),
      createEyeState(kRightEyeX, kEyeY, calculateWinkAmount(nowMs)));
}

FaceFrame calculateCaretFaceFrame() {
  return createFaceFrame(
      createCaretEyeState(kLeftEyeX + kCaretEyeInsetPx, kEyeY),
      createCaretEyeState(kRightEyeX - kCaretEyeInsetPx, kEyeY),
      createCaretMouthState());
}

FaceFrame calculateCatFaceFrame(CatEyeMode mode) {
  const uint8_t eyeSize =
      mode == CatEyeMode::kSoft ? kCatEyeSoftSize : kCatEyeSharpSize;

  return createFaceFrame(
      createDotEyeState(kLeftEyeX + kCatEyeInsetPx, kEyeY, eyeSize),
      createDotEyeState(kRightEyeX - kCatEyeInsetPx, kEyeY, eyeSize),
      createCatMouthState(),
      createCatBrowState(kLeftEyeX + kCatEyeInsetPx, kEyeY, true, mode),
      createCatBrowState(kRightEyeX - kCatEyeInsetPx, kEyeY, false, mode));
}

FaceFrame calculateNeutralFrame();

FaceFrame calculateIdleCatLoopFrame(unsigned long nowMs) {
  unsigned long phaseMs = nowMs % kIdleCatCycleMs;
  const FaceFrame idleFrame = calculateNeutralFrame();
  const FaceFrame catFrame = calculateCatFaceFrame(kActiveCatEyeMode);

  if (phaseMs < kIdleCatIdleHoldMs) {
    return idleFrame;
  }
  phaseMs -= kIdleCatIdleHoldMs;

  if (phaseMs < kIdleCatTransitionInMs) {
    return interpolateFaceFrame(
        idleFrame, catFrame,
        calculatePhaseProgress(phaseMs, kIdleCatTransitionInMs));
  }
  phaseMs -= kIdleCatTransitionInMs;

  if (phaseMs < kIdleCatHoldMs) {
    return catFrame;
  }
  phaseMs -= kIdleCatHoldMs;

  if (phaseMs < kIdleCatTransitionOutMs) {
    return interpolateFaceFrame(
        catFrame, idleFrame,
        calculatePhaseProgress(phaseMs, kIdleCatTransitionOutMs));
  }

  return idleFrame;
}

FaceFrame calculateCatModeLoopFrame(unsigned long nowMs) {
  unsigned long phaseMs = nowMs % kCatModeCycleMs;
  const FaceFrame idleFrame = calculateNeutralFrame();
  const FaceFrame softFrame = calculateCatFaceFrame(CatEyeMode::kSoft);
  const FaceFrame sharpFrame = calculateCatFaceFrame(CatEyeMode::kSharp);

  if (phaseMs < kCatModeIdleHoldMs) {
    return idleFrame;
  }
  phaseMs -= kCatModeIdleHoldMs;

  if (phaseMs < kCatModeMorphToSoftMs) {
    return interpolateFaceFrame(
        idleFrame, softFrame,
        calculatePhaseProgress(phaseMs, kCatModeMorphToSoftMs));
  }
  phaseMs -= kCatModeMorphToSoftMs;

  if (phaseMs < kCatModeSoftHoldMs) {
    return softFrame;
  }
  phaseMs -= kCatModeSoftHoldMs;

  if (phaseMs < kCatModeMorphToSharpMs) {
    return interpolateFaceFrame(
        softFrame, sharpFrame,
        calculatePhaseProgress(phaseMs, kCatModeMorphToSharpMs));
  }
  phaseMs -= kCatModeMorphToSharpMs;

  if (phaseMs < kCatModeSharpHoldMs) {
    return sharpFrame;
  }
  phaseMs -= kCatModeSharpHoldMs;

  if (phaseMs < kCatModeMorphToIdleMs) {
    return interpolateFaceFrame(
        sharpFrame, idleFrame,
        calculatePhaseProgress(phaseMs, kCatModeMorphToIdleMs));
  }

  return idleFrame;
}

FaceFrame calculateIdleCaretLoopFrame(unsigned long nowMs) {
  unsigned long phaseMs = nowMs % kIdleCaretCycleMs;
  const FaceFrame idleFrame = calculateNeutralFrame();
  const FaceFrame caretFrame = calculateCaretFaceFrame();

  if (phaseMs < kIdleCaretIdleHoldMs) {
    return idleFrame;
  }
  phaseMs -= kIdleCaretIdleHoldMs;

  if (phaseMs < kIdleCaretTransitionInMs) {
    return interpolateFaceFrame(
        idleFrame, caretFrame,
        calculatePhaseProgress(phaseMs, kIdleCaretTransitionInMs));
  }
  phaseMs -= kIdleCaretTransitionInMs;

  if (phaseMs < kIdleCaretCaretHoldMs) {
    return caretFrame;
  }
  phaseMs -= kIdleCaretCaretHoldMs;

  if (phaseMs < kIdleCaretTransitionOutMs) {
    return interpolateFaceFrame(
        caretFrame, idleFrame,
        calculatePhaseProgress(phaseMs, kIdleCaretTransitionOutMs));
  }

  return idleFrame;
}

FaceFrame calculateNeutralFrame() {
  return createComposedFaceFrame(0.0f, 0);
}

int8_t calculateLookOffsetX(unsigned long nowMs) {
  const float lookAmount = calculatePingPongAmount(nowMs, kLookAroundPeriodMs);
  const float lookRange = static_cast<float>(kLookMaxOffsetPx * 2);

  return static_cast<int8_t>((lookAmount * lookRange) - kLookMaxOffsetPx);
}

FaceFrame calculateLookAroundFrame(unsigned long nowMs) {
  return createComposedFaceFrame(0.0f, calculateLookOffsetX(nowMs));
}

FaceFrame calculateVerticalMorphFrame(unsigned long nowMs) {
  const float morphAmount =
      calculatePingPongAmount(nowMs, kVerticalMorphPeriodMs);

  return createComposedFaceFrame(morphAmount, 0);
}

FaceFrame calculateAttentionSequenceFrame(unsigned long nowMs) {
  unsigned long phaseMs = nowMs % kAttentionCycleMs;

  if (phaseMs < kAttentionIdleHoldMs) {
    return createComposedFaceFrame(0.0f, 0);
  }
  phaseMs -= kAttentionIdleHoldMs;

  if (phaseMs < kAttentionMorphInMs) {
    return createComposedFaceFrame(
        calculatePhaseProgress(phaseMs, kAttentionMorphInMs), 0);
  }
  phaseMs -= kAttentionMorphInMs;

  if (phaseMs < kAttentionAlertHoldMs) {
    return createComposedFaceFrame(1.0f, 0);
  }
  phaseMs -= kAttentionAlertHoldMs;

  if (phaseMs < kAttentionLookLeftMs) {
    const int8_t lookOffsetX = static_cast<int8_t>(interpolateInt16WithOvershoot(
        0, -kLookMaxOffsetPx,
        calculatePhaseProgress(phaseMs, kAttentionLookLeftMs),
        kLookOvershootPx));
    return createComposedFaceFrame(1.0f, lookOffsetX);
  }
  phaseMs -= kAttentionLookLeftMs;

  if (phaseMs < kAttentionLeftHoldMs) {
    return createComposedFaceFrame(1.0f, -kLookMaxOffsetPx);
  }
  phaseMs -= kAttentionLeftHoldMs;

  if (phaseMs < kAttentionLookRightMs) {
    const int8_t lookOffsetX = static_cast<int8_t>(interpolateInt16WithOvershoot(
        -kLookMaxOffsetPx, kLookMaxOffsetPx,
        calculatePhaseProgress(phaseMs, kAttentionLookRightMs),
        kLookOvershootPx));
    return createComposedFaceFrame(1.0f, lookOffsetX);
  }
  phaseMs -= kAttentionLookRightMs;

  if (phaseMs < kAttentionRightHoldMs) {
    return createComposedFaceFrame(1.0f, kLookMaxOffsetPx);
  }
  phaseMs -= kAttentionRightHoldMs;

  if (phaseMs < kAttentionLookCenterMs) {
    const int8_t lookOffsetX = static_cast<int8_t>(interpolateInt16WithOvershoot(
        kLookMaxOffsetPx, 0,
        calculatePhaseProgress(phaseMs, kAttentionLookCenterMs),
        kLookOvershootPx));
    return createComposedFaceFrame(1.0f, lookOffsetX);
  }
  phaseMs -= kAttentionLookCenterMs;

  if (phaseMs < kAttentionCenterHoldMs) {
    return createComposedFaceFrame(1.0f, 0);
  }
  phaseMs -= kAttentionCenterHoldMs;

  if (phaseMs < kAttentionMorphOutMs) {
    const float morphAmount =
        1.0f - calculatePhaseProgress(phaseMs, kAttentionMorphOutMs);
    return createComposedFaceFrame(morphAmount, 0);
  }

  return createComposedFaceFrame(0.0f, 0);
}

FaceFrame calculateAnimationFrame(unsigned long nowMs) {
  switch (kActiveAnimation) {
    case AnimationMode::kAttentionSequence:
      return calculateAttentionSequenceFrame(nowMs);
    case AnimationMode::kCatFace:
      return calculateCatFaceFrame(kActiveCatEyeMode);
    case AnimationMode::kCatModeLoop:
      return calculateCatModeLoopFrame(nowMs);
    case AnimationMode::kCaretFace:
      return calculateCaretFaceFrame();
    case AnimationMode::kIdleCatLoop:
      return calculateIdleCatLoopFrame(nowMs);
    case AnimationMode::kIdleCaretLoop:
      return calculateIdleCaretLoopFrame(nowMs);
    case AnimationMode::kLookAround:
      return calculateLookAroundFrame(nowMs);
    case AnimationMode::kWtfText:
      return calculateNeutralFrame();
    case AnimationMode::kWink:
      return calculateWinkFrame(nowMs);
    case AnimationMode::kVerticalMorph:
      return calculateVerticalMorphFrame(nowMs);
  }

  return calculateWinkFrame(nowMs);
}

void drawCapsuleLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1,
                     uint8_t radius) {
  const int16_t steps = max(abs(x1 - x0), abs(y1 - y0));

  if (steps == 0) {
    display.drawDisc(x0, y0, radius);
    return;
  }

  for (int16_t step = 0; step <= steps; ++step) {
    const float progress =
        static_cast<float>(step) / static_cast<float>(steps);
    const int16_t x = interpolateInt16(x0, x1, progress);
    const int16_t y = interpolateInt16(y0, y1, progress);

    display.drawDisc(x, y, radius);
  }
}

void renderWtfScreen() {
  constexpr uint8_t kStrokeRadius = 4;
  constexpr int16_t kTopY = 10;
  constexpr int16_t kBottomY = 54;
  constexpr int16_t kMidY = 31;

  display.clearBuffer();

  drawCapsuleLine(10, kTopY, 16, kBottomY, kStrokeRadius);
  drawCapsuleLine(16, kBottomY, 24, 26, kStrokeRadius);
  drawCapsuleLine(24, 26, 32, kBottomY, kStrokeRadius);
  drawCapsuleLine(32, kBottomY, 38, kTopY, kStrokeRadius);

  drawCapsuleLine(46, kTopY, 80, kTopY, kStrokeRadius);
  drawCapsuleLine(63, kTopY, 63, kBottomY, kStrokeRadius);

  drawCapsuleLine(88, kTopY, 88, kBottomY, kStrokeRadius);
  drawCapsuleLine(88, kTopY, 118, kTopY, kStrokeRadius);
  drawCapsuleLine(88, kMidY, 113, kMidY, kStrokeRadius);

  display.sendBuffer();
}

void drawThickEllipseArc(int16_t centerX, int16_t centerY, float radiusX,
                         float radiusY, float startAngleDeg,
                         float sweepAngleDeg, uint8_t thickness) {
  if (radiusX <= 0.0f || radiusY <= 0.0f || thickness == 0) {
    return;
  }

  constexpr float kDegreesToRadians = 3.14159265f / 180.0f;
  const uint8_t strokeRadius = max<uint8_t>(1, thickness / 2);
  const float longestRadius = max(radiusX, radiusY);
  const int16_t steps = max<int16_t>(
      12, static_cast<int16_t>((longestRadius * fabsf(sweepAngleDeg)) / 6.0f));

  float previousX =
      centerX + (cosf(startAngleDeg * kDegreesToRadians) * radiusX);
  float previousY =
      centerY + (sinf(startAngleDeg * kDegreesToRadians) * radiusY);

  for (int16_t step = 1; step <= steps; ++step) {
    const float progress = static_cast<float>(step) / static_cast<float>(steps);
    const float angleDeg = startAngleDeg + (sweepAngleDeg * progress);
    const float angleRadians = angleDeg * kDegreesToRadians;
    const float x = centerX + (cosf(angleRadians) * radiusX);
    const float y = centerY + (sinf(angleRadians) * radiusY);

    drawCapsuleLine(static_cast<int16_t>(previousX + 0.5f),
                    static_cast<int16_t>(previousY + 0.5f),
                    static_cast<int16_t>(x + 0.5f),
                    static_cast<int16_t>(y + 0.5f), strokeRadius);
    previousX = x;
    previousY = y;
  }
}

void drawEye(const EyeState &eye) {
  switch (eye.style) {
    case EyeRenderStyle::kDisc:
      display.drawDisc(eye.centerX, eye.centerY, eye.width / 2);
      break;
    case EyeRenderStyle::kRoundedBox: {
      const uint8_t radius = min(eye.width, eye.height) / 2;
      const int16_t x = eye.centerX - (eye.width / 2);
      const int16_t y = eye.centerY - (eye.height / 2);

      display.drawRBox(x, y, eye.width, eye.height, radius);
      break;
    }
    case EyeRenderStyle::kCaret: {
      const int16_t leftX = eye.centerX - (eye.width / 2);
      const int16_t rightX = eye.centerX + (eye.width / 2);
      const int16_t peakY = eye.centerY - (eye.height / 2);
      const int16_t baseY = eye.centerY + (eye.height / 2);

      drawCapsuleLine(leftX, baseY, eye.centerX, peakY, kCaretSegmentRadius);
      drawCapsuleLine(eye.centerX, peakY, rightX, baseY, kCaretSegmentRadius);
      break;
    }
  }
}

void drawCatMouth(const MouthState &mouth) {
  const float radiusX = static_cast<float>(mouth.width) / 4.0f;
  const float radiusY = static_cast<float>(mouth.height) / 2.0f;
  const int16_t leftArcCenterX =
      static_cast<int16_t>(mouth.centerX - radiusX + 0.5f);
  const int16_t rightArcCenterX =
      static_cast<int16_t>(mouth.centerX + radiusX + 0.5f);
  const int16_t arcCenterY =
      static_cast<int16_t>(mouth.centerY - (radiusY / 8.0f) + 0.5f);

  drawThickEllipseArc(leftArcCenterX, arcCenterY, radiusX, radiusY, 208.0f,
                      -204.0f, kCatMouthStrokeThickness);
  drawThickEllipseArc(rightArcCenterX, arcCenterY, radiusX, radiusY, 176.0f,
                      -204.0f, kCatMouthStrokeThickness);
}

void drawBrow(const BrowState &brow) {
  if (brow.strokeRadius == 0 || (brow.startY == 0 && brow.endY == 0)) {
    return;
  }

  drawCapsuleLine(brow.startX, brow.startY, brow.endX, brow.endY,
                  brow.strokeRadius);
}

void drawMouth(const MouthState &mouth) {
  switch (mouth.style) {
    case MouthRenderStyle::kRoundedBox: {
      const uint8_t radius = min(mouth.width, mouth.height) / 2;
      const int16_t x = mouth.centerX - (mouth.width / 2);
      const int16_t y = mouth.centerY - (mouth.height / 2);

      display.drawRBox(x, y, mouth.width, mouth.height, radius);
      break;
    }
    case MouthRenderStyle::kCat:
      drawCatMouth(mouth);
      break;
  }
}

void renderFrame(const FaceFrame &frame) {
  display.clearBuffer();
  drawBrow(frame.leftBrow);
  drawBrow(frame.rightBrow);
  drawEye(frame.leftEye);
  drawEye(frame.rightEye);
  drawMouth(frame.mouth);
  display.sendBuffer();
}

void renderCurrentMode(unsigned long nowMs) {
  switch (kActiveAnimation) {
    case AnimationMode::kWtfText:
      renderWtfScreen();
      return;
    default:
      renderFrame(calculateAnimationFrame(nowMs));
      return;
  }
}

void setupDisplay() {
  Wire.begin(kSdaPin, kSclPin);
  Wire.setClock(400000);
  gDisplayAddress = detectDisplayAddress();

  if (gDisplayAddress == 0) {
    Serial.println("Kein OLED auf 0x3C oder 0x3D gefunden.");
    return;
  }

  display.setI2CAddress(gDisplayAddress << 1);
  display.begin();
  gDisplayReady = true;

  Serial.print("OLED gefunden auf 0x");
  Serial.println(gDisplayAddress, HEX);
  renderCurrentMode(0);
}

void setup() {
  Serial.begin(115200);

  Serial.println();
  Serial.println("ESP32 OLED-Test startet...");
  setupDisplay();
}

void loop() {
  const unsigned long now = millis();

  if (gDisplayReady && now - gLastFrameMs >= kFrameIntervalMs) {
    gLastFrameMs = now;
    renderCurrentMode(now);
  }
}
