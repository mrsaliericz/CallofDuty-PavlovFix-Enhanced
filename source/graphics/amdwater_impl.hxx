
namespace RadeonWater
{
static WaterProgram program;
static SafetyHookMid initHook, stateHook;
static uintptr_t branch, toggle;
static bool active, enabled;
static GLuint selected;

// The stock material compiler submits ATI instructions during level loading.
// The complete water program is already linked. Consume the parameters with
// the exact Win32 calling conventions, and only use the shader during draws.
static GLuint WINAPI Generate(GLuint count)
{
    static GLuint next = 1;
    const auto first = next;
    next += count;
    return first;
}
static void WINAPI BindWater(GLuint id)
{
    selected = id;
    if (active) program.select(enabled && selected);
}
static void WINAPI DeleteWater(GLuint id)
{
    if (id == selected) BindWater(0);
}
template<class... Args> static void WINAPI Consume(Args...) {}
using U = GLuint;
using Entry = void (WINAPI*)();
static const Entry entries[] = {
    reinterpret_cast<Entry>(Generate), reinterpret_cast<Entry>(BindWater), reinterpret_cast<Entry>(DeleteWater),
    Consume<>, Consume<>, reinterpret_cast<Entry>(Consume<U,U,U>), reinterpret_cast<Entry>(Consume<U,U,U>),
    reinterpret_cast<Entry>(Consume<U,U,U,U,U,U,U>),
    reinterpret_cast<Entry>(Consume<U,U,U,U,U,U,U,U,U,U>),
    reinterpret_cast<Entry>(Consume<U,U,U,U,U,U,U,U,U,U,U,U,U>),
    reinterpret_cast<Entry>(Consume<U,U,U,U,U,U>),
    reinterpret_cast<Entry>(Consume<U,U,U,U,U,U,U,U,U>),
    reinterpret_cast<Entry>(Consume<U,U,U,U,U,U,U,U,U,U,U,U>),
    reinterpret_cast<Entry>(Consume<U,const GLfloat*>)
};

static uintptr_t word(uintptr_t address)
{
    uintptr_t result;
    std::memcpy(&result,reinterpret_cast<const void*>(address),sizeof result);
    return result;
}

static uintptr_t SlotPair(int index)
{
    return branch + (index == 13 ? 305 : 37 + 21*index);
}

static bool ValidLayout()
{
    const unsigned char check[] = {0x85,0xc0,0x0f,0x84,0x49,1,0,0,0x8b,0x0d};
    const unsigned char option[] = {0x39,0x71,0x20,0x0f,0x84,0x33,1,0,0};
    const unsigned char state[] = {0x68,0x20,0x89,0,0,0x74,8,0xff,0x15};
    if (!Matches(branch-2,check,sizeof check) || !Matches(branch+12,option,sizeof option) ||
        !Matches(toggle,state,sizeof state) || word(toggle+13)!=0x15ff06eb ||
        (word(branch+315)&0xffff)!=0x3d89) return false;
    const uintptr_t base = IsUnitedOffensive() ? 0x047BC000 : 0x01534000;
    for (int i=0;i<14;++i)
    {
        const auto pair = SlotPair(i);
        if ((word(pair)&255)!=0xa3 || (word(pair+5)&255)!=0xa3) return false;
        for (auto offset : {1,6})
        {
            const auto slot = word(pair+offset);
            if ((slot&3) || slot<base || slot>=base+0x2000) return false;
        }
    }
    return true;
}

static void Init(SafetyHookContext& ctx)
{
    active = enabled = false;
    selected = 0;
    // Keep native support and honour the game's r_ati_fragment_shader switch.
    if (ctx.eax || !program.id) return;
    const auto cvar = word(word(branch+8));
    if (!cvar || !word(cvar+0x20)) return;
    for (int i=0;i<14;++i)
        for (auto offset : {1,6})
            *reinterpret_cast<Entry*>(word(SlotPair(i)+offset)) = entries[i];
    active = true;
    ctx.eip = branch+315; // engine's own extension-ready assignment
    LogInfo("AMD water: stock SP shader enabled");
}

static void Toggle(SafetyHookContext& ctx)
{
    if (!active) return;
    enabled = (ctx.ebx & 0x01000000) != 0;
    program.select(enabled && selected);
    ctx.eip = toggle+21; // skip only glEnable/Disable(GL_FRAGMENT_SHADER_ATI)
}

static void SetupWater()
{
    active = enabled = false;
    program = {};
    if (IsMultiplayer() || !Eligible(reinterpret_cast<const char*>(glGetString(GL_VENDOR)),
        reinterpret_cast<const char*>(glGetString(GL_EXTENSIONS)))) return;
    if (GetFileAttributesW(L"plugins\\AMDWater.off") != INVALID_FILE_ATTRIBUTES) return;
    if (!initHook)
    {
        branch = IsUnitedOffensive() ? 0x504d3d : 0x4ff7dd;
        toggle = IsUnitedOffensive() ? 0x4d6b1c : 0x4cb9ec;
        if (!ValidLayout()) return LogWarn("AMD water: unknown renderer layout");
        if (!stateHook) stateHook = safetyhook::create_mid(reinterpret_cast<void*>(toggle),Toggle);
        if (!stateHook) return LogWarn("AMD water: state hook unavailable");
        initHook = safetyhook::create_mid(reinterpret_cast<void*>(branch-2),Init);
        if (!initHook) return LogWarn("AMD water: init hook unavailable");
    }
    if (!program.build()) LogWarn("AMD water: shader unavailable, keeping stock fallback");
}
}
