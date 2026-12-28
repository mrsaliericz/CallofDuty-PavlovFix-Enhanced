module;

#include <common.hxx>
#include <gl/GL.h>
#include <vector>
#include <tuple>
#include <cstring>
#include <cmath>
#include <algorithm>

#pragma comment(lib, "opengl32.lib")

export module postprocess;

import common;
import logging;
import settings;
import shadows;
import internalres;

// Ambient occlusion and sun shadows. Both run inside RB_RenderDrawSurfList once the last depth writing
// sort (banner) is drawn, so smoke, glass and water land on top. The view weapon sits in a depth range
// below 0.5 and is left alone.
namespace engine
{
    struct Addresses
    {
        // Past RB_EndSurface on a shader change: EBP new shader, [esp+14] old shader.
        uintptr_t nCut;
        // Past the list's final RB_EndSurface, [esp+14] last shader or null.
        uintptr_t nEnd;
        uint8_t bEnd[5];
        // backEnd.viewParms viewport and projection, backEnd.refdef rdflags.
        uintptr_t nViewport;
        uintptr_t nProjection;
        uintptr_t nRdFlags;
        // glState glStateBits, which is followed by the engine's record of what GL fog is set to.
        uintptr_t nGlState;
        // glState.currenttmu and currenttextures, the engine's own record of what is bound (GL_SelectTexture 0x4F3810).
        uintptr_t nActiveTmu;
        uintptr_t nTextures;
        // Just before each surface is submitted; [esp+1C] holds its entity number, [esp+20] points at its surface.
        uintptr_t nSurface;
        // The surface list's world entity number, ENTITYNUM_WORLD.
        uint32_t nWorldEntity;
    };

    constexpr Addresses kBase{ 0x004CC779, 0x004CCB3B, { 0xA1, 0x48, 0x95, 0x54, 0x01 }, 0x01549950, 0x01549970, 0x015496EC,
        0x01534630, 0x015345A0, 0x015345A8, 0x004CCAFD, 0x7FE };
    constexpr Addresses kUO{ 0x004D78C9, 0x004D7C96, { 0xA1, 0xAC, 0xCB, 0x7B, 0x04 }, 0x047A7690, 0x047A76B0, 0x047A742C,
        0x047BDF70, 0x047BDEE0, 0x047BDEE8, 0x004D7C58, 0x7FE };
    constexpr Addresses kBaseMP{ 0x004B9399, 0x004B975B, { 0xA1, 0x48, 0x0A, 0x9B, 0x01 }, 0x0199A0F0, 0x0199A110, 0x01999E8C,
        0x0199BB30, 0x0199BAA0, 0x0199BAA8, 0x004B971D, 0x3FE };
    constexpr Addresses kUOMP{ 0x004BED79, 0x004BF146, { 0xA1, 0x4C, 0x8B, 0x89, 0x04 }, 0x0489A3B0, 0x0489A3D0, 0x0489A14C,
        0x04899F10, 0x04899E80, 0x04899E88, 0x004BF108, 0x3FE };

    constexpr uint32_t nFogBit = 0x200000;
    constexpr uintptr_t nFogMode = 0x08;
    constexpr uintptr_t nFogStart = 0x20;
    constexpr uintptr_t nFogEnd = 0x24;
    constexpr uintptr_t nFogDensity = 0x28;

    constexpr uint8_t bCut[] = { 0x8B, 0x4C, 0x24, 0x14, 0x8B, 0x51, 0x4C, 0x8B, 0x45, 0x4C };
    constexpr uint8_t bSurface[] = { 0x8B, 0x54, 0x24, 0x20, 0x8B, 0x02, 0x8B, 0x08, 0x50 };
    constexpr uintptr_t nEntityLocal = 0x1C;
    constexpr uintptr_t nSurfaceLocal = 0x20;
    // Animated, rigid and static model surface types. Polys sit below, the world above (0x4D6982).
    constexpr int32_t nFirstModelSurface = 4;
    constexpr int32_t nLastModelSurface = 0x17;
    constexpr uintptr_t nShaderSort = 0x58;
    constexpr float fLastOpaqueSort = 8.0f;
    constexpr int32_t nNoWorldModel = 1;
}

static const auto& g = ForGame(engine::kBase, engine::kUO, engine::kBaseMP, engine::kUOMP);

static constexpr GLenum nFragmentShader   = 0x8B30;
static constexpr GLenum nVertexShader     = 0x8B31;
static constexpr GLenum nLinkStatus       = 0x8B82;
static constexpr GLenum nCurrentProgram   = 0x8B8D;
static constexpr GLenum nTexture0         = 0x84C0;
static constexpr GLenum nClampToEdge      = 0x812F;
static constexpr GLenum nFramebuffer      = 0x8D40;
static constexpr GLenum nReadFramebuffer  = 0x8CA8;
static constexpr GLenum nDrawFramebuffer  = 0x8CA9;
static constexpr GLenum nColorAttachment0 = 0x8CE0;
static constexpr GLenum nDepthStencilAtt  = 0x821A;
static constexpr GLenum nComplete         = 0x8CD5;
static constexpr GLenum nDepth24          = 0x81A6;
static constexpr GLenum nDepth24Stencil8  = 0x88F0;
static constexpr GLenum nDepthStencil     = 0x84F9;
static constexpr GLenum nUnsigned248      = 0x84FA;
static constexpr GLenum nRGBA8            = 0x8058;

static const char* szVertex = "void main() { gl_Position = gl_Vertex; }";

// SAO with 16 spiral taps. k maps texture uv to view xy per unit distance, s is texel, znear, radius.
static const char* szAO =
    "uniform sampler2D d;"
    "uniform vec4 k;"
    "uniform vec4 s;"
    "float Z(vec2 t) { return min(texture2D(d, t).r, 0.99999); }"
    "uniform vec2 j;"
    "vec3 P(vec2 t) { return vec3(t * k.xy + k.zw, 1.0) * (j.y / (2.0 * Z(t) - 1.0 + j.x)); }"
    "void main()"
    "{"
    "    vec2 u = gl_FragCoord.xy * s.xy;"
    "    float z = Z(u);"
    "    if (z < 0.5 || z > 0.99998) { gl_FragColor = vec4(1.0); return; }"
    "    vec3 c = P(u);"
    "    vec3 l = P(u - vec2(s.x, 0.0)); vec3 r = P(u + vec2(s.x, 0.0));"
    "    vec3 b = P(u - vec2(0.0, s.y)); vec3 t = P(u + vec2(0.0, s.y));"
    "    vec3 dx = abs(r.z - c.z) < abs(c.z - l.z) ? r - c : c - l;"
    "    vec3 dy = abs(t.z - c.z) < abs(c.z - b.z) ? t - c : c - b;"
    "    vec3 n = normalize(cross(dy, dx));"
    "    vec2 rad = s.w / (c.z * k.xy);"
    "    float m = max(rad.x, rad.y);"
    "    float sc = min(1.0, 0.2 / m);"
    "    rad *= sc;"
    "    float R = s.w * sc;"
    "    float phi = 6.2831853 * fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))));"
    "    float a = 0.0;"
    "    for (int i = 0; i < 16; i++)"
    "    {"
    "        float f = (float(i) + 0.5) / 16.0;"
    "        float g = f * 43.982297 + phi;"
    "        vec2 q = u + vec2(cos(g), sin(g)) * rad * f;"
    "        if (Z(q) < 0.5) continue;"
    "        vec3 v = (P(q) - c) / R;"
    "        float vv = dot(v, v);"
    "        float w = max(1.0 - vv, 0.0);"
    "        a += w * w * w * max((dot(v, n) - 0.05) / (vv + 0.01), 0.0);"
    "    }"
    "    gl_FragColor = vec4(max(0.0, 1.0 - a * 0.25));"
    "}";

// Depth aware 9 tap blur. s is step, znear, strength, f is fog mode, start, end, density.
static const char* szBlur =
    "uniform sampler2D a;"
    "uniform sampler2D d;"
    "uniform vec4 s;"
    "uniform vec2 px;"
    "uniform vec4 f;"
    "uniform vec2 j;"
    "float L(vec2 t) { return j.y / (2.0 * min(texture2D(d, t).r, 0.99999) - 1.0 + j.x); }"
    "void main()"
    "{"
    "    vec2 u = gl_FragCoord.xy * px;"
    "    float c = L(u);"
    "    float sum = 0.0;"
    "    float w = 0.0;"
    "    for (int i = -4; i <= 4; i++)"
    "    {"
    "        vec2 t = u + s.xy * float(i);"
    "        float q = exp(-float(i * i) * 0.08) * max(0.0, 1.0 - abs(L(t) - c) / (c * 0.05));"
    "        sum += texture2D(a, t).r * q;"
    "        w += q;"
    "    }"
    "    float fg = 1.0;"
    "    if (f.x == 1.0) fg = clamp((f.z - c) / (f.z - f.y), 0.0, 1.0);"
    "    else if (f.x == 2.0) fg = exp(-f.w * c);"
    "    else if (f.x == 3.0) fg = exp(-f.w * f.w * c * c);"
    "    gl_FragColor = vec4(mix(1.0, sum / w, fg * s.w));"
    "}";

using fnCreateShader  = GLuint(APIENTRY*)(GLenum);
using fnShaderSource  = void(APIENTRY*)(GLuint, GLsizei, const char**, const GLint*);
using fnUint          = void(APIENTRY*)(GLuint);
using fnCreateProgram = GLuint(APIENTRY*)();
using fnAttachShader  = void(APIENTRY*)(GLuint, GLuint);
using fnGetProgramiv  = void(APIENTRY*)(GLuint, GLenum, GLint*);
using fnEnum          = void(APIENTRY*)(GLenum);
using fnUniformLoc    = GLint(APIENTRY*)(GLuint, const char*);
using fnUniform1i     = void(APIENTRY*)(GLint, GLint);
using fnUniform2f     = void(APIENTRY*)(GLint, GLfloat, GLfloat);
using fnUniform3f     = void(APIENTRY*)(GLint, GLfloat, GLfloat, GLfloat);
using fnUniform4f     = void(APIENTRY*)(GLint, GLfloat, GLfloat, GLfloat, GLfloat);
using fnGen           = void(APIENTRY*)(GLsizei, GLuint*);
using fnBind          = void(APIENTRY*)(GLenum, GLuint);
using fnAttachTex     = void(APIENTRY*)(GLenum, GLenum, GLenum, GLuint, GLint);
using fnCheck         = GLenum(APIENTRY*)(GLenum);
using fnBlit          = void(APIENTRY*)(GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLbitfield, GLenum);

static fnCreateShader glCreateShader{};
static fnShaderSource glShaderSource{};
static fnUint glCompileShader{};
static fnCreateProgram glCreateProgram{};
static fnAttachShader glAttachShader{};
static fnUint glLinkProgram{};
static fnGetProgramiv glGetProgramiv{};
static fnUint glUseProgram{};
static fnEnum glActiveTexture{};
static fnUniformLoc glGetUniformLocation{};
static fnUniform1i glUniform1i{};
static fnUniform2f glUniform2f{};
static fnUniform3f glUniform3f{};
static fnUniform4f glUniform4f{};
static fnGen glGenFramebuffers{};
static fnBind glBindFramebuffer{};
static fnAttachTex glFramebufferTexture2D{};
static fnCheck glCheckFramebufferStatus{};
static fnBlit glBlitFramebuffer{};

// Looked up once per program; asking the driver every frame stalls its worker thread.
static std::vector<std::tuple<GLuint, const char*, GLint>> aUniforms;

static SafetyHookMid CutHook{};
static SafetyHookMid EndHook{};
static SafetyHookMid SurfaceHook{};

static bool bAO = false;
static bool bDone = false;
static bool bMarking = false;
static GLuint nMarked = 0;
static constexpr GLuint nModelBit = 0x80;
static constexpr GLuint nMarkBits = nModelBit | nNoReceiveBit;
static bool bUsable = false;
static HGLRC hContext{};
static GLuint nAO = 0;
static GLuint nBlur = 0;
static GLuint sheen = 0;
export constexpr bool weaponGlossEnabled=false;
static int glossLevel=weaponGlossEnabled ? 1 : 0;
static bool probeGloss=true;
export int NextGlossLevel()
{
    glossLevel=(glossLevel+1)%3;
    probeGloss=glossLevel!=0;
    LogInfo("Weapon gloss level {}",glossLevel);
    return glossLevel;
}
static const char* sheenShader = R"GLSL(
#version 120
uniform sampler2D d;
uniform vec2 px;
uniform vec4 ray;
uniform vec3 up;
uniform vec3 east;
uniform int level;
void main(){
    vec2 uv=gl_FragCoord.xy*px;
    float z=texture2D(d,uv).r;
    vec3 pos=vec3(uv*ray.xy+ray.zw,-1.0)/max(0.0001,1.0-2.0*z);
    vec3 dx=dFdx(pos), dy=dFdy(pos);
    if(z>=0.49999 || z<0.001) discard;
    vec3 normal=normalize(cross(dx,dy));
    vec3 eye=normalize(-pos);
    float facing=abs(dot(eye,normal));
    vec3 r=reflect(-eye,normal);
    float sky=dot(r,up);
    float az=dot(r,east);
    float rim=pow(1.0-facing,2.0);
    float band=exp(-55.0*pow(abs(sky-0.44+az*0.17),2.0));
    float lobe=exp(-21.0*pow(abs(az+0.38),2.0));
    float broad=smoothstep(-0.3,0.85,sky);
    float energy=0.018 + 0.045*broad + 0.105*band + 0.042*lobe + 0.116*rim;
    float edge=max(length(dx),length(dy))/max(0.1,-pos.z);
    energy*=1.0-smoothstep(0.018,0.095,edge);
    if(energy<0.004) discard;
    gl_FragColor=vec4(vec3(0.83,0.92,1.0)*energy*(level==2?2.45:1.0),0.0);
}
)GLSL";
using GenQueries=void(APIENTRY*)(GLsizei,GLuint*);
using BeginQuery=void(APIENTRY*)(GLenum,GLuint);
using EndQuery=void(APIENTRY*)(GLenum);
using QueryValue=void(APIENTRY*)(GLuint,GLenum,GLuint*);
using QueryState=void(APIENTRY*)(GLenum,GLenum,GLint*);
static GLuint glossQuery=0;
static bool pendingGloss=false;
static GenQueries genQueries{};
static BeginQuery beginQuery{};
static EndQuery endQuery{};
static QueryValue queryValue{};
static QueryState queryState{};
static int retryProbe=0;
static GLuint nCopyDepth = 0;
static GLuint nBlitDepth = 0;
static GLuint nDepthFrame = 0;
static GLuint aTex[2]{};
static GLuint aFrame[2]{};
static GLsizei nTexW = 0;
static GLsizei nTexH = 0;

template<class T>
static T Get(const char* szName, const char* szAlt = nullptr)
{
    const auto p = wglGetProcAddress(szName);
    return reinterpret_cast<T>(p || !szAlt ? p : wglGetProcAddress(szAlt));
}

static GLuint Link(const char* szFragment, const char* vertex = szVertex)
{
    const auto nProgram = glCreateProgram();
    for (const auto& [nType, szSource] : { std::pair{ nVertexShader, vertex }, std::pair{ nFragmentShader, szFragment } })
    {
        if(!szSource)continue;
        const auto nShader = glCreateShader(nType);
        const char* p = szSource;
        glShaderSource(nShader, 1, &p, nullptr);
        glCompileShader(nShader);
        glAttachShader(nProgram, nShader);
    }
    glLinkProgram(nProgram);

    GLint nLinked = 0;
    glGetProgramiv(nProgram, nLinkStatus, &nLinked);
    return nLinked ? nProgram : 0;
}

static bool Build()
{
    glCreateShader = Get<fnCreateShader>("glCreateShader");
    glShaderSource = Get<fnShaderSource>("glShaderSource");
    glCompileShader = Get<fnUint>("glCompileShader");
    glCreateProgram = Get<fnCreateProgram>("glCreateProgram");
    glAttachShader = Get<fnAttachShader>("glAttachShader");
    glLinkProgram = Get<fnUint>("glLinkProgram");
    glGetProgramiv = Get<fnGetProgramiv>("glGetProgramiv");
    glUseProgram = Get<fnUint>("glUseProgram");
    glActiveTexture = Get<fnEnum>("glActiveTexture");
    glGetUniformLocation = Get<fnUniformLoc>("glGetUniformLocation");
    glUniform1i = Get<fnUniform1i>("glUniform1i");
    glUniform2f = Get<fnUniform2f>("glUniform2f");
    glUniform3f = Get<fnUniform3f>("glUniform3f");
    glUniform4f = Get<fnUniform4f>("glUniform4f");
    glGenFramebuffers = Get<fnGen>("glGenFramebuffers", "glGenFramebuffersEXT");
    glBindFramebuffer = Get<fnBind>("glBindFramebuffer", "glBindFramebufferEXT");
    glFramebufferTexture2D = Get<fnAttachTex>("glFramebufferTexture2D", "glFramebufferTexture2DEXT");
    glCheckFramebufferStatus = Get<fnCheck>("glCheckFramebufferStatus", "glCheckFramebufferStatusEXT");
    glBlitFramebuffer = Get<fnBlit>("glBlitFramebuffer", "glBlitFramebufferEXT");

    if (!glCreateShader || !glShaderSource || !glCompileShader || !glCreateProgram || !glAttachShader || !glLinkProgram ||
        !glGetProgramiv || !glUseProgram || !glActiveTexture || !glGetUniformLocation ||
        !glUniform1i || !glUniform2f || !glUniform3f || !glUniform4f || !glGenFramebuffers || !glBindFramebuffer ||
        !glFramebufferTexture2D || !glCheckFramebufferStatus || !glBlitFramebuffer)
        return false;

    nAO = Link(szAO);
    nBlur = Link(szBlur);
    if(weaponGlossEnabled && !IsMultiplayer()) {
        sheen = Link(sheenShader);
        glossQuery=0; pendingGloss=false; probeGloss=true; retryProbe=0;
        genQueries=Get<GenQueries>("glGenQueries");
        beginQuery=Get<BeginQuery>("glBeginQuery");
        endQuery=Get<EndQuery>("glEndQuery");
        queryValue=Get<QueryValue>("glGetQueryObjectuiv");
        queryState=Get<QueryState>("glGetQueryiv");
        if(genQueries && beginQuery && endQuery && queryValue && queryState) genQueries(1,&glossQuery);
        if(sheen) LogInfo("Weapon sheen shader linked");
        else LogWarn("Weapon sheen shader failed");
    }
    if (!nAO || !nBlur)
        return false;

    GLint nPrevious = 0;
    glGetIntegerv(nCurrentProgram, &nPrevious);
    for (const auto nProgram : { nAO, nBlur })
    {
        glUseProgram(nProgram);
        glUniform1i(glGetUniformLocation(nProgram, "a"), 0);
        glUniform1i(glGetUniformLocation(nProgram, "d"), 1);
    }
    glUseProgram(nPrevious);
    aUniforms.clear();

    glGenTextures(1, &nCopyDepth);
    glGenTextures(1, &nBlitDepth);
    glGenTextures(2, aTex);
    glGenFramebuffers(1, &nDepthFrame);
    glGenFramebuffers(2, aFrame);
    nTexW = nTexH = 0;
    return true;
}

static void Allocate(GLuint nTexture, GLint nInternal, GLenum nFormat, GLenum nType, GLint nFilter = GL_NEAREST)
{
    glBindTexture(GL_TEXTURE_2D, nTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, nInternal, nTexW, nTexH, 0, nFormat, nType, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, nFilter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, nFilter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, nClampToEdge);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, nClampToEdge);
}

// Textures cover the render target up to the view's far corner so every pass shares its pixel grid.
static bool Resize(GLsizei nW, GLsizei nH)
{
    nTexW = nW;
    nTexH = nH;

    Allocate(nCopyDepth, nDepth24, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT);
    Allocate(nBlitDepth, nDepth24Stencil8, nDepthStencil, nUnsigned248);

    glBindFramebuffer(nFramebuffer, nDepthFrame);
    glFramebufferTexture2D(nFramebuffer, nDepthStencilAtt, GL_TEXTURE_2D, nBlitDepth, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    auto bOk = glCheckFramebufferStatus(nFramebuffer) == nComplete;

    for (int32_t i = 0; i < 2; ++i)
    {
        Allocate(aTex[i], nRGBA8, GL_RGBA, GL_UNSIGNED_BYTE, GL_LINEAR);
        glBindFramebuffer(nFramebuffer, aFrame[i]);
        glFramebufferTexture2D(nFramebuffer, nColorAttachment0, GL_TEXTURE_2D, aTex[i], 0);
        bOk = bOk && glCheckFramebufferStatus(nFramebuffer) == nComplete;
    }
    return bOk;
}

static void Quad()
{
    glBegin(GL_TRIANGLE_STRIP);
    glVertex2f(-1.0f, -1.0f);
    glVertex2f(1.0f, -1.0f);
    glVertex2f(-1.0f, 1.0f);
    glVertex2f(1.0f, 1.0f);
    glEnd();
}

static GLint Uniform(GLuint nProgram, const char* szName)
{
    for (const auto& [nId, szKey, nLocation] : aUniforms)
        if (nId == nProgram && szKey == szName)
            return nLocation;
    const auto nLocation = glGetUniformLocation(nProgram, szName);
    aUniforms.emplace_back(nProgram, szName, nLocation);
    return nLocation;
}

// Share of the occlusion that darkens the scene.
static constexpr float fAoStrength = 0.6f;

static void AmbientOcclusionPass(GLint nDraw, float fNear, const float* pProj, float fPxX, float fPxY, float fAx, float fAy, float fBx, float fBy)
{
    const auto nMode = *reinterpret_cast<const int32_t*>(g.nGlState + engine::nFogMode);
    const auto fMode = !(*reinterpret_cast<const uint32_t*>(g.nGlState) & engine::nFogBit) ? 0.0f :
        nMode == GL_LINEAR ? 1.0f : nMode == GL_EXP ? 2.0f : nMode == GL_EXP2 ? 3.0f : 0.0f;
    const auto fStart = *reinterpret_cast<const float*>(g.nGlState + engine::nFogStart);
    const auto fEnd = *reinterpret_cast<const float*>(g.nGlState + engine::nFogEnd);
    const auto fDensity = *reinterpret_cast<const float*>(g.nGlState + engine::nFogDensity);

    glBindFramebuffer(nFramebuffer, aFrame[0]);
    glUseProgram(nAO);
    glUniform4f(Uniform(nAO, "k"), fAx / pProj[0], fAy / pProj[5], fBx / pProj[0], fBy / pProj[5]);
    glUniform4f(Uniform(nAO, "s"), fPxX, fPxY, fNear, 32.0f);
    glUniform2f(Uniform(nAO, "j"), pProj[10], pProj[14]);
    Quad();

    glUseProgram(nBlur);
    const auto nStep = Uniform(nBlur, "s");
    const auto nFog = Uniform(nBlur, "f");
    glUniform2f(Uniform(nBlur, "px"), fPxX, fPxY);
    glUniform2f(Uniform(nBlur, "j"), pProj[10], pProj[14]);

    glBindFramebuffer(nFramebuffer, aFrame[1]);
    glBindTexture(GL_TEXTURE_2D, aTex[0]);
    glUniform4f(nStep, fPxX, 0.0f, fNear, 1.0f);
    glUniform4f(nFog, 0.0f, 0.0f, 1.0f, 0.0f);
    Quad();

    glBindFramebuffer(nFramebuffer, nDraw);
    glBindTexture(GL_TEXTURE_2D, aTex[1]);
    glUniform4f(nStep, 0.0f, fPxY, fNear, fAoStrength);
    glUniform4f(nFog, fMode, fStart, fEnd, fDensity);
    glEnable(GL_STENCIL_TEST);
    glStencilFunc(GL_NOTEQUAL, nModelBit, nModelBit);
    glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
    glStencilMask(0);
    glEnable(GL_BLEND);
    glBlendFunc(GL_ZERO, GL_SRC_COLOR);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);
    Quad();
    glDisable(GL_BLEND);
    glDisable(GL_STENCIL_TEST);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
}

static void Apply()
{
    if ((!bAO && !ShadowsPending() && !HdrCalibration::active && IsMultiplayer()) || (*reinterpret_cast<int32_t*>(g.nRdFlags) & engine::nNoWorldModel))
        return;

    UOTrace::Scope measurePost(UOTrace::post);
    if (hContext != wglGetCurrentContext())
    {
        hContext = wglGetCurrentContext();
        bUsable = hContext && Build();
    }

    const auto* pView = reinterpret_cast<const int32_t*>(g.nViewport);
    const auto* pProj = reinterpret_cast<const float*>(g.nProjection);
    const auto nX = pView[0], nY = pView[1], nW = pView[2], nH = pView[3];
    const auto fNear = -0.5f * pProj[14];
    const auto bDoAO = bAO && nAO;
    const auto bDoShadows = ShadowsPending();
    if (!bUsable || (!bDoAO && !bDoShadows && !sheen) || nW < 1 || nH < 1 || fNear <= 0.0f)
        return;

    // Taken from the engine's and internalres' own records; asking the driver waits for its worker thread every frame.
    // The engine draws with no program bound.
    const auto nDraw = static_cast<GLint>(SceneFramebuffer());
    const auto nActive = *reinterpret_cast<const int32_t*>(g.nActiveTmu);
    const auto* pBound = reinterpret_cast<const GLuint*>(g.nTextures);

    glPushAttrib(GL_ALL_ATTRIB_BITS);

    if ((nX + nW != nTexW || nY + nH != nTexH) && !Resize(nX + nW, nY + nH))
        bUsable = false;

    if (bUsable)
    {
        glDisable(GL_SCISSOR_TEST);
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_STENCIL_TEST);
        glDisable(GL_ALPHA_TEST);
        glDisable(GL_CULL_FACE);
        glDisable(GL_BLEND);
        glDisable(GL_POLYGON_OFFSET_FILL);
        glDepthMask(GL_FALSE);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

        // A framebuffer object may be multisampled, which only a blit can read depth out of.
        auto nDepth = nCopyDepth;
        glActiveTexture(nTexture0 + 1);
        if (nDraw)
        {
            nDepth = nBlitDepth;
            glBindFramebuffer(nReadFramebuffer, nDraw);
            glBindFramebuffer(nDrawFramebuffer, nDepthFrame);
            glBlitFramebuffer(nX, nY, nX + nW, nY + nH, nX, nY, nX + nW, nY + nH, GL_DEPTH_BUFFER_BIT, GL_NEAREST);
        }
        else
        {
            glBindTexture(GL_TEXTURE_2D, nCopyDepth);
            glCopyTexSubImage2D(GL_TEXTURE_2D, 0, nX, nY, nX, nY, nW, nH);
        }
        glBindTexture(GL_TEXTURE_2D, nDepth);
        glActiveTexture(nTexture0);

        const auto fPxX = 1.0f / static_cast<float>(nTexW);
        const auto fPxY = 1.0f / static_cast<float>(nTexH);
        const auto fAx = 2.0f * static_cast<float>(nTexW) / static_cast<float>(nW);
        const auto fAy = 2.0f * static_cast<float>(nTexH) / static_cast<float>(nH);
        const auto fBx = -2.0f * static_cast<float>(nX) / static_cast<float>(nW) - 1.0f;
        const auto fBy = -2.0f * static_cast<float>(nY) / static_cast<float>(nH) - 1.0f;

        glViewport(nX, nY, nW, nH);

        if (bDoShadows)
        {
            UOTrace::Scope timer(UOTrace::shadowTicks);
            DrawShadows(nDraw, pProj, nX, nY, nW, nH, fPxX, fPxY, fAx, fAy, fBx, fBy);
            glViewport(nX, nY, nW, nH);
        }
        if (weaponGlossEnabled && sheen && glossLevel && pProj[0]!=0.f && pProj[5]!=0.f)
        {
            UOTrace::Scope timer(UOTrace::glossTicks);
            if(UOTrace::active) ++UOTrace::glossPasses;
            glBindFramebuffer(nFramebuffer,nDraw);
            glActiveTexture(nTexture0+1);
            glBindTexture(GL_TEXTURE_2D,nDepth);
            glActiveTexture(nTexture0);
            glUseProgram(sheen);
            glUniform1i(Uniform(sheen,"d"),1);
            glUniform2f(Uniform(sheen,"px"),fPxX,fPxY);
            glUniform4f(Uniform(sheen,"ray"),fAx/pProj[0],fAy/pProj[5],fBx/pProj[0],fBy/pProj[5]);
            auto axes=WeaponViewAxes();
            glUniform3f(Uniform(sheen,"up"),-axes[5],axes[8],-axes[2]);
            glUniform3f(Uniform(sheen,"east"),-axes[3],axes[6],-axes[0]);
            glUniform1i(Uniform(sheen,"level"),glossLevel);
            glDisable(GL_DEPTH_TEST);
            glDisable(GL_ALPHA_TEST);
            glDisable(GL_SCISSOR_TEST);
            glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_FALSE);
            glDisable(GL_STENCIL_TEST);
            glEnable(GL_BLEND);
            glBlendFunc(GL_ONE_MINUS_DST_COLOR,GL_ONE);
            constexpr GLenum passed=0x8914;
            if(pendingGloss){
                GLuint ready=0;queryValue(glossQuery,0x8867,&ready);
                if(ready){
                    GLuint hits=0;queryValue(glossQuery,0x8866,&hits);
                    LogInfo("Weapon gloss: {} samples passed at {}x{}",hits,nW,nH);
                    pendingGloss=false;
                    if(!hits){probeGloss=true; retryProbe=240;}
                }
            }
            bool meter=false;
            if(probeGloss && !pendingGloss && glossQuery && --retryProbe<=0){
                GLint running=0; queryState(passed,0x8865,&running);
                if(!running){
                    meter=true;probeGloss=false;beginQuery(passed,glossQuery);
                }
            }
            Quad();
            if(meter){endQuery(passed);pendingGloss=true;}
            glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
            glDisable(GL_BLEND);
        }
        if (bDoAO)
            AmbientOcclusionPass(nDraw, fNear, pProj, fPxX, fPxY, fAx, fAy, fBx, fBy);
    }

    glUseProgram(0);
    glBindFramebuffer(nFramebuffer, nDraw);
    glPopAttrib();

    for (int32_t i = 0; i < 2; ++i)
    {
        glActiveTexture(nTexture0 + i);
        glBindTexture(GL_TEXTURE_2D, pBound[i]);
    }
    glActiveTexture(nTexture0 + nActive);
}

static float Sort(uintptr_t nShader)
{
    return *reinterpret_cast<const float*>(nShader + engine::nShaderSort);
}

// Single player. Only single-stage materials verified in the material traces.
// The hook brackets RB_EndSurface, leaving its geometry, texture coordinates,
// vertex lighting, alpha test, blending, depth and stencil writes in place.
enum class Emitter { None, Bulb, Lamp, Red, Fire, Tracer, Distant, Player, Blast, Sun };
static bool selective=false;
static GLuint emitterProgram=0;
static bool emitterBound=false;
static HGLRC emitterContext=nullptr;
static SafetyHookMid beforeCut{},beforeEnd{};
static bool selectiveReady=false;
static const uintptr_t tessMaterial=ForGame(uintptr_t(0x017F0C70),uintptr_t(0x04699830),uintptr_t(0),uintptr_t(0));
static bool useSelective()
{
    return selective && selectiveReady && HdrCalibration::active
        && SceneFramebuffer() && !HdrCalibration::preview && !HdrCalibration::panel;
}

export bool ToggleSelectiveHDR()
{
    selective=!selective;
    LogInfo("Selective HDR {}",selective?"on":"off");
    return selective;
}

static Emitter identifyEmitter(const char* name)
{
    if(*name=='?' || static_cast<unsigned char>(*name)<32) ++name;
    switch(*name){
    case 's':
        if(!strcmp(name,"skins/lightbulb_on"))return Emitter::Bulb;
        if(!strcmp(name,"skins/ind_lamp1_on"))return Emitter::Lamp;
        if(!strcmp(name,"skins/redbulb_on"))return Emitter::Red;
        break;
    case 'f':
        if(!strncmp(name,"fire/flame_lick_",16))return Emitter::Fire;
        if(!strncmp(name,"fire/muzzleflash_",17))return Emitter::Distant;
        if(!strncmp(name,"fire/exp_gen_",13)||!strncmp(name,"fire/fire_ball_",15))return Emitter::Blast;
        break;
    case 'g':
        if(!strcmp(name,"gfx/misc/tracer"))return Emitter::Tracer;
        break;
    case 'w':
        if(!strncmp(name,"weapon_v/muzzleflash_",21))return Emitter::Player;
        break;
    }
    return Emitter::None;
}

// Fractions aim at a white emitter on black, not a clamp on the final
// additive composite. Invert the scRGB shoulder and limit amplification.
static float emitterGain(Emitter kind)
{
    const float white=float(HdrCalibration::white.load());
    const int manual=HdrCalibration::peak.load(),autoPeak=HdrCalibration::detected.load();
    const float peak=float(manual?manual:(autoPeak>=250 && autoPeak<=4000?autoPeak:400));
    if(peak<=white)return 0.f;
    float fraction=.85f,limit=.32f,reference=1.f;
    switch(kind){
    case Emitter::Bulb: fraction=.75f;reference=.95f;limit=.46f;break;
    case Emitter::Lamp: fraction=.80f;limit=.42f;break;
    case Emitter::Red: fraction=.75f;reference=.86f;limit=.38f;break;
    case Emitter::Fire: limit=.38f;break;
    case Emitter::Tracer: limit=.32f;break;
    case Emitter::Distant: fraction=.90f;limit=.28f;break;
    case Emitter::Player: fraction=.95f;limit=.20f;break;
    case Emitter::Blast: fraction=.985f;limit=.44f;break;
    case Emitter::Sun: fraction=.985f;limit=.18f;break;
    default:return 0.f;
    }
    const float room=peak-white;
    const float remaining=std::clamp(peak*(1.f-fraction)/room,0.015f,1.f);
    return std::clamp((1.f-room*std::log(remaining)/(2.275f*white))/reference-1.f,0.f,limit);
}

static const char* emitterFS=R"GLSL(
#version 120
uniform sampler2D sourceTex;
uniform vec4 boost;
void main(){
    vec4 texel=texture2D(sourceTex,gl_TexCoord[0].xy);
    vec4 base=texel*gl_Color;
    float core=max(texel.r,max(texel.g,texel.b));
    float mask=smoothstep(boost.y,boost.z,core);
    base.rgb*=1.0+mask*boost.x;
    float z=abs(1.0/gl_FragCoord.w);
    float t=z*gl_Fog.density;
    float f=1.0;
    if(boost.w==1.0)f=clamp((gl_Fog.end-z)*gl_Fog.scale,0.0,1.0);
    if(boost.w==2.0)f=exp(-t);
    if(boost.w==3.0)f=exp(-t*t);
    if(boost.w>0.0)base.rgb=mix(boost.y>0.4?gl_Fog.color.rgb:vec3(0.0),base.rgb,f);
    gl_FragColor=base;
}
)GLSL";

static void StartEmitter(SafetyHookContext& ctx)
{
    if(!useSelective() || !bUsable || emitterBound || !glUseProgram)return;
    const auto sh=*reinterpret_cast<const uintptr_t*>(ctx.esp+0x14);
    if(!sh || sh!=*reinterpret_cast<const uintptr_t*>(tessMaterial))return;
    const auto name=reinterpret_cast<const char*>(sh);
    const auto kind=identifyEmitter(name);
    if(kind==Emitter::None || *reinterpret_cast<const int*>(sh+0x150)!=1)return;
    const auto stage=*reinterpret_cast<const uintptr_t*>(sh+0x154);
    if(!stage)return;
    const bool lamp=kind==Emitter::Bulb||kind==Emitter::Lamp||kind==Emitter::Red;
    const unsigned state=*reinterpret_cast<const unsigned*>(stage+0x684);
    if(state!=(lamp?0x00200100u:0x00200022u))return;
    const float gain=emitterGain(kind);
    if(gain<=0.f)return;
    const auto rc=wglGetCurrentContext();
    if(!rc || rc!=hContext)return;
    if(rc!=emitterContext){
        emitterContext=rc;
        emitterProgram=Link(emitterFS,nullptr);
        if(emitterProgram)LogInfo("Selective HDR material shader linked");
        else LogWarn("Selective HDR shader unavailable, preserving original draws");
    }
    if(!emitterProgram)return;
    GLint program=0;
    glGetIntegerv(nCurrentProgram,&program);
    if(program)return;
    const int fog=*reinterpret_cast<const int*>(g.nGlState+engine::nFogMode);
    const float mode=fog==GL_LINEAR?1.f:fog==GL_EXP?2.f:fog==GL_EXP2?3.f:0.f;
    glUseProgram(emitterProgram);
    glUniform1i(Uniform(emitterProgram,"sourceTex"),0);
    glUniform4f(Uniform(emitterProgram,"boost"),gain,lamp?.55f:.08f,lamp?.86f:.65f,mode);
    emitterBound=true;
    static unsigned seen=0;
    const unsigned bit=1u<<static_cast<unsigned>(kind);
    if(!(seen&bit)){
        seen|=bit;
        LogInfo("Selective HDR applied: {} (core gain {:.3f})",name,1.f+gain);
    }
}
static void FinishEmitter()
{
    if(emitterBound){glUseProgram(0);emitterBound=false;}
}


static void Cut_Hook(SafetyHookContext& ctx)
{
    FinishEmitter();
    const auto nOld = *reinterpret_cast<uintptr_t*>(ctx.esp + 0x14);
    RecordUOMaterial(nOld,0);
    if (!bDone && Sort(nOld) <= engine::fLastOpaqueSort && Sort(ctx.ebp) > engine::fLastOpaqueSort)
    {
        bDone = true;
        Apply();
    }
}

// World surfaces write their mark too, or a wall drawn over a model would keep the model's.
static bool combineBatch = false;
static void Surface_Hook(SafetyHookContext& ctx)
{
    if(selectiveReady) RecordUOMaterial(*reinterpret_cast<const uintptr_t*>(tessMaterial),1);
    if (!bAO && !ShadowsEnabled())
        return;

    const bool bModel = *reinterpret_cast<const uint32_t*>(ctx.esp + engine::nEntityLocal) != g.nWorldEntity;
    const auto* pSurface = **reinterpret_cast<const int32_t***>(ctx.esp + engine::nSurfaceLocal);
    if(combineBatch) BeginBatchShadow(reinterpret_cast<uintptr_t>(pSurface));
    const bool bModelSurface = *pSurface >= engine::nFirstModelSurface && *pSurface <= engine::nLastModelSurface;
    if(UOTrace::active){
        if(!UOTrace::first) UOTrace::first=UOTrace::clockQ();
        ++UOTrace::surfaces;
        if(bModelSurface) ++UOTrace::models;
    }
    const GLuint nMark = (bAO && bModel ? nModelBit : 0) | (bModelSurface ? nNoReceiveBit : 0);
    if (nMark == nMarked)
        return;

    if (!bMarking)
    {
        bMarking = true;
        glEnable(GL_STENCIL_TEST);
        glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
        glStencilMask(nMarkBits);
    }
    glStencilFunc(GL_ALWAYS, nMark, nMarkBits);
    nMarked = nMark;
}

static void End_Hook(SafetyHookContext& ctx)
{
    FinishEmitter();
    const auto nLast = *reinterpret_cast<uintptr_t*>(ctx.esp + 0x14);
    RecordUOMaterial(nLast,3);
    if (!bDone && nLast && Sort(nLast) <= engine::fLastOpaqueSort)
        Apply();

    if (bMarking)
    {
        bMarking = false;
        nMarked = 0;
        glDisable(GL_STENCIL_TEST);
        glPushAttrib(GL_SCISSOR_BIT | GL_STENCIL_BUFFER_BIT);
        glDisable(GL_SCISSOR_TEST);
        glClearStencil(0);
        glClear(GL_STENCIL_BUFFER_BIT);
        glPopAttrib();
        glStencilMask(0xFF);
    }
    bDone = false;
    EndShadowFrame();
    if(UOTrace::active) UOTrace::lastDraw=UOTrace::clockQ();
}

// Fog workaround inspired by Clippy95/CoDUO-YAP. Only shade the celestial sprite.
static SafetyHookInline sunHook{};
static void DrawCelestial()
{
    RecordUOMaterial(0,2);
    UOTrace::Scope measureSun(UOTrace::sun);
    static HGLRC context{};
    static GLuint program{};
    if (context != wglGetCurrentContext()) {
        context = wglGetCurrentContext();
        program = 0;
        if (context && context != hContext) {
            hContext = context;
            bUsable = Build();
        }
        if (context && bUsable)
            program = Link("uniform sampler2D disk; uniform vec2 sunBoost; varying vec2 uv; void main(){vec4 c=gl_Color*texture2D(disk,uv);c.rgb*=1.0+sunBoost.x*smoothstep(0.55,0.97,max(c.r,max(c.g,c.b)));gl_FragColor=c;}",
                           "varying vec2 uv; void main(){uv=gl_MultiTexCoord0.st;gl_FrontColor=gl_BackColor=gl_Color;gl_Position=ftransform();}");
        if (program) LogInfo("SP sun/moon shader active");
        else LogWarn("SP sun/moon shader unavailable");
    }
    GLint previous=0;
    if (program) {
        glGetIntegerv(nCurrentProgram,&previous);
        glUseProgram(program);
        const float amount=useSelective()?emitterGain(Emitter::Sun):0.f;
        glUniform2f(Uniform(program,"sunBoost"),amount,0.f);
    }
    sunHook.call<void>();
    if (program) glUseProgram(previous);
}

static void InstallSun()
{
    if(!IsUnitedOffensive()){
        // CoDSP stores the view dot product at [esp+0] (8B 54 24 00),
        // while UO uses [esp] (8B 14 24). Verify the conditional and both
        // calls, plus the sprite entry and its quad, before hooking.
        constexpr uintptr_t sprite=0x004DD2D0;
        constexpr uint8_t callSite[]={
            0xDF,0xE0,0xF6,0xC4,0x41,0x7B,0x12,0xE8,0x70,0xFC,0xFF,0xFF,
            0x8B,0x54,0x24,0x00,0x52,0xE8,0x86,0xFD,0xFF,0xFF,0x83,0xC4,0x04,0x59,0xC3};
        constexpr uint8_t entry[]={0xA1,0x98,0xE7,0x1C,0x01,0x85,0xC0,0x0F,0x84,0x04,0x01,0,0};
        constexpr uint8_t quad[]={0xF3,0xA5,0xB8,0x02,0,0,0,0x5F,0xC7,0x05};
        if(!Matches(0x004DD654,callSite,sizeof(callSite)) ||
           !Matches(sprite,entry,sizeof(entry)) || !Matches(sprite+0x6F,quad,sizeof(quad)))
            return LogWarn("CoDSP sun/moon code mismatch, leaving renderer unchanged");
        sunHook=safetyhook::create_inline(reinterpret_cast<void*>(sprite),DrawCelestial);
        if(sunHook) LogInfo("CoDSP sun/moon hook installed");
        else LogWarn("CoDSP sun/moon hook failed");
        return;
    }
    auto base = reinterpret_cast<unsigned char*>(GetModuleHandleW(nullptr));
    auto nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base+reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);
    auto sec = IMAGE_FIRST_SECTION(nt);
    unsigned char* target=nullptr;
    for (unsigned i=0;i<nt->FileHeader.NumberOfSections;i++,sec++) {
        if (!(sec->Characteristics & IMAGE_SCN_MEM_EXECUTE)) continue;
        auto begin=base+sec->VirtualAddress;
        auto end=begin+sec->Misc.VirtualSize;
        for(auto q=begin;q+18<=end;){
            MEMORY_BASIC_INFORMATION mi{};
            if(!VirtualQuery(q,&mi,sizeof(mi))) break;
            auto next=static_cast<unsigned char*>(mi.BaseAddress)+mi.RegionSize;
            if(next>end) next=end;
            if(mi.State==MEM_COMMIT && !(mi.Protect & (PAGE_NOACCESS|PAGE_GUARD))){
                for(;q+18<=next;++q){
                    if(q[0]!=0xe8 || q[8]!=0x52 || q[9]!=0xe8 || q[14]!=0x83 || q[15]!=0xc4 || q[17]!=0x59) continue;
                    auto fn=q+5+*reinterpret_cast<int*>(q+1);
                    if(fn<begin || fn>=end) continue;
                    if(target && target!=fn) return LogWarn("Ambiguous SP sun draw");
                    target=fn;
                }
            }
            q=next;
        }
    }
    if(target) sunHook=safetyhook::create_inline(target,DrawCelestial);
    if(!sunHook) LogWarn("SP sun draw not found");
    else LogInfo("SP sun/moon hook installed");
}

static void InstallHooks()
{
    if (!WaitUntil([]() { return Matches(g.nCut, engine::bCut, sizeof(engine::bCut)) && Matches(g.nEnd, g.bEnd, sizeof(g.bEnd)) &&
        Matches(g.nSurface, engine::bSurface, sizeof(engine::bSurface)); }))
        return;

    if(!IsMultiplayer()) InstallSun();
    CutHook = safetyhook::create_mid(reinterpret_cast<void*>(g.nCut), Cut_Hook);
    EndHook = safetyhook::create_mid(reinterpret_cast<void*>(g.nEnd), End_Hook);
    if(!IsMultiplayer() && CutHook && EndHook){
        constexpr uint8_t cutCall[]={0xE8,0x77,0x55,0x02,0x00};
        constexpr uint8_t endCall[]={0xE8,0xAA,0x51,0x02,0x00};
        // In the base renderer both verified boundaries also follow RB_EndSurface.
        const auto callTarget=[](uintptr_t after)->uintptr_t {
            if(*reinterpret_cast<const uint8_t*>(after-5)!=0xe8)return 0;
            int32_t delta{};
            std::memcpy(&delta,reinterpret_cast<const void*>(after-4),4);
            return after+delta;
        };
        const auto target=callTarget(g.nCut);
        const bool valid=IsUnitedOffensive() ?
            Matches(g.nCut-5,cutCall,5) && Matches(g.nEnd-5,endCall,5) :
            target>=0x00401000 && target<0x00550000 && target==callTarget(g.nEnd);
        if(valid){
            beforeCut=safetyhook::create_mid(reinterpret_cast<void*>(g.nCut-5),StartEmitter);
            beforeEnd=safetyhook::create_mid(reinterpret_cast<void*>(g.nEnd-5),StartEmitter);
            selectiveReady=beforeCut && beforeEnd;
        }
        if(selectiveReady) LogInfo("Selective HDR initially off, F6 toggles material boost");
        else LogWarn("Selective HDR unavailable: surface calls not matched");
    }
    constexpr uint8_t dispatch[] = {0xFF,0x14,0x8D};
    const auto call = g.nSurface + sizeof(engine::bSurface);
    combineBatch = IsUnitedOffensive() && !IsMultiplayer() && Matches(call,dispatch,sizeof(dispatch));
    SurfaceHook = safetyhook::create_mid(reinterpret_cast<void*>(g.nSurface), Surface_Hook);
    if(combineBatch && SurfaceHook) PairBatchShadow(call);
}

class PostProcess
{
public:
    PostProcess()
    {
        PavlovFix::onInitEvent() += []()
        {
            BindBool(bAO, PREF_SSAO);
            std::thread(InstallHooks).detach();
        };
    }
} PostProcess;
