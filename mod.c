/* 儿子 MOD —— 纯 C + ObjC runtime, 不 include 任何 Apple 头文件，
   可在 Linux clang + ld64.lld 上交叉编译成 arm64-darwin 的 iOS dylib。 */
typedef unsigned char u8;
typedef unsigned int u32;
typedef signed long i64;
typedef unsigned long long u64;
typedef void* PTR;
typedef PTR id;
typedef PTR SEL;
typedef PTR Class;
typedef struct { double x, y, w, h; } CGRect;

#define OFF_ONHIT  0x64B70E4UL
#define OFF_CALC   0x64C5DE8UL
#define OFF_DELTA  0x67480C4UL
#define OFF_CD1    0x6BB4108UL
#define OFF_CD2    0x6BB4190UL
#define OFF_CD3    0x6BB42F4UL
#define OFF_CD4    0x6BB438CUL
#define DMG        99999999LL

extern id   objc_getClass(const char*);
extern SEL  sel_registerName(const char*);
extern id   objc_msgSend(id, SEL, ...);
extern Class objc_allocateClassPair(Class, const char*, unsigned long);
extern void objc_registerClassPair(Class);
extern u8   class_addMethod(Class, SEL, void(*)(void), const char*);
extern int  mprotect(void*, unsigned long, int);
extern PTR  mmap(PTR, unsigned long, int, int, int, long long);
extern u32  _dyld_image_count(void);
extern PTR  _dyld_get_image_header(u32);
extern const char* _dyld_get_image_name(u32);
extern u64  dispatch_time(u64, i64);
extern void dispatch_after_f(u64, PTR, PTR, void(*)(PTR));
extern char _dispatch_main_q[] asm("_dispatch_main_q");

static volatile int kBig = 0, kGod = 0, kCd = 0;
static int g_depth = 0;

#define PROT_RWX 7
#define MAP_PRIV_ANON 0x1002
static int writable(PTR a, u32 len) {
    u64 p = ((u64)a) & ~0x3FFFULL;
    u64 end = (((u64)a) + len + 0x3FFFULL) & ~0x3FFFULL;
    return mprotect((PTR)p, (unsigned long)(end - p), PROT_RWX) == 0;
}
static int has_pcrel(const u32* ins) {
    for (int i = 0; i < 4; i++) {
        u32 w = ins[i];
        if ((w & 0x9F000000u) == 0x90000000u) return 1;
        if ((w & 0x9F000000u) == 0x10000000u) return 1;
        if ((w & 0x7C000000u) == 0x14000000u) return 1;
        if ((w & 0xFF000010u) == 0x54000000u) return 1;
        if ((w & 0x7E000000u) == 0x34000000u) return 1;
        if ((w & 0x7E000000u) == 0x36000000u) return 1;
        if ((w & 0x3B000000u) == 0x18000000u) return 1;
    }
    return 0;
}
static PTR hook_install(PTR target, PTR repl) {
    if (!target || !repl || !has_pcrel((const u32*)target)) return 0;
    PTR tramp = mmap(0, 0x4000, PROT_RWX, MAP_PRIV_ANON, -1, 0);
    if (!tramp) return 0;
    for (int i = 0; i < 4; i++) ((u32*)tramp)[i] = ((u32*)target)[i];
    u32* t = (u32*)((u8*)tramp + 16);
    t[0] = 0x58000050u;
    t[1] = 0xD61F0200u;
    *(u64*)(t + 2) = (u64)target + 16;
    u32 patch[4] = { 0x58000050u, 0xD61F0200u, 0, 0 };
    *(u64*)&patch[2] = (u64)repl;
    if (!writable(target, 16)) return 0;
    for (int i = 0; i < 4; i++) ((u32*)target)[i] = patch[i];
    return tramp;
}
static void patch_ret(PTR target) {
    if (writable(target, 4)) ((u32*)target)[0] = 0xD65F03C0u;
}

typedef i64 (*CalcFn)(PTR, PTR, PTR, u8*, u8*);
static CalcFn o_calc;
static i64 my_calc(PTR s, PTR a, PTR b, u8* o3, u8* o4) {
    if (kBig && g_depth > 0) { if (o3) *o3 = 0; if (o4) *o4 = 0; return DMG; }
    if (kGod && g_depth == 0) { if (o3) *o3 = 0; if (o4) *o4 = 0; return 0; }
    return o_calc ? o_calc(s, a, b, o3, o4) : 0;
}
typedef i64 (*DeltaFn)(PTR, PTR, PTR);
static DeltaFn o_delta;
static i64 my_delta(PTR s, PTR a, PTR b) {
    if (kBig && g_depth > 0) return DMG;
    return o_delta ? o_delta(s, a, b) : 0;
}
typedef void (*HitFn)(PTR, PTR);
static HitFn o_hit;
static void my_hit(PTR s, PTR h) { g_depth++; if (o_hit) o_hit(s, h); g_depth--; }

static id g_win, g_panel;
static SEL S(const char* s) { return sel_registerName(s); }
static id C(const char* c) { return objc_getClass(c); }
#define MSG(ret, o, sel, ...) ((ret(*)(id, SEL, ...))objc_msgSend)((id)(o), (SEL)(sel), ##__VA_ARGS__)
static id str(const char* c) {
    id s = MSG(id, C("NSString"), S("alloc"));
    return MSG(id, s, S("initWithUTF8String:"), (id)c);
}

static void on_big(id self, SEL _c, id sw) { kBig = MSG(u8, sw, S("isOn")); (void)self; (void)_c; }
static void on_god(id self, SEL _c, id sw) { kGod = MSG(u8, sw, S("isOn")); (void)self; (void)_c; }
static void on_cd (id self, SEL _c, id sw) { kCd  = MSG(u8, sw, S("isOn")); (void)self; (void)_c; }

static id mk_label(id parent, double x, double y, double w, double h, const char* text, double size) {
    CGRect r; r.x = x; r.y = y; r.w = w; r.h = h;
    id l = MSG(id, MSG(id, C("UILabel"), S("alloc")), S("initWithFrame:"), r);
    MSG(void, l, S("setText:"), str(text));
    MSG(void, l, S("setTextColor:"), MSG(id, C("UIColor"), S("whiteColor")));
    MSG(void, l, S("setFont:"), MSG(id, C("UIFont"), S("systemFontOfSize:"), size));
    MSG(void, parent, S("addSubview:"), l);
    return l;
}
static void mk_switch(id parent, id target, SEL act, double x, double y) {
    CGRect r; r.x = x; r.y = y; r.w = 51; r.h = 31;
    id s = MSG(id, MSG(id, C("UISwitch"), S("alloc")), S("initWithFrame:"), r);
    MSG(void, s, S("setOn:"), (u8)0);
    MSG(void, s, S("setOnTintColor:"),
        MSG(id, C("UIColor"), S("colorWithRed:green:blue:alpha:"), 0.9, 0.25, 0.55, 1.0));
    MSG(void, s, S("addTarget:action:forControlEvents:"), target, act, (u64)(1u << 14));
    MSG(void, parent, S("addSubview:"), s);
}
static id mk_handler(const char* cls) {
    Class c = objc_allocateClassPair(C("NSObject"), cls, 0);
    if (!c) return 0;
    class_addMethod(c, S("onBig:"), (void(*)(void))on_big, "v@:@");
    class_addMethod(c, S("onGod:"), (void(*)(void))on_god, "v@:@");
    class_addMethod(c, S("onCd:"),  (void(*)(void))on_cd,  "v@:@");
    objc_registerClassPair(c);
    return MSG(id, c, S("alloc"), S("init"));
}
static void build_ui(PTR ctx) {
    (void)ctx;
    CGRect full; full.x = 0; full.y = 0; full.w = 1000; full.h = 2000;
    id win = MSG(id, MSG(id, C("UIWindow"), S("alloc")), S("initWithFrame:"), full);
    MSG(void, win, S("setWindowLevel:"), 2100.0);
    MSG(void, win, S("setBackgroundColor:"), MSG(id, C("UIColor"), S("clearColor")));
    id vc = MSG(id, MSG(id, C("UIViewController"), S("alloc")), S("init"));
    MSG(void, win, S("setRootViewController:"), vc);
    MSG(void, win, S("setHidden:"), (u8)0);
    g_win = win;
    id root = MSG(id, vc, S("view"));

    CGRect pr; pr.x = 18; pr.y = 140; pr.w = 250; pr.h = 190;
    id panel = MSG(id, MSG(id, C("UIView"), S("alloc")), S("initWithFrame:"), pr);
    MSG(void, panel, S("setBackgroundColor:"),
        MSG(id, C("UIColor"), S("colorWithWhite:alpha:"), 0.06, 0.9));
    MSG(void, MSG(id, panel, S("layer")), S("setCornerRadius:"), 14.0);
    MSG(void, root, S("addSubview:"), panel);
    g_panel = panel;

    mk_label(panel, 14, 8, 220, 24, "儿子 MOD - 爸爸专属", 15);
    mk_label(panel, 14, 40, 160, 30, "子弹一刀 99999999", 12);
    mk_label(panel, 14, 82, 160, 30, "无敌(非子弹伤害归零)", 12);
    mk_label(panel, 14, 124, 160, 30, "技能/开火 无冷却", 12);
    mk_label(panel, 14, 164, 220, 20, "关掉开关立刻恢复原样", 11);
    id h = mk_handler("SonModHandler");
    if (h) {
        mk_switch(panel, h, S("onBig:"), 178, 42);
        mk_switch(panel, h, S("onGod:"), 178, 84);
        mk_switch(panel, h, S("onCd:"),  178, 126);
    }
}

static PTR find_base(void) {
    u32 n = _dyld_image_count();
    for (u32 i = 0; i < n; i++) {
        const char* nm = _dyld_get_image_name(i);
        if (!nm) continue;
        const char* k = "UnityFramework";
        for (const char* a = nm; *a; a++) {
            const char* x = a; const char* y = k; int ok = 1;
            while (*y) { if (*x != *y) { ok = 0; break; } x++; y++; }
            if (ok) return _dyld_get_image_header(i);
        }
    }
    return 0;
}
__attribute__((constructor)) static void mod_init(void) {
    PTR b = find_base();
    if (!b) return;
    o_hit   = (HitFn)  hook_install((PTR)((u64)b + OFF_ONHIT), (PTR)my_hit);
    o_calc  = (CalcFn) hook_install((PTR)((u64)b + OFF_CALC),  (PTR)my_calc);
    o_delta = (DeltaFn)hook_install((PTR)((u64)b + OFF_DELTA), (PTR)my_delta);
    patch_ret((PTR)((u64)b + OFF_CD1));
    patch_ret((PTR)((u64)b + OFF_CD2));
    patch_ret((PTR)((u64)b + OFF_CD3));
    patch_ret((PTR)((u64)b + OFF_CD4));
    dispatch_after_f(dispatch_time(0, 3000000000LL), (PTR)_dispatch_main_q, 0, build_ui);
}
