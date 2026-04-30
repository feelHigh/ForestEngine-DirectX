#pragma once


namespace forest
{
#define SINGLE(classtype)                                                                                                                            \
private:                                                                                                                                             \
    classtype();                                                                                                                                     \
    ~classtype();                                                                                                                                    \
    friend class Singleton<classtype>;

#define DEVICE Device::GetInst()->GetDevice()
#define CONTEXT Device::GetInst()->GetContext()

#define KEY_CHECK(Key, State) (KeyMgr::GetInst()->GetKeyState(Key) == State)
#define DT TimeMgr::GetInst()->GetDeltaTime()
#define DT_ENGINE TimeMgr::GetInst()->GetEngineDeltaTime()

#define KEY_TAP(Key) KEY_CHECK(Key, TAP)
#define KEY_PRESSED(Key) KEY_CHECK(Key, PRESSED)
#define KEY_RELEASED(Key) KEY_CHECK(Key, RELEASED)
#define KEY_NONE(Key) KEY_CHECK(Key, NONE)

inline constexpr UINT LAYER_MAX = 16;
inline constexpr UINT MAX_MIP = 8;

#define CLONE(type)                                                                                                                                  \
public:                                                                                                                                              \
    virtual type* Clone()                                                                                                                            \
    {                                                                                                                                                \
        return new type(*this);                                                                                                                      \
    }

#define CLONE_DISABLE(type)                                                                                                                          \
public:                                                                                                                                              \
    virtual type* Clone()                                                                                                                            \
    {                                                                                                                                                \
        return nullptr;                                                                                                                              \
    }                                                                                                                                                \
    type(const type& origin) = delete;

enum class DIR_TYPE
{
    RIGHT,
    UP,
    FRONT,
};

enum class AXIS_TYPE
{
    X,
    Y,
    Z,
};

enum class ASSET_TYPE
{
    MESH,
    MESHDATA,
    PREFAB,
    TEXTURE,
    COMPUTE_SHADER,
    GRAPHICS_SHADER,
    MATERIAL,
    SOUND,
    PHYSICS2D_MATERIAL,
    PHYSIC_MATERIAL,
    END,
};
extern const char* ASSET_TYPE_STRING[(UINT)ASSET_TYPE::END];

enum class COMPONENT_TYPE
{
    TRANSFORM, // object position, scale, rotation

    ANIMATOR2D, // Sprite Animation
    ANIMATOR,   // Bone Skinning Animation

    LIGHT2D, // 2D light
    LIGHT,   // 3D light

    CAMERA,

    // 2D Physics
    RIGIDBODY2D,
    BOXCOLLIDER2D,
    CIRCLECOLLIDER2D,
    POLYGONCOLLIDER2D,
    EDGECOLLIDER2D,

    // 3D Physics
    RIGIDBODY,
    BOXCOLLIDER,
    SPHERECOLLIDER,
    CAPSULECOLLIDER,
    MESHCOLLIDER,
    CHARACTERCONTROLLER,

    // Sound
    SOUNDLISTENER,

    // Render Component
    MESHRENDER,
    TILEMAP,
    PARTICLESYSTEM,
    SKYBOX,
    DECAL,
    LANDSCAPE,
    TEXTRENDER,

    END,

    SCRIPT,
};
extern const char* COMPONENT_TYPE_STRING[(UINT)COMPONENT_TYPE::END];

// Constant Buffer Type
enum class CB_TYPE
{
    TRANSFORM,
    MATERIAL_CONST,
    ANIM2D_DATA,
    GLOBAL_DATA,
    ANIMATION,

    END,
};

// Rasterizer State Type
enum class RS_TYPE
{
    CULL_BACK,
    CULL_BACK_CCW,

    CULL_FRONT,
    CULL_FRONT_CCW,

    CULL_NONE,
    CULL_NONE_CCW,

    WIRE_FRAME,
    WIRE_FRAME_CCW,

    END,
};

// DepthStencil State Type
enum class DS_TYPE
{
    LESS,       // pass if less; depth write ON
    LESS_EQUAL, // pass if less or equal; depth write ON

    GREATER,       // pass if farther; depth write ON
    GREATER_EQUAL, // pass if farther or equal; depth write ON

    NO_TEST,  // depth test OFF; depth write ON
    NO_WRITE, // depth test ON; depth write OFF

    NO_TEST_NO_WRITE, // depth test OFF; depth write OFF

    MASK,        // for Stencil Buffer Masking
    DRAW_MASKED, // render only stencil-masked area

    END,
};

// Blend State
enum class BS_TYPE
{
    DEFAULT,     // No Blending
    MASK,        // Alpha Coverage
    ALPHA_BLEND, // Alpha coefficient
    ONE_ONE,     // 1:1 blend
    DECAL,
    END,
};

// Sampler State
enum class SS_TYPE
{
    LINEAR_WRAP,
    LINEAR_CLAMP,
    POINT,
    ANISOTROPIC,
    SHADOW_POINT,
    SHADOW_COMPARISION,
    END,
};

// ScalarParam
enum SCALAR_PARAM
{
    INT_0,
    INT_1,
    INT_2,
    INT_3,

    FLOAT_0,
    FLOAT_1,
    FLOAT_2,
    FLOAT_3,

    VEC2_0,
    VEC2_1,
    VEC2_2,
    VEC2_3,

    VEC4_0,
    VEC4_1,
    VEC4_2,
    VEC4_3,

    MAT_0,
    MAT_1,
    MAT_2,
    MAT_3,
};

enum TEX_PARAM
{
    TEX_0,
    TEX_1,
    TEX_2,
    TEX_3,
    TEX_4,
    TEX_5,
    TEX_6,
    TEX_7,

    TEXCUBE_0,
    TEXCUBE_1,

    TEXARR_0,
    TEXARR_1,

    TEX_END,
};

enum class EDITOR_TYPE
{
    LEVEL,
    MATERIAL,
    BLUEPRINT,
    SPRITE,
    MODEL,
    TILEMAP,
    PHYSICS2D_MATERIAL,
    PHYSIC_MATERIAL,
    SOUND,

    END,
};

enum class DEBUG_SHAPE
{
    // 2D
    LINE,
    RECT,
    CIRCLE,
    CROSS,
    POLYGON,

    // 3D
    BOX,
    SPHERE,
    CONE,
    CAPSULE,
    FRUSTUM,
    MESH,
};

enum class LIGHT_TYPE
{
    DIRECTIONAL = 0,
    POINT = 1,
    SPOT = 2,
    END
};

enum class SHADER_DOMAIN
{
    // Skybox
    DOMAIN_SKYBOX,

    // Deferred
    DOMAIN_DEFERRED, // deferred rendering
    DOMAIN_DECAL,
    DOMAIN_LIGHT, // light computation
    DOMAIN_MERGE, // copy deferred result into the SwapChain target

    // Forward
    DOMAIN_OPAQUE,                 // opaque
    DOMAIN_MASKED,                 // opaque or transparent
    DOMAIN_TRANSPARENT,            // translucent
    DOMAIN_TRANSPARENT_BACKGROUND, // translucent drawn last
    DOMAIN_POSTPROCESS,            // post-process

    // Shadow
    DOMAIN_SHADOW,

    // Debug
    DOMAIN_DEBUG,
};

enum class PARTICLE_MODULE
{
    SPAWN,           // particle spawning
    DRAG,            // deceleration
    SCALE,           // size change over life
    ADD_VELOCITY,    // initial velocity
    SPIRAL_VELOCITY, // spiral velocity
    NOISE_FORCE,
    CALCULATE_FORCE, // accumulate applied forces

    RENDER, // render-time options

    END,
};

enum class LEVEL_STATE
{
    PLAY,
    SIMULATE,
    PAUSE,
    STOP,
};

enum class Physics2D_EVENT_TYPE
{
    RESPAWN,
};

enum class Physics_EVENT_TYPE
{
    RESPAWN,
};

enum class MRT_TYPE
{
    SWAPCHAIN,
    LDRI,
    HDRI,
    DEFERRED,
    DEFERRED_PHONG,
    DECAL,
    LIGHT,
    SHADOW,
    IDMAP,
    SSAO,
    END,
};

enum MOBILITY_TYPE
{
    STATIC = 0x0001,
    MOVABLE = 0x0002,
};

enum class AnimatorUpdateMode
{
    Normal,
    UnscaledTime,
};

} // namespace forest
