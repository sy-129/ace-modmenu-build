/* son MOD - pure C + ObjC runtime, no Apple headers; cross-compiles on Linux clang/ld64.lld */
typedef unsigned char u8;
typedef unsigned int u32;
typedef long i64;
typedef unsigned long long u64;
typedef void* PTR;
typedef PTR id_;
typedef PTR SEL_;
typedef PTR Class_;
typedef struct { double x, y, w, h; } CGRect;

#define OFF_ONHIT 0x64B70E4UL
#define OFF_CALC  0x64C5DE8UL
#define OFF_DELTA 0x67480C4UL
#define OFF_CD1   0x6BB4108UL
#define OFF_CD2   0x6BB4190UL
#define OFF_CD3   0x6BB42F4UL
#define OFF_CD4   0x6BB438CUL
#define DMG       99999999LL

extern id_ objc_getClass(const char*);
extern SEL_ sel_registerName(const char*);
extern id_ objc_msgSend(id_, SEL_, ...);
extern Class_ objc_allocateClassPair(Class_, const char*, unsigned long);
extern void objc_registerClassPair(Class_);
extern u8 class_addMethod(Class_, SEL_, void(*)(void), const char*);
extern int mprotect(void*, unsigned long, int);
extern PTR mmap(PTR, unsigned long, int, int, int, long long);
extern u32 _dyld_image_count(void);
extern PTR _dyld_get_image_header(u32);
extern const char* _dyld_get_image_name(u32);
extern u64 dispatch_time(u64, i64);
extern void dispatch_after_f(u64, PTR, PTR, void(*)(PTR));
extern char _dispatch_main_q[] asm("_dispatch_main_q");

static SEL_ S_(const char* s) { return sel_registerName(s); }
static id_ C_(const char* c) { return objc_getClass(c); }
static id_ m0(id_ o, const char* s) { return ((id_(*)(id_, SEL_))objc_msgSend)(o, S_(s)); }
static id_ m1(id_ o, const char* s, id_ a) { return ((id_(*)(id_, SEL_, id_))objc_msgSend)(o, S_(s), a); }
static id_ m1d(id_ o, const char* s, double a) { return ((id_(*)(id_, SEL_, double))objc_msgSend)(o, S_(s), a); }
static id_ m4d(id_ o, const char* s, double a, double b, double c, double d) {
    return ((id_(*)(id_, SEL_, double, double, double, double))objc_msgSend)(o, S_(s), a, b, c, d);
}
static id_ mrect(id_ o, const char* s, CGRect r) {
    return ((id_(*)(id_, SEL_, CGRect))objc_msgSend)(o, S_(s), r);
}
static void v0(id_ o, const char* s) { ((void(*)(id_, SEL_))objc_msgSend)(o, S_(s)); }
static void v1(id_ o, const char* s, id_ a) { ((void(*)(id_, SEL_, id_))objc_msgSend)(o, S_(s), a); }
static void v1d(id_ o, const char* s, double a) { ((void(*)(id_, SEL_, double))objc_msgSend)(o, S_(s), a); }
static void v1u(id_ o, const char* s, u64 a) { ((void(*)(id_, SEL_, u64))objc_msgSend)(o, S_(s), a); }
static void v1b(id_ o, const char* s, u8 a) { ((void(*)(id_, SEL_, u8))objc_msgSend)(o, S_(s), a); }
static void v3(id_ o, const char* s, id_ a, SEL_ b, u64 c) {
    ((void(*)(id_, SEL_, id_, SEL_, u64))objc_msgSend)(o, S_(s), a, b, c);
}
static u8 b0(id_ o, const char* s) { return ((u8(*)(id_, SEL_))objc_msgSend)(o, S_(s)); }
static id_ NS(const char* c) { return m1(m0(C_("NSString"), "alloc"), "initWithUTF8String:", (id_)c); }

static volatile int kBig = 0, kGod = 0;
static int g_depth = 0;

static int writable(PTR a, u32 len) {
    u64 p = ((u64)a) & ~0x3FFFULL;
    u64 e = (((u64)a) + len + 0x3FFFULL) & ~0x3FFFULL;
    return mprotect((PTR)p, (unsigned long)(e - p), 7) == 0;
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
    PTR tramp = mmap(0, 0x4000, 7, 0x1002, -1, 0);
    if (!tramp) return 0;
    for (int i = 0; i < 4; i++) ((u32*)tramp)[i] = ((u32*)target)[i];
    u32* t = (u32*)((u8*)tramp + 16);
    t[0] = 0x58000050u; t[1] = 0xD61F0200u;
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

static void on_big(id_ self, SEL_ c, id_ sw) { (void)self; (void)c; kBig = b0(sw, "isOn"); }
static void on_god(id_ self, SEL_ c, id_ sw) { (void)self; (void)c; kGod = b0(sw, "isOn"); }

static id_ lab(id_ p, double x, double y, double w, double h, const char* t, double fs) {
    CGRect r; r.x = x; r.y = y; r.w = w; r.h = h;
    id_ l = mrect(m0(C_("UILabel"), "alloc"), "initWithFrame:", r);
    v1(l, "setText:", NS(t));
    v1(l, "setTextColor:", m0(C_("UIColor"), "whiteColor"));
    v1(l, "setFont:", m1d(C_("UIFont"), "systemFontOfSize:", fs));
    v1(p, "addSubview:", l);
    return l;
}
static void sw_(id_ p, id_ tgt, const char* act, double x, double y) {
    CGRect r; r.x = x; r.y = y; r.w = 51; r.h = 31;
    id_ s = mrect(m0(C_("UISwitch"), "alloc"), "initWithFrame:", r);
    v1b(s, "setOn:", 0);
    v1(s, "setOnTintColor:", m4d(C_("UIColor"), "colorWithRed:green:blue:alpha:", 0.9, 0.25, 0.55, 1.0));
    v3(s, "addTarget:action:forControlEvents:", tgt, S_(act), (u64)(1u << 14));
    v1(p, "addSubview:", s);
}
static void build_ui(PTR ctx) {
    (void)ctx;
    CGRect f; f.x = 0; f.y = 0; f.w = 1000; f.h = 2000;
    id_ win = mrect(m0(C_("UIWindow"), "alloc"), "initWithFrame:", f);
    v1d(win, "setWindowLevel:", 2100.0);
    v1(win, "setBackgroundColor:", m0(C_("UIColor"), "clearColor"));
    id_ vc = m0(m0(C_("UIViewController"), "alloc"), "init");
    v1(win, "setRootViewController:", vc);
    v1b(win, "setHidden:", 0);
    id_ root = m0(vc, "view");
    CGRect pr; pr.x = 18; pr.y = 140; pr.w = 250; pr.h = 190;
    id_ pan = mrect(m0(C_("UIView"), "alloc"), "initWithFrame:", pr);
    v1(pan, "setBackgroundColor:", m4d(C_("UIColor"), "colorWithWhite:alpha:", 0.06, 0.9, 0, 0));
    v1d(m0(pan, "layer"), "setCornerRadius:", 14.0);
    v1(root, "addSubview:", pan);
    lab(pan, 14, 8, 220, 24, "son MOD - dad only", 15);
    lab(pan, 14, 40, 160, 30, "bullet dmg 99999999", 12);
    lab(pan, 14, 82, 160, 30, "god mode", 12);
    Class_ hc = objc_allocateClassPair(C_("NSObject"), "SonH", 0);
    if (!hc) return;
    class_addMethod(hc, S_("onBig:"), (void(*)(void))on_big, "v@:@");
    class_addMethod(hc, S_("onGod:"), (void(*)(void))on_god, "v@:@");
    objc_registerClassPair(hc);
    id_ h = m0(m0(hc, "alloc"), "init");
    sw_(pan, h, "onBig:", 178, 42);
    sw_(pan, h, "onGod:", 178, 84);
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
