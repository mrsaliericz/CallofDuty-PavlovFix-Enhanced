// Stock SP water uses one 2D normal map and three cube maps. Implement that
// material directly, without exposing a synthetic GL extension to other apps.
namespace RadeonWater
{
static bool Eligible(const char* vendor, const char* extensions)
{
    if (!vendor || !extensions ||
        (_stricmp(vendor,"ATI Technologies Inc.") && _stricmp(vendor,"AMD") &&
         _stricmp(vendor,"Advanced Micro Devices, Inc."))) return false;
    const char* key = "GL_ATI_fragment_shader";
    for (auto p = strstr(extensions,key); p; p = strstr(p+1,key))
        if ((p == extensions || p[-1]==' ') && (!p[strlen(key)] || p[strlen(key)]==' ')) return false;
    return true;
}

static constexpr const char* source = R"GLSL(#version 120
uniform sampler2D waves;
uniform samplerCube directions, tint, environment;
uniform int fogMode;
void main()
{
    vec3 n = normalize(texture2D(waves,gl_TexCoord[0].xy).xyz * 2.0 - 1.0);
    vec3 eye = textureCube(directions,gl_TexCoord[1].xyz).xyz * 2.0 - 1.0;
    vec4 reflected = textureCube(environment,reflect(-eye,n));
    vec3 water = mix(textureCube(tint,n).rgb,reflected.rgb,reflected.a) * gl_Color.rgb;
    float z = abs(gl_FogFragCoord);
    float d = z * gl_Fog.density;
    float visibility = 1.0;
    if (fogMode == 9729) visibility = (gl_Fog.end-z)*gl_Fog.scale;
    if (fogMode == 2048) visibility = exp(-d);
    if (fogMode == 2049) visibility = exp(-d*d);
    gl_FragColor = vec4(mix(gl_Fog.color.rgb,water,clamp(visibility,0.0,1.0)),gl_Color.a);
}
)GLSL";

struct WaterProgram
{
    GLuint id = 0;
    GLint fog = -1;
    GLint previous = 0;
    bool bound = false;
    void (WINAPI *use)(GLuint) = nullptr;
    void (WINAPI *set)(GLint, GLint) = nullptr;

    bool build()
    {
        GLint units = 0;
        glGetIntegerv(0x84E2, &units); // GL_MAX_TEXTURE_UNITS
        if (units < 4) return false;
#define WATER_GL(ret, name, ...) \
        auto name = reinterpret_cast<ret (WINAPI*)(__VA_ARGS__)>(wglGetProcAddress(#name)); \
        if (reinterpret_cast<uintptr_t>(name)+1 <= 4) return false
        WATER_GL(GLuint,glCreateShader,GLenum);
        WATER_GL(void,glShaderSource,GLuint,GLsizei,const char* const*,const GLint*);
        WATER_GL(void,glCompileShader,GLuint);
        WATER_GL(void,glDeleteShader,GLuint);
        WATER_GL(GLuint,glCreateProgram,void);
        WATER_GL(void,glAttachShader,GLuint,GLuint);
        WATER_GL(void,glLinkProgram,GLuint);
        WATER_GL(void,glGetProgramiv,GLuint,GLenum,GLint*);
        WATER_GL(void,glDeleteProgram,GLuint);
        WATER_GL(void,glUseProgram,GLuint);
        WATER_GL(GLint,glGetUniformLocation,GLuint,const char*);
        WATER_GL(void,glUniform1i,GLint,GLint);
#undef WATER_GL
        GLuint shader = glCreateShader(0x8B30);
        if (!shader) return false;
        glShaderSource(shader,1,&source,nullptr);
        glCompileShader(shader);
        GLuint program = glCreateProgram();
        if (!program) { glDeleteShader(shader); return false; }
        glAttachShader(program,shader);
        glDeleteShader(shader);
        glLinkProgram(program);
        GLint linked = 0;
        glGetProgramiv(program,0x8B82,&linked);
        if (!linked) { glDeleteProgram(program); return false; }
        glGetIntegerv(0x8B8D,&previous);
        glUseProgram(program);
        int unit = 0;
        for (auto name : {"waves","directions","tint","environment"})
            glUniform1i(glGetUniformLocation(program,name),unit++);
        fog = glGetUniformLocation(program,"fogMode");
        glUseProgram(previous);
        use = glUseProgram;
        set = glUniform1i;
        id = program;
        return true;
    }

    void select(bool on)
    {
        if (bound == on) return;
        if (on)
        {
            glGetIntegerv(0x8B8D,&previous);
            GLint mode = 0;
            if (glIsEnabled(GL_FOG)) glGetIntegerv(GL_FOG_MODE,&mode);
            use(id);
            set(fog,mode);
        }
        else use(previous);
        bound = on;
    }
};
}
