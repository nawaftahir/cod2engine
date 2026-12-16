// Effects system types the renderer draws. Included from universal/q_types.h.
#pragma once
typedef struct Cloud Cloud;
typedef struct Emitter Emitter;
typedef struct FxBoltFrame FxBoltFrame;
typedef struct Light Light;
typedef struct Line Line;
typedef struct OrientedParticle OrientedParticle;
typedef struct Tail Tail;
typedef struct FxCurve FxCurve;
struct Emitter {

    char _base[0x24c];

    vec3_t emitPos;
    vec3_t initialVel;
    vec3_t velocityDelta;
    int emitLastTime;
    float emitStep;
    float spawnSize;
    char _gap2[8];
    float spawnDensity;
    char _gap3[4];
    float spawnStep;
    void *emitFx;
    float spawnVariance;
    char _tail[4];

};
struct FxBoltFrame {
    int refCount;
    union {
        int cachedServerTime;
        int mTime;
    };
    orientation_t orientation;
    struct FxBoltFrame *next;
    struct FxBoltInfo mBolt;

};
struct Line {

    char _base[0x1C4];
    vec3_t endpoint;
};
struct Light {
    struct Effect base;
    float colorBlendFactor;
    float sizeBlendFactor;
    FxChannelInstance colorChannelInstance;
    FxChannelInstance colorRandChannelInstance;
    FxChannelInstance sizeChannelInstance;
    FxChannelInstance sizeRandChannelInstance;

};
struct OrientedParticle {

    char _base[0x1C4];
    vec3_t normal;
};
struct Cloud {

    struct Particle base;
    vec3_t randomDirection;
    char _gap[4];
    Bool useLengthFlag;
    char _pad[3];
    float randomLengthBlend;
    FxChannelInstance heightChannel;
    FxChannelInstance heightRandChannel;

};
struct Tail {

    struct Particle base;
    float endpoint[3];
    float tailLength;
    float lengthBlendFactor;
    FxChannelInstance lengthChannelInstance;
    FxChannelInstance lengthRandChannelInstance;

};
COD2_ASSERT_FIELD(struct Emitter, _base, 0x000);
COD2_ASSERT_FIELD(struct Emitter, emitPos, 0x24c);
COD2_ASSERT_FIELD(struct Emitter, initialVel, 0x258);
COD2_ASSERT_FIELD(struct Emitter, velocityDelta, 0x264);
COD2_ASSERT_FIELD(struct Emitter, spawnSize, 0x278);
COD2_ASSERT_FIELD(struct Emitter, _gap2, 0x27c);
COD2_ASSERT_FIELD(struct Emitter, spawnDensity, 0x284);
COD2_ASSERT_FIELD(struct Emitter, _gap3, 0x288);
COD2_ASSERT_FIELD(struct Emitter, spawnStep, 0x28c);
COD2_ASSERT_FIELD(struct Emitter, spawnVariance, 0x294);
COD2_ASSERT_FIELD(struct Emitter, _tail, 0x298);
COD2_ASSERT_FIELD(struct FxBoltFrame, refCount, 0x00);
COD2_ASSERT_FIELD(struct FxBoltFrame, orientation, 0x08);
COD2_ASSERT_FIELD(struct Line, _base, 0x000);
COD2_ASSERT_FIELD(struct Line, endpoint, 0x1C4);
COD2_ASSERT_FIELD(struct Light, base, 0x00);
COD2_ASSERT_FIELD(struct Light, colorBlendFactor, 0xc4);
COD2_ASSERT_FIELD(struct Light, sizeBlendFactor, 0xc8);
COD2_ASSERT_FIELD(struct Light, colorChannelInstance, 0xcc);
COD2_ASSERT_FIELD(struct Light, colorRandChannelInstance, 0xd8);
COD2_ASSERT_FIELD(struct Light, sizeChannelInstance, 0xe4);
COD2_ASSERT_FIELD(struct Light, sizeRandChannelInstance, 0xf0);
COD2_ASSERT_FIELD(struct OrientedParticle, _base, 0x000);
COD2_ASSERT_FIELD(struct OrientedParticle, normal, 0x1C4);
COD2_ASSERT_FIELD(struct Cloud, base, 0x000);
COD2_ASSERT_FIELD(struct Cloud, _gap, 0x258);
COD2_ASSERT_FIELD(struct Cloud, _pad, 0x25d);
COD2_ASSERT_FIELD(struct Tail, base, 0x000);
COD2_ASSERT_FIELD(struct Tail, endpoint, 0x24c);
COD2_ASSERT_FIELD(struct Tail, lengthChannelInstance, 0x260);
COD2_ASSERT_FIELD(struct Tail, lengthRandChannelInstance, 0x26c);
struct FxCurve {
    int dimensionCount;
    int keyCount;
    float keys[1];
};
