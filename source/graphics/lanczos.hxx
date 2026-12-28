// Included in internalres. All names belong to the current GL context.
namespace Lanczos {
static GLuint program, tex[3], fbo[2];
static int width,height;
static bool failed;
static void (APIENTRY *attach)(GLenum,GLenum,GLenum,GLuint,GLint);
static void (APIENTRY *use)(GLuint);
static void (APIENTRY *active)(GLenum);
static void (APIENTRY *destroyProgram)(GLuint);
static void (APIENTRY *setRatio)(GLint,GLfloat,GLfloat);
static GLint ratio;
static void reset(bool release){
    if(release){
        if(program && destroyProgram) destroyProgram(program);
        if(tex[0]) glDeleteTextures(3,tex);
        if(fbo[0]) glDeleteFramebuffers(2,fbo);
    }
    program=tex[0]=tex[1]=tex[2]=fbo[0]=fbo[1]=0;
    width=height=0;failed=false;
}
static void texture(int i,int w,int h,GLenum format){
    glBindTexture(GL_TEXTURE_2D,tex[i]);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D,0,format,w,h,0,GL_RGBA,GL_FLOAT,nullptr);
}
// Resolve directly to a sampleable image instead of copying the resolved frame.
static bool source(int w,int h,GLenum format){
    attach=Get<decltype(attach)>("glFramebufferTexture2D","glFramebufferTexture2DEXT");
    if(!attach || nWantFilter!=2) return false;
    GLint old;glGetIntegerv(GL_TEXTURE_BINDING_2D,&old);
    glGenTextures(3,tex);
    texture(0,w,h,format);
    glBindTexture(GL_TEXTURE_2D,old);
    attach(nFramebuffer,nColorAttachment0,GL_TEXTURE_2D,tex[0],0);
    return true;
}
static bool compile(){
    auto create=Get<GLuint(APIENTRY*)(GLenum,GLsizei,const char*const*)>("glCreateShaderProgramv","glCreateShaderProgramvEXT");
    auto status=Get<void(APIENTRY*)(GLuint,GLenum,GLint*)>("glGetProgramiv","glGetProgramiv");
    auto location=Get<GLint(APIENTRY*)(GLuint,const char*)>("glGetUniformLocation","glGetUniformLocation");
    use=Get<decltype(use)>("glUseProgram","glUseProgram");
    active=Get<decltype(active)>("glActiveTexture","glActiveTextureARB");
    destroyProgram=Get<decltype(destroyProgram)>("glDeleteProgram","glDeleteProgram");
    setRatio=Get<decltype(setRatio)>("glUniform2f","glUniform2f");
    if(!create||!status||!location||!use||!active||!destroyProgram||!setRatio)return false;
    const char* code=R"GLSL(#version 430 compatibility
uniform sampler2D imageIn;
uniform vec2 ratio;
void main(){
    ivec2 axis=ratio.x>1.0 ? ivec2(1,0) : ivec2(0,1);
    float scale=max(ratio.x,ratio.y);
    vec2 p=gl_FragCoord.xy*ratio-0.5;
    ivec2 base=ivec2(floor(p));
    float frac=dot(fract(p),vec2(axis));
    ivec2 last=textureSize(imageIn,0)-1;
    vec3 sum=vec3(0); float norm=0.0;
    for(int i=-3;i<=4;++i){
        float x=(float(i)-frac)/scale;
        float a=3.14159265359*x;
        float w=abs(x)>=2.0 ? 0.0 : abs(x)<0.0001 ? 1.0 : 2.0*sin(a)*sin(a*0.5)/(a*a);
        sum+=w*texelFetch(imageIn,clamp(base+i*axis,ivec2(0),last),0).rgb;
        norm+=w;
    }
    gl_FragColor=vec4(sum/norm,1);
}
)GLSL";
    program=create(0x8B30,1,&code);
    GLint linked=0;
    if(program)status(program,0x8B82,&linked);
    if(!linked)return false;
    ratio=location(program,"ratio");
    return ratio>=0;
}
static bool run(int w,int h,bool fp16){
    if(nWantFilter!=2||!tex[0]||failed||w>=nRenderX||h>=nRenderY||nRenderX>2*w||nRenderY>2*h)return false;
    if(!program && !compile()){failed=true;LogWarn("Lanczos shader unavailable, using bilinear");return false;}
    GLint prev,unit,matrix,read,draw;
    glGetIntegerv(0x8CAA,&read);glGetIntegerv(0x8CA6,&draw);
    glGetIntegerv(0x8B8D,&prev);glGetIntegerv(0x84E0,&unit);glGetIntegerv(GL_MATRIX_MODE,&matrix);
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    active(0x84C0);
    if(width!=w||height!=h){
        if(!fbo[0])glGenFramebuffers(2,fbo);
        for(int i=0;i<2;++i){
            texture(i+1,w,i?h:nRenderY,(!i||fp16)?0x881A:nRGBA8);
            glBindFramebuffer(nFramebuffer,fbo[i]);
            attach(nFramebuffer,nColorAttachment0,GL_TEXTURE_2D,tex[i+1],0);
            if(glCheckFramebufferStatus(nFramebuffer)!=nFramebufferComplete)failed=true;
        }
        width=w;height=h;
        if(failed)LogWarn("Lanczos framebuffer unavailable, using bilinear");
        else LogInfo("Lanczos 2 ready: {}x{} -> {}x{}",nRenderX,nRenderY,w,h);
    }
    if(!failed){
        glDisable(GL_BLEND);glDisable(GL_DEPTH_TEST);glDisable(GL_ALPHA_TEST);
        glDisable(GL_STENCIL_TEST);glDisable(GL_CULL_FACE);glDisable(GL_SCISSOR_TEST);
        glDisable(GL_FOG);glColorMask(1,1,1,1);
        glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();
        glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();
        use(program);
        for(int i=0;i<2;++i){
            glBindFramebuffer(nFramebuffer,fbo[i]);
            glViewport(0,0,w,i?h:nRenderY);
            glBindTexture(GL_TEXTURE_2D,tex[i]);
            setRatio(ratio,i?1.f:float(nRenderX)/w,i?float(nRenderY)/h:1.f);
            glRectf(-1,-1,1,1);
        }
        use(prev);
        glPopMatrix();glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(matrix);
    }
    glBindFramebuffer(nReadFramebuffer,read);glBindFramebuffer(nDrawFramebuffer,draw);
    active(unit);glPopAttrib();
    return !failed;
}
}
